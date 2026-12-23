#include "charge_config_server_mb.h"
#include "conf_mb_server.h"
#include "modbus_reg_map.h"
#include "nanomodbus.h"

#include <stddef.h>

static CONFIG_SERVER_T *s_server;

enum
{
    REG_OCPP_URL      = 0x00,
    REG_HTTP_AUTH_KEY = 0x40,
    REG_VENDOR        = 0x60,
    REG_MODEL         = 0x70,
};

static const modbus_entry_t entries[] = {
    {REG_OCPP_URL, CHARGE_CONFIG_OCPP_URL_MAX_LEN / 2, offsetof(CONFIG_SERVER_T, ocpp_url),
     MODBUS_TYPE_STRING, MODBUS_REG_RW, true, NULL},
    {REG_HTTP_AUTH_KEY, CHARGE_CONFIG_HTTP_AUTH_KEY_MAX_LEN / 2, offsetof(CONFIG_SERVER_T, http_auth_key),
     MODBUS_TYPE_STRING, MODBUS_REG_WO, true, NULL},
    {REG_VENDOR, CHARGE_CONFIG_VENDOR_MAX_LEN / 2, offsetof(CONFIG_SERVER_T, vendor),
     MODBUS_TYPE_STRING, MODBUS_REG_RW, true, NULL},
    {REG_MODEL, CHARGE_CONFIG_MODEL_MAX_LEN / 2, offsetof(CONFIG_SERVER_T, model),
     MODBUS_TYPE_STRING, MODBUS_REG_RW, true, NULL},
};

static const size_t entry_count = sizeof(entries) / sizeof(entries[0]);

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

    const int result = modbus_entry_read(entries, entry_count, offset, count, data, s_server);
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
    const int result = modbus_entry_write(entries, entry_count, offset, count, data, &pending);
    if (result == NMBS_ERROR_NONE)
    {
        *s_server = pending;
    }
    charge_config_unlock();
    return result;
}
