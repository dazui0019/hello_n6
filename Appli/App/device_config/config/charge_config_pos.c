#include "charge_config_pos.h"
#include "charge_config_internal.h"

static CONFIG_POS_ORDER_T s_config;

bool charge_config_pos_publish(const CONFIG_POS_ORDER_T *snapshot)
{
    return config_table_copy(&s_config, snapshot, sizeof(s_config));
}

const CONFIG_POS_ORDER_T *charge_config_pos_instance(void)
{
    return &s_config;
}
