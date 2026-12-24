#ifndef WORK_QUEUE_H
#define WORK_QUEUE_H

#include <stdbool.h>
#include <stddef.h>

#define WORK_QUEUE_MAX_PAYLOAD 32U

/* 所有模块共用一个任务，按入队顺序串行执行。data 仅在回调期间有效。 */
typedef void (*work_queue_handler_t)(const void *data, size_t size);

/* 启动阶段由应用统一初始化，在各模块提交工作前调用。 */
bool work_queue_init(void);

/* 按字节复制参数，不复制指针指向的数据。无参数时传 NULL, 0。
 * 仅表示是否成功入队。未初始化、参数无效或队列已满时立即返回 false。 */
bool work_queue_submit(work_queue_handler_t handler, const void *data, size_t size);

#endif /* WORK_QUEUE_H */
