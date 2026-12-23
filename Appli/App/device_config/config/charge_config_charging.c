#include "charge_config_charging.h"
#include "charge_config_internal.h"
#include <string.h>

static CONFIG_CHARGING_T s_config;

void charge_config_charging_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
    s_config.soc_limit_percent = 100;
}

bool charge_config_charging_get(CONFIG_CHARGING_T *out)
{
    return config_table_copy(out, &s_config, sizeof(s_config));
}

CONFIG_CHARGING_T *charge_config_charging_instance(void)
{
    return &s_config;
}
