#include "charge_config_system_mb.h"
#include "conf_mb_server.h"
#include "modbus_reg_map.h"
#include "nanomodbus.h"
#include "log.h"
#include <stddef.h>

LOG_MODULE_REGISTER(mb_server, LOG_LEVEL_DBG);

static CONFIG_SYSTEM_T *s_system;

enum
{
    REG_SLAVE_ADDR = 0x00,
    REG_BAUDRATE   = 0x01,
    REG_MAC_AUTH   = 0x03,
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

static const modbus_entry_t entries[] = {
    /* 寄存器偏移、数量、字段字节偏移、类型、权限、完整写、写入回调 */
    {REG_SLAVE_ADDR, 1, offsetof(CONFIG_SYSTEM_T, modbus_slave_addr), MODBUS_TYPE_U8,  MODBUS_REG_RW, true, write_slave_addr},
    {REG_BAUDRATE,   2, offsetof(CONFIG_SYSTEM_T, modbus_baudrate),   MODBUS_TYPE_U32, MODBUS_REG_RW, true, write_baudrate},
    {REG_MAC_AUTH,   1, offsetof(CONFIG_SYSTEM_T, mac_auth_enabled),  MODBUS_TYPE_U8,  MODBUS_REG_RW, true, write_mac_auth},
};

static const size_t entry_count = sizeof(entries) / sizeof(entries[0]);

void charge_config_system_mb_init(CONFIG_SYSTEM_T *config)
{
    s_system = config;
}

int charge_config_system_mb_read(uint16_t offset, uint16_t count, uint16_t *data)
{
    if (s_system == NULL)
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }
    LOG_ASYNC_D("mb read: [%d](%d)", offset, count);
    if (!charge_config_lock())
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }

    const int result = modbus_entry_read(entries, entry_count, offset, count, data, s_system);
    charge_config_unlock();
    return result;
}

int charge_config_system_mb_write(uint16_t offset, uint16_t count, const uint16_t *data)
{
    if (s_system == NULL)
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }

    if (!charge_config_lock())
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }

    /* 先修改副本。任一参数校验失败时，整批写入均不生效。 */
    CONFIG_SYSTEM_T pending = *s_system;
    const int result = modbus_entry_write(entries, entry_count, offset, count, data, &pending);
    if (result == NMBS_ERROR_NONE)
    {
        *s_system = pending;
    }
    charge_config_unlock();
    return result;
}
