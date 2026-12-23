#include "charge_config_network.h"
#include "charge_config_internal.h"
#include <string.h>

static CONFIG_NETWORK_T s_config;

void charge_config_network_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
}

bool charge_config_network_get(CONFIG_NETWORK_T *out)
{
    return config_table_copy(out, &s_config, sizeof(s_config));
}

CONFIG_NETWORK_T *charge_config_network_instance(void)
{
    return &s_config;
}
