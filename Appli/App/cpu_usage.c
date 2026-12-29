#include "app.h"
#include "app_freertos.h"
#include "log.h"
#include "shell.h"
#include "shell/port/shell_port.h"
#include <string.h>

LOG_MODULE_REGISTER(app);

static TaskHandle_t cpu_task_handle;
static StaticTask_t cpu_task_control;
_Alignas(8) static StackType_t cpu_task_stack[2048U / sizeof(StackType_t)];

#define CPU_USAGE_HELP "cpu usage on|off"

static int32_t cpu_usage_command(int32_t argc, char **argv)
{
    if (argc != 2 || (strcmp(argv[1], "on") != 0 && strcmp(argv[1], "off") != 0))
    {
        shell_port_write_str("Usage: " CPU_USAGE_HELP "\r\n");
        return -1;
    }
    if (cpu_task_handle == NULL)
    {
        shell_port_write_str("CPU usage task unavailable\r\n");
        return -1;
    }
    uint32_t enabled = strcmp(argv[1], "on") == 0;
    xTaskNotify(cpu_task_handle, enabled, eSetValueWithOverwrite);
    shell_port_write_str(enabled ? "CPU usage on\r\n" : "CPU usage off\r\n");
    return 0;
}

static int32_t cpu_command(int32_t argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "usage") == 0)
    {
        return cpu_usage_command(argc - 1, argv + 1);
    }
    shell_port_write_str("Usage: " CPU_USAGE_HELP "\r\n");
    return -1;
}

SHELL_CMD_EXPORT(cpu, cpu_command, CPU_USAGE_HELP);

static void cpu_usage_task(void *argument)
{
    (void)argument;
    uint32_t enabled = 0U;
    uint32_t previous_total = 0U;
    uint32_t previous_idle = 0U;

    for (;;) {
        TickType_t timeout = enabled ? pdMS_TO_TICKS(1000U) : portMAX_DELAY;
        uint32_t requested;
        if (xTaskNotifyWait(0U, UINT32_MAX, &requested, timeout) == pdTRUE) {
            enabled = requested;
            if (enabled) {
                previous_total = getRunTimeCounterValue();
                previous_idle = ulTaskGetIdleRunTimeCounter();
            }
            continue;
        }

        uint32_t total = getRunTimeCounterValue();
        uint32_t idle = ulTaskGetIdleRunTimeCounter();
        uint32_t total_delta = total - previous_total;
        uint32_t idle_delta = idle - previous_idle;

        /* FreeRTOS can miss one runtime interval when TIM5 wraps. */
        if (total > previous_total && idle_delta <= total_delta) {
            unsigned int usage = (unsigned int)(
                (uint64_t)(total_delta - idle_delta) * 100U / total_delta);
            LOG_I("CPU usage: %u%%", usage);
        }

        previous_total = total;
        previous_idle = idle;
    }
}

void cpu_usage_init(void)
{
    cpu_task_handle = xTaskCreateStatic(cpu_usage_task, "cpuUsage",
                                        sizeof(cpu_task_stack) / sizeof(cpu_task_stack[0]),
                                        NULL, tskIDLE_PRIORITY + 1U, cpu_task_stack, &cpu_task_control);
}
