#include "device_control.h"
#include "log.h"
#include "work_queue.h"
#include <string.h>

LOG_MODULE_REGISTER(device_control);

static void ch340_mode_work(const void *data, size_t size)
{
    ch340_mode_t mode;
    if (data == NULL || size != sizeof(mode))
    {
        return;
    }
    memcpy(&mode, data, sizeof(mode));
    LOG_I("CH340 mode request: %s", mode == CH340_MODE_MODBUS ? "Modbus" : "Shell");
    /* TODO: 实际切换方式待定。 */
}

bool device_control_request_ch340_mode(ch340_mode_t mode)
{
    if (mode != CH340_MODE_SHELL && mode != CH340_MODE_MODBUS)
    {
        return false;
    }
    return work_queue_submit(ch340_mode_work, &mode, sizeof(mode));
}
