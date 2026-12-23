#ifndef CONF_MB_SERVER_H
#define CONF_MB_SERVER_H

#include <stdbool.h>
#include <stdint.h>

void modbus_server_init(void);
bool modbus_ch340_ready(void);
void modbus_ch340_receive(const uint8_t *data, uint16_t len);

#endif
