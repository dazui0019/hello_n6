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
#include "main.h"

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
}
