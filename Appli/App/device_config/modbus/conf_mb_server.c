#include "conf_mb_server.h"
#include "charge_config_internal.h"
#include "charge_config_system_mb.h"
#include "charge_config_server_mb.h"
#include "charge_config_network_mb.h"
#include "charge_config_ocpp_mb.h"
#include "charge_config_charging_mb.h"
#include "charge_config_electrical_mb.h"
#include "charge_config_billing_mb.h"
#include "charge_config_hmi_mb.h"
#include "charge_config_pos_mb.h"
#include "charge_config_boot_mb.h"
#include "charge_config_record_mb.h"
#include "modbus_region.h"
#include "main.h"

/* modbus_region_find() 使用二分查找，Region 必须按起始地址升序排列。 */
static const modbus_region_t regions[] = {
    {0x2000, 0x0100, charge_config_server_mb_read, charge_config_server_mb_write},
    {0x2200, 0x0100, charge_config_ocpp_mb_read, charge_config_ocpp_mb_write},
    {0x2800, 0x0100, charge_config_network_mb_read, charge_config_network_mb_write},
    {0x3000, 0x0400, charge_config_charging_mb_read, charge_config_charging_mb_write},
    {0x4000, 0x0100, charge_config_billing_mb_read, charge_config_billing_mb_write},
    {0x5000, 0x0200, charge_config_hmi_mb_read, charge_config_hmi_mb_write},
    {0x6000, 0x0100, charge_config_system_mb_read, charge_config_system_mb_write},
    {0x7000, 0x0200, charge_config_pos_mb_read, NULL},
    {0x8000, 0x0100, charge_config_boot_mb_read, NULL},
    {0x9000, 0x0C00, charge_config_record_mb_read, NULL},
    {0xF000, 0x0100, charge_config_electrical_mb_read, charge_config_electrical_mb_write},
};

void conf_mb_init(void)
{
    if (!charge_config_tables_init())
    {
        Error_Handler();
        return;
    }

    charge_config_system_mb_init(charge_config_system_instance());
    charge_config_server_mb_init(charge_config_server_instance());
    charge_config_network_mb_init(charge_config_network_instance());
    charge_config_ocpp_mb_init(charge_config_ocpp_instance());
    charge_config_charging_mb_init(charge_config_charging_instance());
    charge_config_electrical_mb_init(charge_config_electrical_instance());
    charge_config_billing_mb_init(charge_config_billing_instance());
    charge_config_hmi_mb_init(charge_config_hmi_instance());
    charge_config_pos_mb_init(charge_config_pos_instance());
    charge_config_boot_mb_init(charge_config_boot_instance());
    charge_config_record_mb_init(charge_config_record_instance());

    modbus_region_init(regions, sizeof(regions) / sizeof(regions[0]));
}
