#ifndef DEVICE_CONTROL_MB_H
#define DEVICE_CONTROL_MB_H

#include <stdint.h>

int device_control_mb_read(uint16_t offset, uint16_t count, uint16_t *data);
int device_control_mb_write(uint16_t offset, uint16_t count, const uint16_t *data);

#endif
