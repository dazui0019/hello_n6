#include "charge_config_system_mb.h"
#include "config_table_internal.h"
#include "log.h"

LOG_MODULE_REGISTER(mb_server, LOG_LEVEL_DBG);

typedef CONFIG_SYSTEM_T CONFIG_T;
static CONFIG_SYSTEM_T *s_system;

enum
{
    REG_SLAVE_ADDR = 0x00,
    REG_BAUDRATE   = 0x01,
    REG_MAC_AUTH   = 0x03,
    REG_POWER_CTRL = 0x04,
    REG_POS_AUTH   = 0x05,
    REG_RFID_AUTH  = 0x06,
    REG_CAN_ADDR_1 = 0x07,
    REG_CAN_ADDR_2 = 0x08,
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

static int on_write_flag(void *ctx, void *field)
{
    (void)ctx;
    return *(const uint8_t *)field <= 1 ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static const modbus_entry_t entries[] = {
    ENTRY(REG_SLAVE_ADDR, modbus_slave_addr,         U8,  1, RW, on_write_slave_addr),
    ENTRY(REG_BAUDRATE,   modbus_baudrate,           U32, 2, RW, on_write_baudrate),
    ENTRY(REG_MAC_AUTH,   mac_auth_enabled,          U8,  1, RW, on_write_flag),
    ENTRY(REG_POWER_CTRL, modbus_power_ctrl_enabled, U8,  1, RW, on_write_flag),
    ENTRY(REG_POS_AUTH,   pos_auth_enabled,          U8,  1, RW, on_write_flag),
    ENTRY(REG_RFID_AUTH,  rfid_auth_enabled,         U8,  1, RW, on_write_flag),
    ENTRY(REG_CAN_ADDR_1, split_can_addr[0],         U8,  1, RW, NULL),
    ENTRY(REG_CAN_ADDR_2, split_can_addr[1],         U8,  1, RW, NULL),
};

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

    const int result = modbus_entry_read(entries, ENTRY_COUNT, offset, count, data, s_system);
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
    const int result = modbus_entry_write(entries, ENTRY_COUNT, offset, count, data, &pending);
    if (result == NMBS_ERROR_NONE)
    {
        *s_system = pending;
    }
    charge_config_unlock();
    return result;
}
