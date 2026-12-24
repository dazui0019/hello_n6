#ifndef MODBUS_REGION_H
#define MODBUS_REGION_H

#include "modbus_server.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 回调使用区域内的相对寄存器地址，count 以 16 位寄存器为单位。 */
/* server 仅供当前回调同步使用，不应保存或传给其他任务。 */
typedef int (*modbus_region_read_t)(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data);
typedef int (*modbus_region_write_t)(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data);

/* Region：分配给模块的连续逻辑地址区间 [start, start + count)。 */
typedef struct
{
    uint16_t start;              /* Modbus 绝对起始地址 */
    uint16_t count;              /* 区域寄存器数 */
    modbus_region_read_t read;
    modbus_region_write_t write;
} modbus_region_t;

/* 启动时注册区域表，count 为区域个数。表按起始地址升序排列且互不重叠，
 * 仅保存表指针，表在使用期间必须保持有效。 */
void modbus_region_init(const modbus_region_t *regions, size_t count);

/* 按绝对地址查找所属区域，未命中返回 NULL。
 * 调用方检查请求长度及回调，再用 address - region->start 分发请求。 */
const modbus_region_t *modbus_region_find(uint16_t address);

#ifdef __cplusplus
}
#endif

#endif /* MODBUS_REGION_H */
