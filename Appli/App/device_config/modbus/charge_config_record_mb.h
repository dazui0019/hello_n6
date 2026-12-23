#pragma once

#include "charge_config_boot.h"

/* 服务启动前绑定，实例在服务运行期间必须有效。 */
void charge_config_record_mb_init(const boot_fw_record_t *config);
int charge_config_record_mb_read(uint16_t offset, uint16_t count, uint16_t *data);
