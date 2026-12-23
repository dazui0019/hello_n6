#pragma once

#include "charge_config_tables.h"
#include <stddef.h>

/* 仅供配置实现和启动绑定使用。业务读取使用各模块的 get 接口。 */
bool charge_config_lock(void);
void charge_config_unlock(void);
bool config_table_copy(void *dest, const void *src, size_t size);

CONFIG_SYSTEM_T *charge_config_system_instance(void);
CONFIG_SERVER_T *charge_config_server_instance(void);
CONFIG_NETWORK_T *charge_config_network_instance(void);
CONFIG_OCPP_T *charge_config_ocpp_instance(void);
CONFIG_CHARGING_T *charge_config_charging_instance(void);
CONFIG_ELECTRICAL_T *charge_config_electrical_instance(void);
CONFIG_BILLING_T *charge_config_billing_instance(void);
CONFIG_HMI_T *charge_config_hmi_instance(void);
const CONFIG_POS_ORDER_T *charge_config_pos_instance(void);
const BOOT_PKG_INFO_T *charge_config_boot_instance(void);
const boot_fw_record_t *charge_config_record_instance(void);
