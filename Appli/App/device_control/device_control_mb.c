#include "device_control_mb.h"
#include "device_control.h"
#include "shell.h"
#include "nanomodbus.h"
#include <stddef.h>

enum
{
    REG_CH340_MODE = 0x00,
};

int device_control_mb_read(modbus_server_t *server, uint16_t offset, uint16_t count, uint16_t *data)
{
    (void)server;
    if (data == NULL || count == 0)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }
    if (count != 1)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }

    switch (offset)
    {
    case REG_CH340_MODE:
        data[0] = ch340_get_mode() == CH340_MODE_MODBUS ? 1U : 0U;
        return NMBS_ERROR_NONE;
    default:
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
}

/* 等 Modbus 应答发送完成后再释放 CH340。 */
static void switch_to_shell(void)
{
    (void)device_control_set_ch340_mode(CH340_MODE_SHELL);
}

int device_control_mb_write(modbus_server_t *server, uint16_t offset, uint16_t count, const uint16_t *data)
{
    if (data == NULL || count == 0)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }
    if (count != 1)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }

    switch (offset)
    {
    case REG_CH340_MODE:
        if (data[0] > 1U)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }
        if (data[0] == 1U)
        {
            return shell_request_modbus() ? NMBS_ERROR_NONE : NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
        }
        return modbus_server_set_post_action(server, switch_to_shell)
            ? NMBS_ERROR_NONE : NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
    default:
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
}
