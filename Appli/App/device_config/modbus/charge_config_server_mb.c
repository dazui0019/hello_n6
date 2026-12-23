#include "charge_config_server_mb.h"
#include "config_table_internal.h"

typedef CONFIG_SERVER_T CONFIG_T;
static CONFIG_SERVER_T *s_server;

enum
{
    REG_OCPP_URL      = 0x00,
    REG_HTTP_AUTH_KEY = 0x40,
    REG_VENDOR        = 0x60,
    REG_MODEL         = 0x70,
};

static const modbus_entry_t entries[] = {
    STRING(REG_OCPP_URL,      ocpp_url,      RW, NULL),
    STRING(REG_HTTP_AUTH_KEY, http_auth_key, WO, NULL),
    STRING(REG_VENDOR,        vendor,        RW, NULL),
    STRING(REG_MODEL,         model,         RW, NULL),
};

void charge_config_server_mb_init(CONFIG_SERVER_T *config)
{
    s_server = config;
}

int charge_config_server_mb_read(uint16_t offset, uint16_t count, uint16_t *data)
{
    if (s_server == NULL)
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }
    if (!charge_config_lock())
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }

    const int result = modbus_entry_read(entries, ENTRY_COUNT, offset, count, data, s_server);
    charge_config_unlock();
    return result;
}

int charge_config_server_mb_write(uint16_t offset, uint16_t count, const uint16_t *data)
{
    if (s_server == NULL)
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }

    if (!charge_config_lock())
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }

    /* 锁内复用静态副本，避免占用任务栈。 */
    static CONFIG_SERVER_T pending;
    pending = *s_server;
    const int result = modbus_entry_write(entries, ENTRY_COUNT, offset, count, data, &pending);
    if (result == NMBS_ERROR_NONE)
    {
        *s_server = pending;
    }
    charge_config_unlock();
    return result;
}
