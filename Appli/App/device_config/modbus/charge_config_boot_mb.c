#include "charge_config_boot_mb.h"
#include "config_table_internal.h"

typedef BOOT_PKG_INFO_T CONFIG_T;
static const CONFIG_T *s_config;

static const modbus_entry_t entries[] = {
    ENTRY(0x00, valid, U8, 1, RO, NULL),
    STRING(0x01, hw_version, RO, NULL),
    STRING(0x1B, sw_version, RO, NULL),
    STRING(0x35, model, RO, NULL),
    ENTRY(0x4F, bin_size, U32, 2, RO, NULL),
    ENTRY(0x51, bin_sha256, BYTES, 16, RO, NULL),
    ENTRY(0x61, signature_crc, U16, 1, RO, NULL),
    ENTRY(0x62, certificate_crc, U16, 1, RO, NULL),
};

void charge_config_boot_mb_init(const BOOT_PKG_INFO_T *config)
{
    s_config = config;
}

int charge_config_boot_mb_read(uint16_t offset, uint16_t count, uint16_t *data)
{
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
