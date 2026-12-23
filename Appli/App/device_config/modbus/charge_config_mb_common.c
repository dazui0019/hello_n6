#include "config_table_internal.h"

int config_table_read(const modbus_entry_t *entries, size_t length, const void *config,
                      uint16_t offset, uint16_t count, uint16_t *data)
{
    if (config == NULL || !charge_config_lock())
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }
    const int result = modbus_entry_read(entries, length, offset, count, data, config);
    charge_config_unlock();
    return result;
}

int config_table_write(const modbus_entry_t *entries, size_t length, void *config,
                       void *pending, size_t size, uint16_t offset, uint16_t count, const uint16_t *data)
{
    if (config == NULL || !charge_config_lock())
    {
        return NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    }
    memcpy(pending, config, size);
    const int result = modbus_entry_write(entries, length, offset, count, data, pending);
    if (result == NMBS_ERROR_NONE)
    {
        memcpy(config, pending, size);
    }
    charge_config_unlock();
    return result;
}

int check_flag(void *ctx, void *field)
{
    (void)ctx;
    return *(const uint8_t *)field <= 1 ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

int check_minute(void *ctx, void *field)
{
    (void)ctx;
    return *(const uint8_t *)field < 60 ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

int check_currency(void *ctx, void *field)
{
    (void)ctx;
    const char *code = field;
    if (code[0] == '\0')
    {
        return NMBS_ERROR_NONE; /* 未配置 */
    }
    for (size_t i = 0; i < 3; ++i)
    {
        if (code[i] < 'A' || code[i] > 'Z')
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }
    }
    return NMBS_ERROR_NONE;
}
