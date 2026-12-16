#include "log.h"
#include <string.h>
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "lwshell.h"
#include "shell/port/shell_port.h"
#include "EventRecorder.h"

LOG_MODULE_REGISTER(logstress);

#define LOG_STRESS_BATCH_SIZE 8U
#define LOG_STRESS_INTERVAL_MS 25U
#define LOG_STRESS_SYNC (1U << 0)
#define LOG_STRESS_ASYNC (1U << 1)
#define LOG_STRESS_MODES (LOG_STRESS_SYNC | LOG_STRESS_ASYNC)
#define LOG_STRESS_STACK_SIZE 2048U
#define LOG_STRESS_USAGE "logstress sync|async|off"
#define LOG_STRESS_ASYNC_PAYLOAD "payload=0123456789ABCDEF0123456789ABCDEF"
#define LOG_STRESS_SYNC_PAYLOAD "payload=" \
    "0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF" \
    "0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF" \
    "0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF"

static osThreadId_t logStressTaskHandle;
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
    const uint32_t interval_ticks = (osKernelGetTickFreq() * LOG_STRESS_INTERVAL_MS + 999U) / 1000U;
    unsigned int sequence = 0U;
    unsigned int rejected = 0U;

    for (;;) {
        uint32_t flags = osEventFlagsWait(logStressEvents, LOG_STRESS_MODES,
                                         osFlagsWaitAny | osFlagsNoClear, osWaitForever);
        if ((flags & osFlagsError) == 0U) {
            for (uint32_t i = 0; i < LOG_STRESS_BATCH_SIZE; ++i) {
                uint32_t mode = osEventFlagsGet(logStressEvents);
                if (mode != LOG_STRESS_SYNC && mode != LOG_STRESS_ASYNC) {
                    break;
                }
                ++sequence;
                int32_t state = osKernelLock();
                if (mode == LOG_STRESS_SYNC) {
                    EventStartA(0);
                    LOG_SYNC_I("seq=%u " LOG_STRESS_ASYNC_PAYLOAD, sequence);
                    EventStopA(0);
                } else {
                    EventStartA(1);
                    if (log_async_submit(ELOG_LVL_INFO, ccu_log_module_tag(), ELOG_OUTPUT_DIR,
                                            ELOG_OUTPUT_FUNC, ELOG_OUTPUT_LINE,
                                            "seq=%u rejected=%u " LOG_STRESS_ASYNC_PAYLOAD,
                                            sequence, rejected) < 0) {
                        ++rejected;
                    }
                    EventStopA(1);
                }
                osKernelRestoreLock(state);
            }
        }
        osDelay(interval_ticks);
    }
}

static int32_t log_stress_command(int32_t argc, char **argv)
{
    uint32_t mode;
    const char *reply;
    if (argc == 2 && strcmp(argv[1], "sync") == 0) {
        mode = LOG_STRESS_SYNC;
        reply = "Log stress sync\r\n";
    } else if (argc == 2 && strcmp(argv[1], "async") == 0) {
        mode = LOG_STRESS_ASYNC;
        reply = "Log stress async\r\n";
    } else if (argc == 2 && strcmp(argv[1], "off") == 0) {
        mode = 0U;
        reply = "Log stress off\r\n";
    } else {
        shell_port_write_str("Usage: " LOG_STRESS_USAGE "\r\n");
        return -1;
    }
    if (logStressTaskHandle == NULL) {
        shell_port_write_str("Log stress task unavailable\r\n");
        return -1;
    }

    uint32_t flags = osEventFlagsClear(logStressEvents, LOG_STRESS_MODES);
    if ((flags & osFlagsError) == 0U && mode != 0U) {
        flags = osEventFlagsSet(logStressEvents, mode);
    }
    if ((flags & osFlagsError) != 0U) {
        shell_port_write_str("Log stress command failed\r\n");
        return -1;
    }
    shell_port_write_str(reply);
    return 0;
}

void log_register_shell_commands(void)
{
    if (logStressEvents == NULL) {
        logStressEvents = osEventFlagsNew(&logStressEventsAttributes);
    }
    if (logStressEvents != NULL && logStressTaskHandle == NULL) {
        logStressTaskHandle = osThreadNew(log_stress_task, NULL, &logStressTaskAttributes);
    }
    lwshell_register_cmd("logstress", log_stress_command, LOG_STRESS_USAGE);
}
