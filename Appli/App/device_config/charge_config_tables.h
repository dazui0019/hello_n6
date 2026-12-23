#pragma once

#include <stdbool.h>
#include "charge_config_system.h"
#include "charge_config_server.h"
#include "charge_config_network.h"
#include "charge_config_ocpp.h"
#include "charge_config_charging.h"
#include "charge_config_electrical.h"
#include "charge_config_billing.h"
#include "charge_config_hmi.h"
#include "charge_config_pos.h"
#include "charge_config_boot.h"

/* 启动阶段调用。重复调用保留已有配置，互斥锁创建失败时返回 false。 */
bool charge_config_tables_init(void);
