#include "work_queue.h"
#include "FreeRTOS.h"
#include "cmsis_os.h"
#include <stdint.h>
#include <string.h>

#define WORK_QUEUE_DEPTH 8U
/* FileX 目录遍历会嵌套调用扇区读取和 SD 驱动。 */
#define WORK_QUEUE_STACK_SIZE 3072U

typedef struct {
    work_queue_handler_t handler;
    size_t size;
    uint8_t data[WORK_QUEUE_MAX_PAYLOAD];
} work_item_t;

static osMessageQueueId_t work_queue;
static StaticQueue_t work_queue_control;
static work_item_t work_queue_storage[WORK_QUEUE_DEPTH];
static StaticTask_t work_task_control;
_Alignas(8) static StackType_t work_task_stack[WORK_QUEUE_STACK_SIZE / sizeof(StackType_t)];

static const osMessageQueueAttr_t work_queue_attributes = {
    .name = "workQueue",
    .cb_mem = &work_queue_control,
    .cb_size = sizeof(work_queue_control),
    .mq_mem = work_queue_storage,
    .mq_size = sizeof(work_queue_storage),
};

static const osThreadAttr_t work_task_attributes = {
    .name = "workQueueTask",
    .cb_mem = &work_task_control,
    .cb_size = sizeof(work_task_control),
    .stack_mem = work_task_stack,
    .stack_size = sizeof(work_task_stack),
    .priority = osPriorityBelowNormal,
};

static void work_queue_task(void *argument)
{
    osMessageQueueId_t queue = argument;
    work_item_t item;

    for (;;)
    {
        if (osMessageQueueGet(queue, &item, NULL, osWaitForever) == osOK)
        {
            item.handler(item.size != 0U ? item.data : NULL, item.size);
        }
    }
}

bool work_queue_init(void)
{
    if (work_queue != NULL)
    {
        return true;
    }

    osMessageQueueId_t queue = osMessageQueueNew(WORK_QUEUE_DEPTH, sizeof(work_item_t),
                                                 &work_queue_attributes);
    if (queue == NULL)
    {
        return false;
    }

    if (osThreadNew(work_queue_task, queue, &work_task_attributes) == NULL)
    {
        (void)osMessageQueueDelete(queue);
        return false;
    }

    work_queue = queue;
    return true;
}

bool work_queue_submit(work_queue_handler_t handler, const void *data, size_t size)
{
    if (work_queue == NULL || handler == NULL || size > WORK_QUEUE_MAX_PAYLOAD ||
        (size != 0U && data == NULL))
    {
        return false;
    }

    work_item_t item = { .handler = handler, .size = size };
    if (size != 0U)
    {
        memcpy(item.data, data, size);
    }
    return osMessageQueuePut(work_queue, &item, 0U, 0U) == osOK;
}
