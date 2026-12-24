#include "charge_config_boot_mb.h"
#include "config_table_internal.h"

typedef CONFIG_BOOT_T CONFIG_T;
static const CONFIG_T *s_config;

static const modbus_entry_t entries[] = {
    ENTRY(0x00, info.valid, U8, 1, RO, NULL),
    STRING(0x01, info.hw_version, RO, NULL),
    STRING(0x1B, info.sw_version, RO, NULL),
    STRING(0x35, info.model, RO, NULL),
    ENTRY(0x4F, info.bin_size, U32, 2, RO, NULL),
    ENTRY(0x51, info.bin_sha256, BYTES, 16, RO, NULL),
    ENTRY(0x61, info.signature_crc, U16, 1, RO, NULL),
    ENTRY(0x62, info.certificate_crc, U16, 1, RO, NULL),
    ENTRY(0x100, record.header, BYTES, FIELD_SIZE(record.header) / 2, RO, NULL),
    ENTRY(0x300, record.signature, BYTES, FIELD_SIZE(record.signature) / 2, RO, NULL),
    ENTRY(0x500, record.certificate, BYTES, FIELD_SIZE(record.certificate) / 2, RO, NULL),
};

void charge_config_boot_mb_init(const CONFIG_BOOT_T *config)
{
    s_config = config;
}

int charge_config_boot_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
