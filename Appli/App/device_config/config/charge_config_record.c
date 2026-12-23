#include "charge_config_boot.h"
#include "charge_config_internal.h"

static boot_fw_record_t s_config;

bool charge_config_record_publish(const boot_fw_record_t *snapshot)
{
    return config_table_copy(&s_config, snapshot, sizeof(s_config));
}

const boot_fw_record_t *charge_config_record_instance(void)
{
    return &s_config;
}
