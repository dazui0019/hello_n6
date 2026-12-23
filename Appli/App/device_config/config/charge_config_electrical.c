#include "charge_config_electrical.h"
#include "charge_config_internal.h"
#include <string.h>

static CONFIG_ELECTRICAL_T s_config;

void charge_config_electrical_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
    for (size_t i = 0; i < CHARGE_CONNECTOR_NUM; ++i)
    {
        s_config.connector_type[i] = CHARGE_CONNECTOR_TYPE_GBT;
        s_config.connector_warn_temperature_0d1c[i] = CHARGE_CONFIG_DEFAULT_CONNECTOR_WARN_TEMP_0D1C;
        s_config.connector_fault_temperature_0d1c[i] = CHARGE_CONFIG_DEFAULT_CONNECTOR_FAULT_TEMP_0D1C;
        s_config.connector_temp_diff_warning_0d1c[i] = CHARGE_CONFIG_DEFAULT_CONNECTOR_TEMP_DIFF_0D1C;
        s_config.connector_temp_hysteresis_0d1c[i] = CHARGE_CONFIG_DEFAULT_CONNECTOR_TEMP_HYSTERESIS_0D1C;
    }
}

bool charge_config_electrical_get(CONFIG_ELECTRICAL_T *out)
{
    return config_table_copy(out, &s_config, sizeof(s_config));
}

CONFIG_ELECTRICAL_T *charge_config_electrical_instance(void)
{
    return &s_config;
}
