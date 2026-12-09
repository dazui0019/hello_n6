#include "shell_work.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include <stdint.h>
#include <string.h>

#define SHELL_WORK_QUEUE_DEPTH 8U
#define SHELL_WORK_STACK_SIZE 1024U

typedef struct {
    shell_work_handler_t handler;
    size_t size;
    uint8_t data[SHELL_WORK_MAX_PAYLOAD];
} ShellWorkItem;

static osMessageQueueId_t work_queue;
static StaticQueue_t work_queue_control;
static ShellWorkItem work_queue_storage[SHELL_WORK_QUEUE_DEPTH];
static StaticTask_t work_task_control;
_Alignas(8) static StackType_t work_task_stack[SHELL_WORK_STACK_SIZE / sizeof(StackType_t)];

static const osMessageQueueAttr_t work_queue_attributes = {
    .name = "shellWorkQueue",
    .cb_mem = &work_queue_control,
    .cb_size = sizeof(work_queue_control),
    .mq_mem = work_queue_storage,
    .mq_size = sizeof(work_queue_storage),
};

static const osThreadAttr_t work_task_attributes = {
    .name = "shellWorkTask",
    .cb_mem = &work_task_control,
    .cb_size = sizeof(work_task_control),
    .stack_mem = work_task_stack,
    .stack_size = sizeof(work_task_stack),
    .priority = osPriorityBelowNormal,
};

static void shell_work_task(void *argument)
{
    osMessageQueueId_t queue = argument;
    ShellWorkItem item;

    for (;;)
    {
        if (osMessageQueueGet(queue, &item, NULL, osWaitForever) == osOK)
        {
            item.handler(item.size != 0U ? item.data : NULL, item.size);
        }
    }
}

bool shell_work_init(void)
{
    if (work_queue != NULL)
    {
        return true;
    }

    osMessageQueueId_t queue = osMessageQueueNew(SHELL_WORK_QUEUE_DEPTH,
                                                sizeof(ShellWorkItem),
                                                &work_queue_attributes);
    if (queue == NULL)
    {
        return false;
    }

    if (osThreadNew(shell_work_task, queue, &work_task_attributes) == NULL)
    {
        (void)osMessageQueueDelete(queue);
        return false;
    }

    work_queue = queue;
    return true;
}

bool shell_work_submit(shell_work_handler_t handler, const void *data, size_t size)
{
    if (work_queue == NULL || handler == NULL || size > SHELL_WORK_MAX_PAYLOAD ||
        (size != 0U && data == NULL))
    {
        return false;
    }

    ShellWorkItem item = { .handler = handler, .size = size };
    if (size != 0U)
    {
        memcpy(item.data, data, size);
    }
    return osMessageQueuePut(work_queue, &item, 0U, 0U) == osOK;
}
