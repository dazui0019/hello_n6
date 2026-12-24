#include "modbus_map.h"
#include "modbus_region.h"

#include "conf_mb_server.h"
#include "device_control_mb.h"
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

/* modbus_region_find() 使用二分查找，Region 必须按起始地址升序排列。 */
static const modbus_region_t regions[] = {
    /* 设备控制 */
    {0x1000, 0x0100, device_control_mb_read, device_control_mb_write},
    /* 设备配置 */
    {0x2000, 0x0100, charge_config_server_mb_read, charge_config_server_mb_write},
    {0x2200, 0x0100, charge_config_ocpp_mb_read, charge_config_ocpp_mb_write},
    {0x2800, 0x0100, charge_config_network_mb_read, charge_config_network_mb_write},
    {0x3000, 0x0400, charge_config_charging_mb_read, charge_config_charging_mb_write},
    {0x4000, 0x0100, charge_config_billing_mb_read, charge_config_billing_mb_write},
    {0x5000, 0x0200, charge_config_hmi_mb_read, charge_config_hmi_mb_write},
    {0x6000, 0x0100, charge_config_system_mb_read, charge_config_system_mb_write},
    {0x7000, 0x0200, charge_config_pos_mb_read, NULL},
    {0x8000, 0x1000, charge_config_boot_mb_read, NULL},
    {0xF000, 0x0100, charge_config_electrical_mb_read, charge_config_electrical_mb_write},
};

void modbus_map_init(void)
{
    conf_mb_init(); /* 配置表映射 */
    modbus_region_init(regions, sizeof(regions) / sizeof(regions[0]));
}
