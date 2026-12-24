#include "charge_config_billing_mb.h"
#include "config_table_internal.h"

typedef CONFIG_BILLING_T CONFIG_T;
static CONFIG_T *s_config;

static int check_precision(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value == 2 || value == 3) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_slot_hour(void *ctx, void *field)
{
    (void)ctx;
    const uint8_t value = *(const uint8_t *)field;
    return (value <= 23 || value == 0xFF) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}
static const modbus_entry_t entries[] = {
    STRING(0x00, currency_code, RW, check_currency),
    ENTRY(0x02, currency_precision, U8, 1, RW, check_precision),
    ENTRY(0x03, local_billing_enabled, U8, 1, RW, check_flag),
    ENTRY(0x04, pos_pre_deduct, U32, 2, RW, NULL),
    ENTRY(0x06, service_fee_unit, U8, 1, RW, check_flag),
    ENTRY(0x07, tariff[0].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x08, tariff[0].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x09, tariff[0].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x0B, tariff[0].service_fee, U32, 2, RW, NULL),
    ENTRY(0x0D, tariff[1].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x0E, tariff[1].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x0F, tariff[1].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x11, tariff[1].service_fee, U32, 2, RW, NULL),
    ENTRY(0x13, tariff[2].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x14, tariff[2].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x15, tariff[2].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x17, tariff[2].service_fee, U32, 2, RW, NULL),
    ENTRY(0x19, tariff[3].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x1A, tariff[3].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x1B, tariff[3].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x1D, tariff[3].service_fee, U32, 2, RW, NULL),
    ENTRY(0x1F, tariff[4].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x20, tariff[4].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x21, tariff[4].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x23, tariff[4].service_fee, U32, 2, RW, NULL),
    ENTRY(0x25, tariff[5].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x26, tariff[5].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x27, tariff[5].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x29, tariff[5].service_fee, U32, 2, RW, NULL),
    ENTRY(0x2B, tariff[6].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x2C, tariff[6].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x2D, tariff[6].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x2F, tariff[6].service_fee, U32, 2, RW, NULL),
    ENTRY(0x31, tariff[7].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x32, tariff[7].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x33, tariff[7].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x35, tariff[7].service_fee, U32, 2, RW, NULL),
    ENTRY(0x37, tariff[8].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x38, tariff[8].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x39, tariff[8].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x3B, tariff[8].service_fee, U32, 2, RW, NULL),
    ENTRY(0x3D, tariff[9].start_hour, U8, 1, RW, check_slot_hour),
    ENTRY(0x3E, tariff[9].start_minute, U8, 1, RW, check_minute),
    ENTRY(0x3F, tariff[9].electricity_price, U32, 2, RW, NULL),
    ENTRY(0x41, tariff[9].service_fee, U32, 2, RW, NULL),
};

void charge_config_billing_mb_init(CONFIG_BILLING_T *config)
{
    s_config = config;
}

int charge_config_billing_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data)
{
    (void)server;
    return config_table_write(entries, ENTRY_COUNT, s_config, sizeof(*s_config), offset, count, data);
}

int charge_config_billing_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
