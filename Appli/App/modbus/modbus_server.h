#ifndef CONF_MB_SERVER_H
#define CONF_MB_SERVER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct modbus_server modbus_server_t;
typedef void (*modbus_post_action_t)(void);

/* 仅在单播寄存器读写回调中注册，每次请求限一个，重复注册返回 false。
 * 正常应答发送成功后，由当前 Modbus 任务执行一次，回调应尽快返回。 */
bool modbus_server_set_post_action(modbus_server_t *server, modbus_post_action_t action);

void modbus_server_init(void);
bool modbus_ch340_ready(void);
void modbus_ch340_receive(const uint8_t *data, uint16_t len);

#endif
