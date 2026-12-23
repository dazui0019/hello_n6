#include "charge_config_ocpp.h"
#include "charge_config_internal.h"
#include <string.h>

static CONFIG_OCPP_T s_config;

void charge_config_ocpp_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
}

bool charge_config_ocpp_get(CONFIG_OCPP_T *out)
{
    return config_table_copy(out, &s_config, sizeof(s_config));
}

CONFIG_OCPP_T *charge_config_ocpp_instance(void)
{
    return &s_config;
}
