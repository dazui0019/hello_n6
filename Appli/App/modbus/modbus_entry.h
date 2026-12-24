#ifndef MODBUS_ENTRY_H
#define MODBUS_ENTRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 一个寄存器为 16 位。整数数组按下标顺序映射，count = 元素数 × 每个元素占用的寄存器数。
 * STRING 和 BYTES 每个寄存器存两个字节，首字节在高位，count = (字段字节数 + 1) / 2。
 * 字段长度为奇数时，最后一个寄存器的低字节读零、写入忽略。 */
typedef enum
{
    MODBUS_TYPE_U8,     /* uint8_t，每个元素占 1 个寄存器，使用低字节，写入值不得超过 255 */
    MODBUS_TYPE_U16,    /* uint16_t，每个元素占 1 个寄存器 */
    MODBUS_TYPE_U32,    /* uint32_t，每个元素占 2 个寄存器，高字在前 */
    MODBUS_TYPE_STRING, /* char 数组，ASCII 字符串，容量包含结尾 NUL，首个 NUL 后补零 */
    MODBUS_TYPE_I16,    /* int16_t，每个元素占 1 个寄存器，按补码传输 */
    MODBUS_TYPE_ENUM,   /* 单个无符号枚举，占 1 个寄存器，内存宽度为 1、2 或 4 字节，写入范围 0～255 */
    MODBUS_TYPE_I64,    /* int64_t，每个元素占 4 个寄存器，按补码传输，高字在前 */
    MODBUS_TYPE_BYTES   /* uint8_t 数组，原样传输所有字节，0x00 不表示结束 */
} modbus_reg_type_t;

/* 连续读取时，WO 和 MASKED 仅在响应中填零，不修改原值，后续条目继续读取。
 * 写入 RO 或 MASKED 时，整条请求返回异常 0x02（非法数据地址）。
 * 允许写入的条目仍须通过 full_write、数据格式和 on_write 等检查。 */
typedef enum
{
    MODBUS_REG_RO = 1,                             /* 只读：读取实际值，禁止写入 */
    MODBUS_REG_WO = 2,                             /* 只写：读取返回零，允许写入 */
    MODBUS_REG_RW = MODBUS_REG_RO | MODBUS_REG_WO, /* 读写：读取实际值，允许写入 */
    MODBUS_REG_MASKED = 4                          /* 屏蔽：读取返回零，禁止写入 */
} modbus_reg_access_t;

/* 每个条目解码后立即调用，ctx 为待提交的配置副本，field 指向其中的完整字段。
 * 可校验或修改副本，返回 0 继续，返回 Modbus 异常码中止本次请求。
 * 后续条目仍可能覆盖关联字段或写入失败，外部通知应在整批提交后执行。 */
typedef int (*modbus_entry_on_write_t)(void *ctx, void *field);

/* Entry：模块内部的参数条目。 */
typedef struct
{
    uint16_t offset;     /* 相对 Region 起点的寄存器偏移 */
    uint16_t count;      /* 占用的寄存器数量 */
    size_t data_offset;  /* 相对 ctx 的字节偏移，用 offsetof(结构体类型, 成员) 定义 */
    modbus_reg_type_t type;
    modbus_reg_access_t access;
    bool full_write;
    modbus_entry_on_write_t on_write; /* 可选，NULL 表示仅执行通用写入 */
    uint16_t field_size; /* 字段实际字节数。为 0 时 STRING 和 BYTES 按 count * 2 计算 */
} modbus_entry_t;

/* Entry 表须按 offset 升序排列，区间互不重叠，允许留空。
 * 按区域内的寄存器偏移二分查找所属条目，未命中返回 NULL。 */
const modbus_entry_t *modbus_entry_find(const modbus_entry_t *entries, size_t entry_count,
                                        uint16_t offset);

/* ctx 指向映射表对应的结构体实例。offset 和 count 均以寄存器为单位。
 * U8/U16 每个元素占一个寄存器，U32 每个元素占两个寄存器，高字在前。
 * STRING 遇到 NUL 后补零。BYTES 按原始长度读写，奇数长度时末尾低字节读零、写入忽略。
 * 只写条目按请求范围返回零，未映射地址仍返回非法地址异常。 */
int modbus_entry_read(const modbus_entry_t *entries, size_t entry_count,
                      uint16_t offset, uint16_t count, uint16_t *data, const void *ctx);

/* 检查写权限和 full_write，按类型写入副本后执行可选的 on_write。
 * 出错立即返回，ctx 中可能已有部分修改，调用方仅在成功时提交副本。 */
int modbus_entry_write(const modbus_entry_t *entries, size_t entry_count,
                       uint16_t offset, uint16_t count, const uint16_t *data, void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* MODBUS_ENTRY_H */
