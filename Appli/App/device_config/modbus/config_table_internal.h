#pragma once

#include "charge_config_internal.h"
#include "modbus_entry.h"
#include "nanomodbus.h"
#include <string.h>

/* CONFIG_T 是各模块的 RAM 数据类型。数组成员按实际容量映射，包括结尾 NUL。 */
#define FIELD_SIZE(member) sizeof(((CONFIG_T *)0)->member)
#define ENTRY(reg, member, kind, words, mode, hook) \
    { (reg), (words), offsetof(CONFIG_T, member), MODBUS_TYPE_##kind, MODBUS_REG_##mode, \
      true, (hook), FIELD_SIZE(member) }
#define STRING(reg, member, mode, hook) \
    ENTRY(reg, member, STRING, (FIELD_SIZE(member) + 1U) / 2U, mode, hook)
#define ENTRY_COUNT (sizeof(entries) / sizeof(entries[0]))

int config_table_read(const modbus_entry_t *entries, size_t length, const void *config,
                      uint16_t offset, uint16_t count, uint16_t *data);
int config_table_write(const modbus_entry_t *entries, size_t length, void *config,
                       void *pending, size_t size, uint16_t offset, uint16_t count, const uint16_t *data);
int check_flag(void *ctx, void *field);
int check_minute(void *ctx, void *field);
int check_currency(void *ctx, void *field);
