#ifndef MODBUS_ENTRY_H
#define MODBUS_ENTRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    MODBUS_TYPE_U8,
    MODBUS_TYPE_U16,
    MODBUS_TYPE_U32,
    MODBUS_TYPE_STRING
} modbus_reg_type_t;

typedef enum
{
    MODBUS_REG_RO = 1,
    MODBUS_REG_WO = 2,
    MODBUS_REG_RW = MODBUS_REG_RO | MODBUS_REG_WO
} modbus_reg_access_t;

/* Entry：模块内部的参数条目。 */
typedef struct
{
    uint16_t offset;
    uint16_t count;
    void *data;
    modbus_reg_type_t type;
    modbus_reg_access_t access;
    bool full_write;

    bool range_check;
    uint32_t min;
    uint32_t max;
} modbus_entry_t;

/* 按区域内的寄存器偏移查找所属条目，未命中返回 NULL。 */
const modbus_entry_t *modbus_entry_find(const modbus_entry_t *entries, size_t entry_count,
                                        uint16_t offset);

/* offset 和 count 均以寄存器为单位，可从条目中间开始读，也可跨连续条目。
 * U8/U16 每个元素占一个寄存器，U32 每个元素占两个寄存器，高字在前。
 * STRING 每个寄存器两个字符，高字节在前，遇到 NUL 后补零。 */
int modbus_entry_read(const modbus_entry_t *entries, size_t entry_count,
                      uint16_t offset, uint16_t count, uint16_t *data);

#ifdef __cplusplus
}
#endif

#endif /* MODBUS_ENTRY_H */
