#include "charge_config_system.h"
#include "charge_config_internal.h"
#include <string.h>

static CONFIG_SYSTEM_T s_config;

void charge_config_system_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
    s_config.modbus_slave_addr = 1;
    s_config.modbus_baudrate = 115200;
}

void charge_config_system_save(void)
{
    return;
}

bool charge_config_system_get(CONFIG_SYSTEM_T *out)
{
    return config_table_copy(out, &s_config, sizeof(s_config));
}

CONFIG_SYSTEM_T *charge_config_system_instance(void)
{
    return &s_config;
}
