#include "app.h"
#include "app_freertos.h"
#include "queue.h"
#include "log.h"
#include "shell.h"
#include "shell/port/shell_port.h"
#include <stdio.h>
#include <string.h>

LOG_MODULE_REGISTER(app);

#define CPU_USAGE_HELP "cpu usage [on|off]"
#define CPU_USAGE_FORMAT "CPU usage: %u%%, max: %u%%"
#define CPU_SAMPLE_MS 100U
#define CPU_PRINT_MS 100U
#define CPU_COMMAND_DEPTH 4U

typedef struct {
    unsigned int current;
    unsigned int max;
    bool ready;
} CpuUsage_t;

typedef enum {
    CPU_PRINT_ONCE,
    CPU_PRINT_ON,
    CPU_PRINT_OFF
} CpuPrintCommand_t;

static CpuUsage_t cpu_usage;
static StaticTask_t cpu_task_control;
static StaticTask_t print_task_control;
_Alignas(8) static StackType_t cpu_task_stack[1024U / sizeof(StackType_t)];
_Alignas(8) static StackType_t print_task_stack[2048U / sizeof(StackType_t)];
static QueueHandle_t print_queue;
static StaticQueue_t queue_control;
static uint8_t queue_storage[CPU_COMMAND_DEPTH * sizeof(CpuPrintCommand_t)];

static int32_t cpu_usage_command(int32_t argc, char **argv)
{
    if (print_queue == NULL)
    {
        shell_port_write_str("CPU usage task unavailable\r\n");
        return -1;
    }
    CpuPrintCommand_t command;
    if (argc == 1)
    {
        command = CPU_PRINT_ONCE;
    }
    else if (argc == 2 && strcmp(argv[1], "on") == 0)
    {
        command = CPU_PRINT_ON;
    }
    else if (argc == 2 && strcmp(argv[1], "off") == 0)
    {
        command = CPU_PRINT_OFF;
    }
    else
    {
        shell_port_write_str("Usage: " CPU_USAGE_HELP "\r\n");
        return -1;
    }
    if (xQueueSend(print_queue, &command, 0) != pdPASS)
    {
        shell_port_write_str("CPU usage queue full\r\n");
        return -1;
    }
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
    uint32_t previous_total = getRunTimeCounterValue();
    uint32_t previous_idle = ulTaskGetIdleRunTimeCounter();
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        (void)xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(CPU_SAMPLE_MS));

        uint32_t total = getRunTimeCounterValue();
        uint32_t idle = ulTaskGetIdleRunTimeCounter();
        uint32_t total_delta = total - previous_total;
        uint32_t idle_delta = idle - previous_idle;

        /* FreeRTOS can miss one runtime interval when TIM5 wraps. */
        if (total > previous_total && idle_delta <= total_delta) {
            unsigned int usage = (unsigned int)(
                (uint64_t)(total_delta - idle_delta) * 100U / total_delta);
            taskENTER_CRITICAL();
            cpu_usage.current = usage;
            if (usage > cpu_usage.max) {
                cpu_usage.max = usage;
            }
            cpu_usage.ready = true;
            taskEXIT_CRITICAL();
        }

        previous_total = total;
        previous_idle = idle;
    }
}

static CpuUsage_t cpu_usage_snapshot(void)
{
    taskENTER_CRITICAL();
    CpuUsage_t sample = cpu_usage;
    taskEXIT_CRITICAL();
    return sample;
}

static void cpu_print_task(void *argument)
{
    (void)argument;
    const TickType_t period = pdMS_TO_TICKS(CPU_PRINT_MS);
    TickType_t last_print = 0;
    bool enabled = false;

    for (;;) {
        TickType_t wait = portMAX_DELAY;
        if (enabled) {
            TickType_t elapsed = xTaskGetTickCount() - last_print;
            wait = elapsed < period ? period - elapsed : 0;
        }

        CpuPrintCommand_t command;
        if (xQueueReceive(print_queue, &command, wait) == pdPASS) {
            if (command == CPU_PRINT_ONCE) {
                CpuUsage_t sample = cpu_usage_snapshot();
                char line[48] = "CPU usage sample not ready\r\n";
                if (sample.ready) {
                    snprintf(line, sizeof(line), CPU_USAGE_FORMAT "\r\n", sample.current, sample.max);
                }
                shell_log_submit(line, strlen(line));
            } else {
                enabled = command == CPU_PRINT_ON;
                last_print = xTaskGetTickCount();
                const char *reply = enabled ? "CPU usage printing on\r\n" : "CPU usage printing off\r\n";
                shell_log_submit(reply, strlen(reply));
            }
            continue;
        }

        last_print = xTaskGetTickCount();
        CpuUsage_t sample = cpu_usage_snapshot();
        if (sample.ready) {
            LOG_I(CPU_USAGE_FORMAT, sample.current, sample.max);
        }
    }
}

void cpu_usage_init(void)
{
    print_queue = xQueueCreateStatic(CPU_COMMAND_DEPTH, sizeof(CpuPrintCommand_t),
                                     queue_storage, &queue_control);
    if (print_queue == NULL ||
        xTaskCreateStatic(cpu_usage_task, "cpuUsage", sizeof(cpu_task_stack) / sizeof(StackType_t),
                          NULL, tskIDLE_PRIORITY + 2U, cpu_task_stack, &cpu_task_control) == NULL ||
        xTaskCreateStatic(cpu_print_task, "cpuPrint", sizeof(print_task_stack) / sizeof(StackType_t),
                          NULL, tskIDLE_PRIORITY + 1U, print_task_stack, &print_task_control) == NULL) {
        print_queue = NULL;
        LOG_E("CPU usage initialization failed");
    }
}
