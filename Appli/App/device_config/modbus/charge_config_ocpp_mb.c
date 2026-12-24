#include "charge_config_ocpp_mb.h"
#include "config_table_internal.h"

typedef CONFIG_OCPP_T CONFIG_T;
static CONFIG_T *s_config;

static const modbus_entry_t entries[] = {
    ENTRY(0x00, always_boot_notification, U8, 1, RW, check_flag),
    ENTRY(0x01, always_heartbeat, U8, 1, RW, check_flag),
    ENTRY(0x02, connect_delay_s, U16, 1, RW, NULL),
    ENTRY(0x03, pos_transaction_report, U8, 1, RW, check_flag),
    ENTRY(0x04, status_notify_recon_send_only_change, U8, 1, RW, check_flag),
    ENTRY(0x05, oca_certification_mode, U8, 1, RW, check_flag),
    ENTRY(0x06, forbid_remote_auth_after_unplug, U8, 1, RW, check_flag),
    ENTRY(0x07, offline_metervalue_enabled, U8, 1, RW, check_flag),
};

void charge_config_ocpp_mb_init(CONFIG_OCPP_T *config)
{
    s_config = config;
}

int charge_config_ocpp_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data)
{
    (void)server;
    return config_table_write(entries, ENTRY_COUNT, s_config, sizeof(*s_config), offset, count, data);
}

int charge_config_ocpp_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
