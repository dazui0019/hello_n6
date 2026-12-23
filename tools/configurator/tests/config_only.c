#include <assert.h>
#include <stdio.h>
#include "charge_config_tables.h"

int main(void)
{
    assert(charge_config_tables_init());
    CHARGE_CONFIG_SYSTEM_T system = {0};
    CONFIG_CHARGING_T charging;
    CONFIG_BILLING_T billing;
    charge_config_system_get(&system);
    assert(system.system.modbus_slave_addr == 1 && system.system.modbus_baudrate == 115200);
    assert(charge_config_charging_get(&charging) && charging.soc_limit_percent == 100);
    assert(charge_config_billing_get(&billing) && billing.tariff[0].start_hour == 0xFF);
    CONFIG_POS_ORDER_T pos = {0};
    assert(charge_config_pos_publish(&pos));
    puts("PASS: configuration initialization and snapshots without Modbus");
    return 0;
}
