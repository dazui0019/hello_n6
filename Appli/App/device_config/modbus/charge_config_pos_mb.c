#include "charge_config_pos_mb.h"
#include "config_table_internal.h"

typedef CONFIG_POS_ORDER_T CONFIG_T;
static const CONFIG_T *s_config;

static const modbus_entry_t entries[] = {
    ENTRY(0x00, valid[0], U8, 1, RO, NULL),
    ENTRY(0x01, stage[0], U8, 1, RO, NULL),
    ENTRY(0x02, connector_index[0], U8, 1, RO, NULL),
    ENTRY(0x03, amount_scale[0], U8, 1, RO, NULL),
    ENTRY(0x04, amount_valid[0], U8, 1, RO, NULL),
    ENTRY(0x05, amount[0], I64, 4, RO, NULL),
    STRING(0x09, reference[0], RO, NULL),
    STRING(0x1B, host_reference[0], RO, NULL),
    STRING(0x2D, host_data[0], MASKED, NULL),
    STRING(0xAF, account[0], MASKED, NULL),
    ENTRY(0x100, valid[1], U8, 1, RO, NULL),
    ENTRY(0x101, stage[1], U8, 1, RO, NULL),
    ENTRY(0x102, connector_index[1], U8, 1, RO, NULL),
    ENTRY(0x103, amount_scale[1], U8, 1, RO, NULL),
    ENTRY(0x104, amount_valid[1], U8, 1, RO, NULL),
    ENTRY(0x105, amount[1], I64, 4, RO, NULL),
    STRING(0x109, reference[1], RO, NULL),
    STRING(0x11B, host_reference[1], RO, NULL),
    STRING(0x12D, host_data[1], MASKED, NULL),
    STRING(0x1AF, account[1], MASKED, NULL),
};

void charge_config_pos_mb_init(const CONFIG_POS_ORDER_T *config)
{
    s_config = config;
}

int charge_config_pos_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
