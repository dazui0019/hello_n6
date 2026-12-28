#include "shell.h"
#include "shell/port/shell_port.h"

static int32_t cmd_clear(int32_t argc, char **argv)
{
    (void)argc;
    (void)argv;

    shell_port_write_str("\x1B[2J\x1B[H");

    return 0;
}

SHELL_CMD_EXPORT(clear, cmd_clear, "Clear terminal screen");
