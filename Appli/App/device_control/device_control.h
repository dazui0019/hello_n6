#ifndef DEVICE_CONTROL_H
#define DEVICE_CONTROL_H

#include "ch340.h"

/* 只提交模式切换请求，返回 true 表示入队成功。 */
bool device_control_request_ch340_mode(ch340_mode_t mode);

#endif
