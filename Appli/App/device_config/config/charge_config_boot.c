#include "charge_config_boot.h"
#include "charge_config_internal.h"

static CONFIG_BOOT_T s_config;

bool charge_config_boot_publish(const BOOT_PKG_INFO_T *snapshot)
{
    return config_table_copy(&s_config.info, snapshot, sizeof(s_config.info));
}

bool charge_config_record_publish(const boot_fw_record_t *snapshot)
{
    return config_table_copy(&s_config.record, snapshot, sizeof(s_config.record));
}

const CONFIG_BOOT_T *charge_config_boot_instance(void)
{
    return &s_config;
}
