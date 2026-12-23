#include "charge_config_billing.h"
#include "charge_config_internal.h"
#include <string.h>

static CONFIG_BILLING_T s_config;

void charge_config_billing_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
    s_config.currency_precision = 2;
    for (size_t i = 0; i < CHARGE_CONFIG_TARIFF_SLOT_NUM; ++i)
    {
        s_config.tariff[i].start_hour = 0xFF;
    }
}

bool charge_config_billing_get(CONFIG_BILLING_T *out)
{
    return config_table_copy(out, &s_config, sizeof(s_config));
}

CONFIG_BILLING_T *charge_config_billing_instance(void)
{
    return &s_config;
}
