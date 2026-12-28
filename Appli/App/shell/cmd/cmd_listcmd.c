#include "shell.h"
#include "shell/port/shell_port.h"
#include <string.h>

static bool print_command(const lwshell_cmd_t *cmd)
{
    static const char spaces[] = "                ";
    const size_t width = sizeof(spaces) - 1U;
    size_t name_len = strlen(cmd->name);
    size_t padding = name_len < width ? width - name_len : 1U;
    const char *line = cmd->desc != NULL ? cmd->desc : "";

    if (!shell_port_write_bytes(cmd->name, name_len)) {
        return false;
    }

    do {
        size_t len = strcspn(line, "\r\n");
        if (!shell_port_write_bytes(spaces, padding) ||
            !shell_port_write_bytes(line, len) ||
            !shell_port_write_str("\r\n")) {
            return false;
        }

        /* 续行去掉原用法文本的缩进，与首行描述对齐。 */
        line += len;
        line += strspn(line, "\r\n \t");
        padding = width;
    } while (*line != '\0');

    return true;
}

static int32_t cmd_listcmd(int32_t argc, char **argv)
{
    (void)argc;
    (void)argv;
    const lwshell_t *shell = shell_get_instance();
    if (shell == NULL || !shell_port_write_str("List of registered commands\r\n")) {
        return -1;
    }

#if LWSHELL_CFG_USE_DYNAMIC_COMMANDS
    for (size_t i = 0; i < shell->dynamic_cmds_cnt; ++i) {
        if (!print_command(&shell->dynamic_cmds[i])) {
            return -1;
        }
    }
#endif
    for (size_t i = 0; i < shell->static_cmds_cnt; ++i) {
        if (!print_command(&shell->static_cmds[i])) {
            return -1;
        }
    }
    return 0;
}

SHELL_CMD_EXPORT(listcmd, cmd_listcmd, "listcmd - list registered commands");
