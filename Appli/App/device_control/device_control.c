#include "device_control.h"
#include "log.h"
#include "ch340.h"

LOG_MODULE_REGISTER(device_control);

bool device_control_set_ch340_mode(ch340_mode_t mode)
{
    if (mode != CH340_MODE_SHELL && mode != CH340_MODE_MODBUS)
    {
        return false;
    }

    return ch340_set_mode(mode);
}
