#include "charge_config_electrical_mb.h"
#include "config_table_internal.h"

typedef CONFIG_ELECTRICAL_T CONFIG_T;
static CONFIG_T *s_config;

static int check_segment(void *ctx, void *field)
{
    (void)ctx;
    const CHARGE_CONFIG_SEG_MODE_E value = *(const CHARGE_CONFIG_SEG_MODE_E *)field;
    return (value <= CHARGE_CONFIG_SEG_MODE_POWERSTACK) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_meter(void *ctx, void *field)
{
    (void)ctx;
    const CHARGE_CONFIG_DC_METER_MODEL_E value = *(const CHARGE_CONFIG_DC_METER_MODEL_E *)field;
    return (value <= CHARGE_CONFIG_DC_METER_YADA) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_im(void *ctx, void *field)
{
    (void)ctx;
    const CHARGE_CONFIG_IM_MODEL_E value = *(const CHARGE_CONFIG_IM_MODEL_E *)field;
    return (value == CHARGE_CONFIG_IM_MODEL_GY) ? NMBS_ERROR_NONE : NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
}

static int check_connector(void *ctx, void *field)
{
    CONFIG_T *config = ctx;
    const CHARGE_CONNECTOR_TYPE_E type = *(const CHARGE_CONNECTOR_TYPE_E *)field;
    if (type > CHARGE_CONNECTOR_TYPE_CCS2_LIB ||
        (type == CHARGE_CONNECTOR_TYPE_NONE && field == &config->connector_type[0]))
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }
    return NMBS_ERROR_NONE;
}
static const modbus_entry_t entries[] = {
    STRING(0x00, sn, RW, NULL),
    ENTRY(0x1A, connector_type[0], ENUM, 1, RW, check_connector),
    ENTRY(0x1B, connector_type[1], ENUM, 1, RW, check_connector),
    ENTRY(0x1C, power_limit_w, U32, 2, RW, NULL),
    ENTRY(0x1E, connector_max_voltage_0d1v, U16, 1, RW, NULL),
    ENTRY(0x1F, connector_min_voltage_0d1v, U16, 1, RW, NULL),
    ENTRY(0x20, connector_max_current_0d1a, U16, 1, RW, NULL),
    ENTRY(0x21, connector_min_current_0d1a, U16, 1, RW, NULL),
    ENTRY(0x22, grid_rated_voltage_v, U16, 1, RW, NULL),
    ENTRY(0x23, heater_supported, U8, 1, RW, check_flag),
    ENTRY(0x24, liquid_pump_supported, U8, 1, RW, check_flag),
    ENTRY(0x25, seg_mode, ENUM, 1, RW, check_segment),
    ENTRY(0x26, group_powerunit_num[0], U8, 1, RW, NULL),
    ENTRY(0x27, group_powerunit_num[1], U8, 1, RW, NULL),
    ENTRY(0x28, group_powerunit_num[2], U8, 1, RW, NULL),
    ENTRY(0x29, group_powerunit_num[3], U8, 1, RW, NULL),
    ENTRY(0x2A, powerunit_brand, U8, 1, RW, NULL),
    ENTRY(0x2B, powerunit_power_w, U32, 2, RW, NULL),
    ENTRY(0x2D, dc_meter_model, ENUM, 1, RW, check_meter),
    ENTRY(0x2E, ac_grid_meter_supported, U8, 1, RW, check_flag),
    ENTRY(0x2F, im_model, ENUM, 1, RW, check_im),
    ENTRY(0x30, water_detect_enabled, U8, 1, RW, check_flag),
    ENTRY(0x31, smoke_alarm_enabled, U8, 1, RW, check_flag),
    ENTRY(0x32, aux_24v_supported, U8, 1, RW, check_flag),
    ENTRY(0x33, connector_home_detect[0], U8, 1, RW, check_flag),
    ENTRY(0x34, connector_home_detect[1], U8, 1, RW, check_flag),
    ENTRY(0x35, powerunit_type, U8, 1, RW, NULL),
    ENTRY(0x36, pos_type, U8, 1, RW, check_flag),
    ENTRY(0x37, connector_warn_temperature_0d1c[0], I16, 1, RW, NULL),
    ENTRY(0x38, connector_warn_temperature_0d1c[1], I16, 1, RW, NULL),
    ENTRY(0x39, connector_fault_temperature_0d1c[0], I16, 1, RW, NULL),
    ENTRY(0x3A, connector_fault_temperature_0d1c[1], I16, 1, RW, NULL),
    ENTRY(0x3B, connector_temp_diff_warning_0d1c[0], U16, 1, RW, NULL),
    ENTRY(0x3C, connector_temp_diff_warning_0d1c[1], U16, 1, RW, NULL),
    ENTRY(0x3D, connector_temp_hysteresis_0d1c[0], U16, 1, RW, NULL),
    ENTRY(0x3E, connector_temp_hysteresis_0d1c[1], U16, 1, RW, NULL),
};

void charge_config_electrical_mb_init(CONFIG_ELECTRICAL_T *config)
{
    s_config = config;
}

int charge_config_electrical_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data)
{
    (void)server;
    return config_table_write(entries, ENTRY_COUNT, s_config, sizeof(*s_config), offset, count, data);
}

int charge_config_electrical_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
