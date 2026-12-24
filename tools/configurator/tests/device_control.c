#include "device_control.h"
#include "modbus_region.h"
#include <assert.h>
#include <stdio.h>

static ch340_mode_t actual_mode;
static bool fail_switch;

ch340_mode_t ch340_get_mode(void) { return actual_mode; }

bool ch340_set_mode(ch340_mode_t mode)
{
    assert(mode == CH340_MODE_SHELL || mode == CH340_MODE_MODBUS);
    if (fail_switch)
        return false;
    actual_mode = mode;
    return true;
}

void check_device_control(void)
{
    const modbus_region_t *region = modbus_region_find(0x1000);
    assert(region && region->start == 0x1000 && region->read && region->write);
    uint16_t value = 1;
    assert(region->read(NULL, 1, 1, &value) == 2);
    assert(region->write(NULL, 1, 1, &value) == 2);
    assert(region->write(NULL, 0, 2, (uint16_t[]){1, 0}) == 2);
    assert(region->write(NULL, 0, 1, (uint16_t[]){2}) == 3);
    assert(!device_control_set_ch340_mode((ch340_mode_t)2));

    actual_mode = CH340_MODE_SHELL;
    assert(!region->write(NULL, 0, 1, &value));
    assert(!region->read(NULL, 0, 1, &value) && value == 1);

    fail_switch = true;
    assert(region->write(NULL, 0, 1, (uint16_t[]){0}) == 4);
    assert(!region->read(NULL, 0, 1, &value) && value == 1);
    fail_switch = false;
    assert(!region->write(NULL, 0, 1, (uint16_t[]){0}));
    assert(!region->read(NULL, 0, 1, &value) && value == 0);
    puts("PASS: synchronous CH340 mode changes and switch failure");
}
