#include "charge_config_charging_mb.h"
#include "config_table_internal.h"

typedef CONFIG_CHARGING_T CONFIG_T;
static CONFIG_T *s_config;

static int check_soc(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value <= 100) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}
static const modbus_entry_t entries[] = {
    ENTRY(0x00, mac_auto_countdown_enabled, U8, 1, RW, check_flag),
    ENTRY(0x01, lcd_direct_stop_enabled, U8, 1, RW, check_flag),
    ENTRY(0x02, mac_auto_countdown_s, U16, 1, RW, NULL),
    ENTRY(0x03, grid_power_limit_w, U32, 2, RW, NULL),
    ENTRY(0x05, boost_mode_enabled, U8, 1, RW, check_flag),
    ENTRY(0x06, soc_limit_percent, U8, 1, RW, check_soc),
    ENTRY(0x07, offline.pnc_enabled, U8, 1, RW, check_flag),
    STRING(0x10, offline.card[0], RW, NULL),
    STRING(0x19, offline.card[1], RW, NULL),
    STRING(0x22, offline.card[2], RW, NULL),
    STRING(0x2B, offline.card[3], RW, NULL),
    STRING(0x34, offline.card[4], RW, NULL),
    STRING(0x3D, offline.card[5], RW, NULL),
    STRING(0x46, offline.card[6], RW, NULL),
    STRING(0x4F, offline.card[7], RW, NULL),
    STRING(0x58, offline.card[8], RW, NULL),
    STRING(0x61, offline.card[9], RW, NULL),
    STRING(0x6A, offline.card[10], RW, NULL),
    STRING(0x73, offline.card[11], RW, NULL),
    STRING(0x7C, offline.card[12], RW, NULL),
    STRING(0x85, offline.card[13], RW, NULL),
    STRING(0x8E, offline.card[14], RW, NULL),
    STRING(0x97, offline.card[15], RW, NULL),
    STRING(0xA0, offline.card[16], RW, NULL),
    STRING(0xA9, offline.card[17], RW, NULL),
    STRING(0xB2, offline.card[18], RW, NULL),
    STRING(0xBB, offline.card[19], RW, NULL),
    STRING(0xC4, offline.card[20], RW, NULL),
    STRING(0xCD, offline.card[21], RW, NULL),
    STRING(0xD6, offline.card[22], RW, NULL),
    STRING(0xDF, offline.card[23], RW, NULL),
    STRING(0xE8, offline.card[24], RW, NULL),
    STRING(0xF1, offline.card[25], RW, NULL),
    STRING(0xFA, offline.card[26], RW, NULL),
    STRING(0x103, offline.card[27], RW, NULL),
    STRING(0x10C, offline.card[28], RW, NULL),
    STRING(0x115, offline.card[29], RW, NULL),
    STRING(0x11E, offline.card[30], RW, NULL),
    STRING(0x127, offline.card[31], RW, NULL),
    STRING(0x130, offline.card[32], RW, NULL),
    STRING(0x139, offline.card[33], RW, NULL),
    STRING(0x142, offline.card[34], RW, NULL),
    STRING(0x14B, offline.card[35], RW, NULL),
    STRING(0x154, offline.card[36], RW, NULL),
    STRING(0x15D, offline.card[37], RW, NULL),
    STRING(0x166, offline.card[38], RW, NULL),
    STRING(0x16F, offline.card[39], RW, NULL),
    STRING(0x178, offline.card[40], RW, NULL),
    STRING(0x181, offline.card[41], RW, NULL),
    STRING(0x18A, offline.card[42], RW, NULL),
    STRING(0x193, offline.card[43], RW, NULL),
    STRING(0x19C, offline.card[44], RW, NULL),
    STRING(0x1A5, offline.card[45], RW, NULL),
    STRING(0x1AE, offline.card[46], RW, NULL),
    STRING(0x1B7, offline.card[47], RW, NULL),
    STRING(0x1C0, offline.card[48], RW, NULL),
    STRING(0x1C9, offline.card[49], RW, NULL),
    STRING(0x200, offline.vin[0], RW, NULL),
    STRING(0x209, offline.vin[1], RW, NULL),
    STRING(0x212, offline.vin[2], RW, NULL),
    STRING(0x21B, offline.vin[3], RW, NULL),
    STRING(0x224, offline.vin[4], RW, NULL),
    STRING(0x22D, offline.vin[5], RW, NULL),
    STRING(0x236, offline.vin[6], RW, NULL),
    STRING(0x23F, offline.vin[7], RW, NULL),
    STRING(0x248, offline.vin[8], RW, NULL),
    STRING(0x251, offline.vin[9], RW, NULL),
    STRING(0x25A, offline.vin[10], RW, NULL),
    STRING(0x263, offline.vin[11], RW, NULL),
    STRING(0x26C, offline.vin[12], RW, NULL),
    STRING(0x275, offline.vin[13], RW, NULL),
    STRING(0x27E, offline.vin[14], RW, NULL),
    STRING(0x287, offline.vin[15], RW, NULL),
    STRING(0x290, offline.vin[16], RW, NULL),
    STRING(0x299, offline.vin[17], RW, NULL),
    STRING(0x2A2, offline.vin[18], RW, NULL),
    STRING(0x2AB, offline.vin[19], RW, NULL),
    STRING(0x2B4, offline.vin[20], RW, NULL),
    STRING(0x2BD, offline.vin[21], RW, NULL),
    STRING(0x2C6, offline.vin[22], RW, NULL),
    STRING(0x2CF, offline.vin[23], RW, NULL),
    STRING(0x2D8, offline.vin[24], RW, NULL),
    STRING(0x2E1, offline.vin[25], RW, NULL),
    STRING(0x2EA, offline.vin[26], RW, NULL),
    STRING(0x2F3, offline.vin[27], RW, NULL),
    STRING(0x2FC, offline.vin[28], RW, NULL),
    STRING(0x305, offline.vin[29], RW, NULL),
    STRING(0x30E, offline.vin[30], RW, NULL),
    STRING(0x317, offline.vin[31], RW, NULL),
    STRING(0x320, offline.vin[32], RW, NULL),
    STRING(0x329, offline.vin[33], RW, NULL),
    STRING(0x332, offline.vin[34], RW, NULL),
    STRING(0x33B, offline.vin[35], RW, NULL),
    STRING(0x344, offline.vin[36], RW, NULL),
    STRING(0x34D, offline.vin[37], RW, NULL),
    STRING(0x356, offline.vin[38], RW, NULL),
    STRING(0x35F, offline.vin[39], RW, NULL),
    STRING(0x368, offline.vin[40], RW, NULL),
    STRING(0x371, offline.vin[41], RW, NULL),
    STRING(0x37A, offline.vin[42], RW, NULL),
    STRING(0x383, offline.vin[43], RW, NULL),
    STRING(0x38C, offline.vin[44], RW, NULL),
    STRING(0x395, offline.vin[45], RW, NULL),
    STRING(0x39E, offline.vin[46], RW, NULL),
    STRING(0x3A7, offline.vin[47], RW, NULL),
    STRING(0x3B0, offline.vin[48], RW, NULL),
    STRING(0x3B9, offline.vin[49], RW, NULL),
};

void charge_config_charging_mb_init(CONFIG_CHARGING_T *config)
{
    s_config = config;
}

int charge_config_charging_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data)
{
    (void)server;
    return config_table_write(entries, ENTRY_COUNT, s_config, sizeof(*s_config), offset, count, data);
}

int charge_config_charging_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
