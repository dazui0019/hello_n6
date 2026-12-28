#ifndef _SHELL_H
#define _SHELL_H

#include <stdbool.h>
#include <stddef.h>
#include "lwshell.h"

#define SHELL_CMD_EXPORT(cmd, func, help)               \
    static const lwshell_cmd_t __shell_cmd_##cmd       \
    __attribute__((used, section(".shell_cmd"), aligned(4))) = { \
        .fn   = func,                                  \
        .name = #cmd,                                  \
        .desc = help,                                  \
    }

void shell_init();
/* 命令回调中可读取当前 Shell 的命令表。 */
const lwshell_t *shell_get_instance(void);
/* CH340 处于 Shell 模式且没有待处理的切换请求。 */
bool shell_active(void);
/* 请求 Shell 排空 TX 后切换到 Modbus，返回 true 表示请求已受理。 */
bool shell_request_modbus(void);
bool shell_log_submit(const void *log, size_t size);

#endif /* _SHELL_H */
