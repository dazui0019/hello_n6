#include "log.h"
#include <string.h>
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "lwshell.h"
#include "shell/port/shell_port.h"

#define LOG_STRESS_BATCH_SIZE 8U
#define LOG_STRESS_INTERVAL_MS 25U
#define LOG_STRESS_ENABLED (1U << 0)
#define LOG_STRESS_STACK_SIZE 1024U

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
        uint32_t flags = osEventFlagsWait(logStressEvents, LOG_STRESS_ENABLED,
                                         osFlagsNoClear, osWaitForever);
        if (flags == LOG_STRESS_ENABLED) {
            for (uint32_t i = 0; i < LOG_STRESS_BATCH_SIZE; ++i) {
                if (osEventFlagsGet(logStressEvents) != LOG_STRESS_ENABLED) {
                    break;
                }
                ++sequence;
                if (log_async_submit(ELOG_LVL_INFO, "logstress", ELOG_OUTPUT_DIR,
                                     ELOG_OUTPUT_FUNC, ELOG_OUTPUT_LINE,
                                     "seq=%u rejected=%u payload=0123456789ABCDEF0123456789ABCDEF",
                                     sequence, rejected) < 0) {
                    ++rejected;
                }
            }
        }
        osDelay(interval_ticks);
    }
}

static int32_t log_stress_command(int32_t argc, char **argv)
{
    if (argc != 2 || (strcmp(argv[1], "on") != 0 && strcmp(argv[1], "off") != 0)) {
        shell_port_write_str("Usage: logstress on|off\r\n");
        return -1;
    }
    if (logStressTaskHandle == NULL) {
        shell_port_write_str("Log stress task unavailable\r\n");
        return -1;
    }

    bool enable = strcmp(argv[1], "on") == 0;
    uint32_t flags = enable ? osEventFlagsSet(logStressEvents, LOG_STRESS_ENABLED)
                            : osEventFlagsClear(logStressEvents, LOG_STRESS_ENABLED);
    if ((flags & osFlagsError) != 0U) {
        shell_port_write_str("Log stress command failed\r\n");
        return -1;
    }
    shell_port_write_str(enable ? "Log stress on\r\n" : "Log stress off\r\n");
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
    lwshell_register_cmd("logstress", log_stress_command, "logstress on|off");
}
