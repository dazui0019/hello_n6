#include "charge_config_server_mb.h"
#include "conf_mb_server.h"
#include "modbus_reg_map.h"
#include "nanomodbus.h"

#include <stddef.h>
#include <string.h>

static CONFIG_SERVER_T *s_server;

enum
{
    REG_OCPP_URL      = 0x00,
    REG_HTTP_AUTH_KEY = 0x40,
    REG_VENDOR        = 0x60,
    REG_MODEL         = 0x70,
};

/* 每个寄存器高字节在前。整段写入，ASCII 串以 NUL 结束，剩余字节补零。 */
static int write_string(char *dest, size_t capacity, uint16_t offset,
                        uint16_t count, const uint16_t *data)
{
    if (offset != 0 || count * 2U != capacity)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }

    for (size_t i = 0; i < capacity; ++i)
    {
        const uint16_t word = data[i / 2];
        const uint8_t ch = (i % 2 == 0) ? (uint8_t)(word >> 8) : (uint8_t)word;
        if (ch == 0)
        {
            memset(dest + i, 0, capacity - i);
            return NMBS_ERROR_NONE;
        }
        if (ch > 0x7F)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }
        dest[i] = (char)ch;
    }
    return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int write_ocpp_url(void *ctx, uint16_t offset, uint16_t count, const uint16_t *data)
{
    CONFIG_SERVER_T *cfg = ctx;
    return write_string(cfg->ocpp_url, sizeof(cfg->ocpp_url), offset, count, data);
}

static int write_http_auth_key(void *ctx, uint16_t offset, uint16_t count, const uint16_t *data)
{
    CONFIG_SERVER_T *cfg = ctx;
    return write_string(cfg->http_auth_key, sizeof(cfg->http_auth_key), offset, count, data);
}

static int write_vendor(void *ctx, uint16_t offset, uint16_t count, const uint16_t *data)
{
    CONFIG_SERVER_T *cfg = ctx;
    return write_string(cfg->vendor, sizeof(cfg->vendor), offset, count, data);
}

static int write_model(void *ctx, uint16_t offset, uint16_t count, const uint16_t *data)
{
    CONFIG_SERVER_T *cfg = ctx;
    return write_string(cfg->model, sizeof(cfg->model), offset, count, data);
}

static const modbus_entry_t entries[] = {
    {REG_OCPP_URL, CHARGE_CONFIG_OCPP_URL_MAX_LEN / 2, offsetof(CONFIG_SERVER_T, ocpp_url),
     MODBUS_TYPE_STRING, MODBUS_REG_RW, true, write_ocpp_url},
    {REG_HTTP_AUTH_KEY, CHARGE_CONFIG_HTTP_AUTH_KEY_MAX_LEN / 2, offsetof(CONFIG_SERVER_T, http_auth_key),
     MODBUS_TYPE_STRING, MODBUS_REG_WO, true, write_http_auth_key},
    {REG_VENDOR, CHARGE_CONFIG_VENDOR_MAX_LEN / 2, offsetof(CONFIG_SERVER_T, vendor),
     MODBUS_TYPE_STRING, MODBUS_REG_RW, true, write_vendor},
    {REG_MODEL, CHARGE_CONFIG_MODEL_MAX_LEN / 2, offsetof(CONFIG_SERVER_T, model),
     MODBUS_TYPE_STRING, MODBUS_REG_RW, true, write_model},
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
