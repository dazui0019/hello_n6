#include "conf_mb_server.h"
#include "charge_config_system.h"
#include "modbus_reg_map.h"
#include "nanomodbus.h"
#include "log.h"

LOG_MODULE_REGISTER(mb_server);

/* 仅用于主站读写测试，不修改实际站号、USART3 参数或 EEPROM。 */
static CONFIG_SYSTEM_T test_system = {
    .modbus_slave_addr = 1,
    .modbus_baudrate = 115200,
};
static uint16_t test_version = 0x0100;

enum
{
    REG_SLAVE_ADDR = 0x00,
    REG_BAUDRATE   = 0x01,
    REG_MAC_AUTH   = 0x03,
    REG_VERSION    = 0x04,
};

/* FC03 从 0x0000 读 5 个寄存器，初值为 0001 0001 C200 0000 0100。 */
static const modbus_entry_t entries[] = {
    /* 偏移、数量、变量、类型、权限、完整写、范围检查、最小值、最大值 */
    {REG_SLAVE_ADDR, 1, &test_system.modbus_slave_addr, MODBUS_TYPE_U8,  MODBUS_REG_RW, false, true,  1,    247},
    {REG_BAUDRATE,   2, &test_system.modbus_baudrate,   MODBUS_TYPE_U32, MODBUS_REG_RW, true,  true,  9600, 115200},
    {REG_MAC_AUTH,   1, &test_system.mac_auth_enabled,  MODBUS_TYPE_U8,  MODBUS_REG_RW, false, true,  0,    1},
    {REG_VERSION,    1, &test_version,                  MODBUS_TYPE_U16, MODBUS_REG_RO, false, false, 0,    0},
};

static const size_t entry_count = sizeof(entries) / sizeof(entries[0]);

static int system_read(uint16_t offset, uint16_t count, uint16_t *data)
{
    LOG_D("mb read: [%d](%d)", offset, count);
    return modbus_entry_read(entries, entry_count, offset, count, data);
}

static int system_write(uint16_t offset, uint16_t count, const uint16_t *data)
{
    /* 先修改副本。任一参数校验失败时，整批写入均不生效。 */
    CONFIG_SYSTEM_T pending = test_system;
    for (uint16_t i = 0; i < count; )
    {
        const modbus_entry_t *entry = modbus_entry_find(entries, entry_count, offset + i);
        if (entry == NULL || !(entry->access & MODBUS_REG_WO))
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }
        const uint16_t pos = offset + i - entry->offset;
        uint16_t words = entry->count - pos;
        if (words > count - i)
        {
            words = count - i;
        }
        if (entry->full_write && words != entry->count)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }

        uint32_t value = data[i];
        if (entry->type == MODBUS_TYPE_U32)
        {
            const uint32_t old = *(const uint32_t *)entry->data;
            const uint32_t high = pos == 0 ? data[i] : old >> 16;
            const uint32_t low = pos + words == 2 ? data[i + words - 1] : old & 0xFFFFU;
            value = (high << 16) | low;
        }
        if (entry->range_check && (value < entry->min || value > entry->max))
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }

        switch (entry->offset)
        {
        case REG_SLAVE_ADDR:
            pending.modbus_slave_addr = (uint8_t)value;
            break;
        case REG_BAUDRATE:
            if (value != 9600 && value != 19200 && value != 115200)
            {
                return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
            }
            pending.modbus_baudrate = value;
            break;
        case REG_MAC_AUTH:
            pending.mac_auth_enabled = (uint8_t)value;
            break;
        default:
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }
        i += words;
    }
    test_system = pending;
    return NMBS_ERROR_NONE;
}

static const modbus_region_t regions[] = {
    {0x0000, 0x0100, system_read, system_write},
};

void conf_mb_init(void)
{
    modbus_region_init(regions, sizeof(regions) / sizeof(regions[0]));
}
