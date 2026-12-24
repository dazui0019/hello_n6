#ifndef DEVICE_CONTROL_H
#define DEVICE_CONTROL_H

#include "ch340.h"

/* 同步切换 CH340 模式，调用方负责等待当前协议发送完成。 */
bool device_control_set_ch340_mode(ch340_mode_t mode);

#endif
