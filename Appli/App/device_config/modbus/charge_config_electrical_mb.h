#pragma once

#include "modbus_server.h"
#include "charge_config_electrical.h"

/* 服务启动前绑定，实例在服务运行期间必须有效。 */
void charge_config_electrical_mb_init(CONFIG_ELECTRICAL_T *config);
int charge_config_electrical_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data);
int charge_config_electrical_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data);
