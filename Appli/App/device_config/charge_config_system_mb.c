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

static int on_write_slave_addr(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t addr = *(const uint8_t *)field;
    return addr >= 1 && addr <= 247 ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int on_write_baudrate(void *ctx, void *field)
{
    (void)ctx;
    static const uint32_t supported_baudrates[] = {
        9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600,
    };
    const size_t count = sizeof(supported_baudrates) / sizeof(supported_baudrates[0]);
    const uint32_t baudrate = *(const uint32_t *)field;

    for (size_t i = 0; i < count; ++i)
    {
        if (baudrate == supported_baudrates[i])
        {
            return NMBS_ERROR_NONE;
        }
    }
    return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int on_write_mac_auth(void *ctx, void *field)
{
    (void)ctx;
    return *(const uint8_t *)field <= 1 ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static const modbus_entry_t entries[] = {
    /* 寄存器偏移、数量、字段字节偏移、类型、权限、完整写、可选写入回调 */
    {REG_SLAVE_ADDR, 1, offsetof(CONFIG_SYSTEM_T, modbus_slave_addr), MODBUS_TYPE_U8,  MODBUS_REG_RW, true, on_write_slave_addr},
    {REG_BAUDRATE,   2, offsetof(CONFIG_SYSTEM_T, modbus_baudrate),   MODBUS_TYPE_U32, MODBUS_REG_RW, true, on_write_baudrate},
    {REG_MAC_AUTH,   1, offsetof(CONFIG_SYSTEM_T, mac_auth_enabled),  MODBUS_TYPE_U8,  MODBUS_REG_RW, true, on_write_mac_auth},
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
