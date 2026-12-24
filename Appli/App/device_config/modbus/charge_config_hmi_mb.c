#include "charge_config_hmi_mb.h"
#include "config_table_internal.h"

typedef CONFIG_HMI_T CONFIG_T;
static CONFIG_T *s_config;

static int check_language(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value < CHARGE_CONFIG_HMI_LANG_MAX) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_month(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value >= 1 && value <= 12) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_day(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value >= 1 && value <= 31) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_hour(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value <= 23) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_slot_count(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value >= 1 && value <= CHARGE_CONFIG_HMI_TARIFF_SLOT_NUM) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_tariff_precision(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value <= 3) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_admin_text(const char *text, size_t min_len, size_t max_len)
{
    const size_t len = strlen(text);
    if (len < min_len || len > max_len)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }
    for (size_t i = 0; i < len; ++i)
    {
        if (text[i] < 0x20 || text[i] > 0x7E)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }
    }
    return NMBS_ERROR_NONE;
}

static int check_admin_name(void *ctx, void *field)
{
    (void)ctx;
    return check_admin_text(field, 1, CHARGE_CONFIG_HMI_USERNAME_LEN - 1);
}

static int check_admin_password(void *ctx, void *field)
{
    (void)ctx;
    return check_admin_text(field, CHARGE_CONFIG_HMI_ADMIN_PASSWORD_MIN_LEN,
                            CHARGE_CONFIG_HMI_ADMIN_PASSWORD_MAX_LEN);
}
static const modbus_entry_t entries[] = {
    ENTRY(0x00, charge_mode_input_enabled, U8, 1, RW, check_flag),
    ENTRY(0x01, bilingual_enabled, U8, 1, RW, check_flag),
    ENTRY(0x02, first_language, U8, 1, RW, check_language),
    ENTRY(0x03, second_language, U8, 1, RW, check_language),
    STRING(0x04, lcd_version_text, RW, NULL),
    ENTRY(0x14, lcd_sleep_s, U16, 1, RW, NULL),
    STRING(0x15, qrcode[0], RW, NULL),
    STRING(0x79, qrcode[1], RW, NULL),
    STRING(0xDD, account[0][0].username, RW, NULL),
    STRING(0xE6, account[0][0].password, WO, NULL),
    STRING(0xEF, account[0][1].username, RW, NULL),
    STRING(0xF8, account[0][1].password, WO, NULL),
    STRING(0x101, account[0][2].username, RW, NULL),
    STRING(0x10A, account[0][2].password, WO, NULL),
    STRING(0x113, account[0][3].username, RW, NULL),
    STRING(0x11C, account[0][3].password, WO, NULL),
    STRING(0x125, account[0][4].username, RW, NULL),
    STRING(0x12E, account[0][4].password, WO, NULL),
    STRING(0x137, account[1][0].username, RW, check_admin_name),
    STRING(0x140, account[1][0].password, WO, check_admin_password),
    STRING(0x149, account[1][1].username, RW, NULL),
    STRING(0x152, account[1][1].password, WO, NULL),
    STRING(0x15B, account[1][2].username, RW, NULL),
    STRING(0x164, account[1][2].password, WO, NULL),
    STRING(0x16D, account[1][3].username, RW, NULL),
    STRING(0x176, account[1][3].password, WO, NULL),
    STRING(0x17F, account[1][4].username, RW, NULL),
    STRING(0x188, account[1][4].password, WO, NULL),
    ENTRY(0x191, server_time_sync_disabled, U8, 1, RW, check_flag),
    ENTRY(0x192, local_time.year, U16, 1, RW, NULL),
    ENTRY(0x193, local_time.month, U8, 1, RW, check_month),
    ENTRY(0x194, local_time.day, U8, 1, RW, check_day),
    ENTRY(0x195, local_time.hour, U8, 1, RW, check_hour),
    ENTRY(0x196, local_time.minute, U8, 1, RW, check_minute),
    ENTRY(0x197, local_time.second, U8, 1, RW, check_minute),
    ENTRY(0x198, time_offset_min, I16, 1, RW, NULL),
    ENTRY(0x199, tariff.magic, U32, 2, RO, NULL),
    ENTRY(0x19B, tariff.version, U16, 1, RO, NULL),
    ENTRY(0x19C, tariff.slot_count, U8, 1, RW, check_slot_count),
    ENTRY(0x19D, tariff.currency_precision, U8, 1, RW, check_tariff_precision),
    STRING(0x19E, tariff.currency_code, RW, check_currency),
    ENTRY(0x1A0, tariff.slots[0].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1A1, tariff.slots[0].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1A2, tariff.slots[0].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1A4, tariff.slots[1].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1A5, tariff.slots[1].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1A6, tariff.slots[1].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1A8, tariff.slots[2].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1A9, tariff.slots[2].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1AA, tariff.slots[2].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1AC, tariff.slots[3].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1AD, tariff.slots[3].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1AE, tariff.slots[3].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1B0, tariff.slots[4].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1B1, tariff.slots[4].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1B2, tariff.slots[4].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1B4, tariff.slots[5].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1B5, tariff.slots[5].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1B6, tariff.slots[5].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1B8, tariff.slots[6].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1B9, tariff.slots[6].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1BA, tariff.slots[6].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1BC, tariff.slots[7].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1BD, tariff.slots[7].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1BE, tariff.slots[7].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1C0, tariff.slots[8].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1C1, tariff.slots[8].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1C2, tariff.slots[8].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1C4, tariff.slots[9].start_hour, U8, 1, RW, check_hour),
    ENTRY(0x1C5, tariff.slots[9].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1C6, tariff.slots[9].electricity_price, U32, 2, RW, NULL),
};

void charge_config_hmi_mb_init(CONFIG_HMI_T *config)
{
    s_config = config;
}

int charge_config_hmi_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data)
{
    (void)server;
    return config_table_write(entries, ENTRY_COUNT, s_config, sizeof(*s_config), offset, count, data);
}

int charge_config_hmi_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
