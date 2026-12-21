#include "conf_mb_server.h"
#include "charge_config_system.h"
#include "modbus_reg_map.h"
#include "nanomodbus.h"
#include "log.h"

LOG_MODULE_REGISTER(mb_server, LOG_LEVEL_DBG);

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

static int write_slave_addr(void *ctx, uint16_t offset, uint16_t count, const uint16_t *data)
{
    CONFIG_SYSTEM_T *cfg = ctx;
    if (offset != 0 || count != 1 || data[0] < 1 || data[0] > 247)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }

    cfg->modbus_slave_addr = (uint8_t)data[0];
    return NMBS_ERROR_NONE;
}

static int write_baudrate(void *ctx, uint16_t offset, uint16_t count, const uint16_t *data)
{
    CONFIG_SYSTEM_T *cfg = ctx;
    if (offset != 0 || count != 2)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }

    const uint32_t value = ((uint32_t)data[0] << 16) | data[1];
    if (value != 9600 && value != 19200 && value != 115200)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }

    cfg->modbus_baudrate = value;
    return NMBS_ERROR_NONE;
}

static int write_mac_auth(void *ctx, uint16_t offset, uint16_t count, const uint16_t *data)
{
    CONFIG_SYSTEM_T *cfg = ctx;
    if (offset != 0 || count != 1 || data[0] > 1)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }

    cfg->mac_auth_enabled = (uint8_t)data[0];
    return NMBS_ERROR_NONE;
}

/* FC03 从 0x0000 读 5 个寄存器，初值为 0001 0001 C200 0000 0100。 */
static const modbus_entry_t entries[] = {
    /* 偏移、数量、变量、类型、权限、完整写、写入回调 */
    {REG_SLAVE_ADDR, 1, &test_system.modbus_slave_addr, MODBUS_TYPE_U8,  MODBUS_REG_RW, true,  write_slave_addr},
    {REG_BAUDRATE,   2, &test_system.modbus_baudrate,   MODBUS_TYPE_U32, MODBUS_REG_RW, true,  write_baudrate},
    {REG_MAC_AUTH,   1, &test_system.mac_auth_enabled,  MODBUS_TYPE_U8,  MODBUS_REG_RW, true,  write_mac_auth},
    {REG_VERSION,    1, &test_version,                  MODBUS_TYPE_U16, MODBUS_REG_RO, false, NULL},
};

static const size_t entry_count = sizeof(entries) / sizeof(entries[0]);

static int system_read(uint16_t offset, uint16_t count, uint16_t *data)
{
    LOG_ASYNC_D("mb read: [%d](%d)", offset, count);
    return modbus_entry_read(entries, entry_count, offset, count, data);
}

static int system_write(uint16_t offset, uint16_t count, const uint16_t *data)
{
    /* 先修改副本。任一参数校验失败时，整批写入均不生效。 */
    CONFIG_SYSTEM_T pending = test_system;
    const int result = modbus_entry_write(entries, entry_count, offset, count, data, &pending);
    if (result == NMBS_ERROR_NONE)
    {
        test_system = pending;
    }
    return result;
}

static const modbus_region_t regions[] = {
    {0x0000, 0x0100, system_read, system_write},
};

void conf_mb_init(void)
{
    modbus_region_init(regions, sizeof(regions) / sizeof(regions[0]));
}
