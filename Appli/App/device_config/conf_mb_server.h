#ifndef DEVICE_CONFIG_CONF_MB_SERVER_H
#define DEVICE_CONFIG_CONF_MB_SERVER_H

#include <stdbool.h>

void conf_mb_init(void);

/* 配置读写和业务快照共用，仅供任务上下文调用。 */
bool charge_config_lock(void);
void charge_config_unlock(void);

#endif
