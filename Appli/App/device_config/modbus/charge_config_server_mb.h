#ifndef CHARGE_CONFIG_SERVER_MB_H
#define CHARGE_CONFIG_SERVER_MB_H

#include "modbus_server.h"
#include "charge_config_server.h"

/* 在启动 Modbus 服务前绑定，配置实例须在服务运行期间保持有效。 */
void charge_config_server_mb_init(CONFIG_SERVER_T *config);
int charge_config_server_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data);
int charge_config_server_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data);

#endif
