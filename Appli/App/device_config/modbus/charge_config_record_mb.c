#include "charge_config_record_mb.h"
#include "config_table_internal.h"

typedef boot_fw_record_t CONFIG_T;
static const CONFIG_T *s_config;

static const modbus_entry_t entries[] = {
    ENTRY(0x000, header, BYTES, FIELD_SIZE(header) / 2, RO, NULL),
    ENTRY(0x200, signature, BYTES, FIELD_SIZE(signature) / 2, RO, NULL),
    ENTRY(0x400, certificate, BYTES, FIELD_SIZE(certificate) / 2, RO, NULL),
};

void charge_config_record_mb_init(const boot_fw_record_t *config)
{
    s_config = config;
}

int charge_config_record_mb_read(uint16_t offset, uint16_t count, uint16_t *data)
{
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
