#include "charge_config_hmi.h"
#include "charge_config_internal.h"
#include <string.h>

static CONFIG_HMI_T s_config;

void charge_config_hmi_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
    memcpy(s_config.account[CHARGE_CONFIG_HMI_AUTH_READWRITE][0].username, "admin", sizeof("admin"));
    s_config.local_time.month = 1;
    s_config.local_time.day = 1;
    s_config.tariff.magic = CHARGE_CONFIG_HMI_TARIFF_MAGIC;
    s_config.tariff.version = CHARGE_CONFIG_HMI_TARIFF_VERSION;
    s_config.tariff.slot_count = 1;
    s_config.tariff.currency_precision = 2;
}

bool charge_config_hmi_get(CONFIG_HMI_T *out)
{
    return config_table_copy(out, &s_config, sizeof(s_config));
}

CONFIG_HMI_T *charge_config_hmi_instance(void)
{
    return &s_config;
}
