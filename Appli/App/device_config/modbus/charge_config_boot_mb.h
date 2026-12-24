#pragma once

#include "modbus_server.h"
#include "charge_config_boot.h"

/* 服务启动前绑定，实例在服务运行期间必须有效。 */
void charge_config_boot_mb_init(const CONFIG_BOOT_T *config);
int charge_config_boot_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data);
