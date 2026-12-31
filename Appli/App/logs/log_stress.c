#include "log.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include "FreeRTOS.h"
#include "cmsis_os.h"
#include "shell/port/shell_port.h"
#include "shell.h"
#include "EventRecorder.h"

LOG_MODULE_REGISTER(logstress);

#define LOG_STRESS_BATCH_SIZE 8U
#define LOG_STRESS_DEFAULT_MS 10U
#define LOG_STRESS_SYNC (1U << 0)
#define LOG_STRESS_ASYNC (1U << 1)
#define LOG_STRESS_CHANGED (1U << 2)
#define LOG_STRESS_MODES (LOG_STRESS_SYNC | LOG_STRESS_ASYNC)
#define LOG_STRESS_STACK_SIZE 2048U
#define LOG_STRESS_USAGE "logstress sync|async [interval_ms] | logstress off"
#define LOG_STRESS_PAYLOAD "payload=0123456789ABCDEF0123456789ABCDEF"

static osThreadId_t logStressTaskHandle;
static atomic_uint intervalTicks;
static osEventFlagsId_t logStressEvents;
static StaticEventGroup_t logStressEventsControl;
static StaticTask_t logStressTaskControl;
_Alignas(8) static StackType_t logStressStack[LOG_STRESS_STACK_SIZE / sizeof(StackType_t)];

static const osEventFlagsAttr_t logStressEventsAttributes = {
    .name = "logStressEvents",
    .cb_mem = &logStressEventsControl,
    .cb_size = sizeof(logStressEventsControl),
};

static const osThreadAttr_t logStressTaskAttributes = {
    .name = "logStress",
    .priority = osPriorityBelowNormal,
    .cb_mem = &logStressTaskControl,
    .cb_size = sizeof(logStressTaskControl),
    .stack_mem = logStressStack,
    .stack_size = sizeof(logStressStack),
};

static void log_stress_task(void *argument)
{
    (void)argument;
    unsigned int sequence = 0U;
    unsigned int rejected = 0U;

    for (;;)
    {
        uint32_t flags = osEventFlagsWait(logStressEvents, LOG_STRESS_MODES,
                                          osFlagsWaitAny | osFlagsNoClear, osWaitForever);
        if ((flags & osFlagsError) == 0U)
        {
            for (uint32_t i = 0; i < LOG_STRESS_BATCH_SIZE; ++i)
            {
                uint32_t mode = osEventFlagsGet(logStressEvents);
                if (mode != LOG_STRESS_SYNC && mode != LOG_STRESS_ASYNC)
                {
                    break;
                }
                ++sequence;
                int32_t state = osKernelLock();
                if (mode == LOG_STRESS_SYNC)
                {
                    EventStartA(0);
                    LOG_SYNC_I("seq=%u " LOG_STRESS_PAYLOAD, sequence);
                    EventStopA(0);
                }
                else
                {
                    EventStartA(1);
                    if (log_async_submit(ELOG_LVL_INFO, ccu_log_module_tag(), ELOG_OUTPUT_DIR,
                                         ELOG_OUTPUT_FUNC, ELOG_OUTPUT_LINE,
                                         "seq=%u rejected=%u " LOG_STRESS_PAYLOAD,
                                         sequence, rejected) < 0)
                    {
                        ++rejected;
                    }
                    EventStopA(1);
                }
                osKernelRestoreLock(state);
            }
        }
        /* 修改间隔或停止时，立即结束当前等待。 */
        osEventFlagsWait(logStressEvents, LOG_STRESS_CHANGED, osFlagsWaitAny,
                         atomic_load(&intervalTicks));
    }
}

static int32_t log_stress_command(int32_t argc, char **argv)
{
    uint32_t mode;
    const char *reply;
    if ((argc == 2 || argc == 3) && strcmp(argv[1], "sync") == 0)
    {
        mode = LOG_STRESS_SYNC;
        reply = "Log stress sync\r\n";
    }
    else if ((argc == 2 || argc == 3) && strcmp(argv[1], "async") == 0)
    {
        mode = LOG_STRESS_ASYNC;
        reply = "Log stress async\r\n";
    }
    else if (argc == 2 && strcmp(argv[1], "off") == 0)
    {
        mode = 0U;
        reply = "Log stress off\r\n";
    }
    else
    {
        shell_port_write_str("Usage: " LOG_STRESS_USAGE "\r\n");
        return -1;
    }
    if (logStressTaskHandle == NULL)
    {
        shell_port_write_str("Log stress task unavailable\r\n");
        return -1;
    }

    unsigned long ms = LOG_STRESS_DEFAULT_MS;
    if (argc == 3)
    {
        char *end;
        ms = strtoul(argv[2], &end, 10);
        if (argv[2][0] < '0' || argv[2][0] > '9' || *end != '\0' || ms == 0 || ms >= osWaitForever)
        {
            shell_port_write_str("Expected a positive interval in ms\r\n");
            return -1;
        }
    }

    uint32_t flags = osEventFlagsClear(logStressEvents, LOG_STRESS_MODES);
    if ((flags & osFlagsError) == 0U)
    {
        atomic_store(&intervalTicks, ((uint64_t)ms * osKernelGetTickFreq() + 999U) / 1000U);
        if (flags & LOG_STRESS_MODES) mode |= LOG_STRESS_CHANGED;
        if (mode != 0U) flags = osEventFlagsSet(logStressEvents, mode);
    }
    if ((flags & osFlagsError) != 0U)
    {
        shell_port_write_str("Log stress command failed\r\n");
        return -1;
    }
    shell_port_write_str(reply);
    return 0;
}

SHELL_CMD_EXPORT(logstress, log_stress_command, LOG_STRESS_USAGE);

void log_stress_init(void)
{
    if (logStressEvents == NULL)
    {
        logStressEvents = osEventFlagsNew(&logStressEventsAttributes);
    }
    if (logStressEvents != NULL && logStressTaskHandle == NULL)
    {
        logStressTaskHandle = osThreadNew(log_stress_task, NULL, &logStressTaskAttributes);
    }
}
