#include "charge_config_network_mb.h"
#include "config_table_internal.h"

typedef CONFIG_NETWORK_T CONFIG_T;
static CONFIG_T *s_config;

static const modbus_entry_t entries[] = {
    ENTRY(0x00, offline_mode_enabled, U8, 1, RW, check_flag),
    ENTRY(0x01, ethernet_enabled, U8, 1, RW, check_flag),
    ENTRY(0x02, lte_enabled, U8, 1, RW, check_flag),
    ENTRY(0x03, wifi_enabled, U8, 1, RW, check_flag),
    ENTRY(0x04, auto_switch_enabled, U8, 1, RW, check_flag),
    ENTRY(0x05, auto_switch_time_s, U16, 1, RW, NULL),
    STRING(0x06, apn, RW, NULL),
    STRING(0x16, apn_user, RW, NULL),
    STRING(0x26, apn_password, WO, NULL),
    STRING(0x36, lte_dns_primary, RW, NULL),
    STRING(0x3E, lte_dns_backup, RW, NULL),
    STRING(0x46, wifi_ssid, RW, NULL),
    STRING(0x56, wifi_password, WO, NULL),
    ENTRY(0x76, wifi_dhcp_enabled, U8, 1, RW, check_flag),
    STRING(0x77, wifi_static_ip, RW, NULL),
    STRING(0x7F, wifi_subnet_mask, RW, NULL),
    STRING(0x87, wifi_default_gateway, RW, NULL),
    STRING(0x8F, wifi_dns_primary, RW, NULL),
    STRING(0x97, wifi_dns_backup, RW, NULL),
    ENTRY(0x9F, w5500_0_dhcp_enabled, U8, 1, RW, check_flag),
    STRING(0xA0, w5500_0_static_ip, RW, NULL),
    STRING(0xA8, w5500_0_subnet_mask, RW, NULL),
    STRING(0xB0, w5500_0_default_gateway, RW, NULL),
    STRING(0xB8, w5500_0_dns_primary, RW, NULL),
    STRING(0xC0, w5500_0_dns_backup, RW, NULL),
    ENTRY(0xC8, w5500_1_dhcp_enabled, U8, 1, RW, check_flag),
    STRING(0xC9, w5500_1_static_ip, RW, NULL),
    STRING(0xD1, w5500_1_subnet_mask, RW, NULL),
    STRING(0xD9, w5500_1_default_gateway, RW, NULL),
    STRING(0xE1, w5500_1_dns_primary, RW, NULL),
    STRING(0xE9, w5500_1_dns_backup, RW, NULL),
};

void charge_config_network_mb_init(CONFIG_NETWORK_T *config)
{
    s_config = config;
}

int charge_config_network_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data)
{
    (void)server;
    return config_table_write(entries, ENTRY_COUNT, s_config, sizeof(*s_config), offset, count, data);
}

int charge_config_network_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    return config_table_read(entries, ENTRY_COUNT, s_config, offset, count, data);
}
