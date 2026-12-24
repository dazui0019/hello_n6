#ifndef DEVICE_CONTROL_MB_H
#define DEVICE_CONTROL_MB_H

#include "modbus_server.h"
#include <stdint.h>

int device_control_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data);
int device_control_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data);

#endif
