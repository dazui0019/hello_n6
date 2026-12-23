#include "charge_config_boot.h"
#include "charge_config_internal.h"

static BOOT_PKG_INFO_T s_config;

bool charge_config_boot_publish(const BOOT_PKG_INFO_T *snapshot)
{
    return config_table_copy(&s_config, snapshot, sizeof(s_config));
}

const BOOT_PKG_INFO_T *charge_config_boot_instance(void)
{
    return &s_config;
}
