#include "charge_config_server.h"
#include "charge_config_internal.h"
#include <string.h>

static CONFIG_SERVER_T s_config;

void charge_config_server_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
}

void charge_config_server_save(void)
{
    return;
}

bool charge_config_server_get(CONFIG_SERVER_T *out)
{
    return config_table_copy(out, &s_config, sizeof(s_config));
}

CONFIG_SERVER_T *charge_config_server_instance(void)
{
    return &s_config;
}
