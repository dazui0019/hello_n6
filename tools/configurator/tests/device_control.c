#include "device_control.h"
#include "modbus_region.h"
#include "work_queue.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static ch340_mode_t actual_mode;
static ch340_mode_t requested_mode;
static work_queue_handler_t pending;

ch340_mode_t ch340_get_mode(void) { return actual_mode; }

/* 模拟只有一个空位的队列，检查提交的目标模式。 */
bool work_queue_submit(work_queue_handler_t fn, const void *data, size_t size)
{
    assert(fn && data && size == sizeof(requested_mode));
    if (pending)
        return false;
    memcpy(&requested_mode, data, size);
    pending = fn;
    return true;
}

void check_device_control(void)
{
    const modbus_region_t *region = modbus_region_find(0x1000);
    assert(region && region->start == 0x1000 && region->read && region->write);
    uint16_t value = 1;
    assert(region->read(1, 1, &value) == 2);
    assert(region->write(1, 1, &value) == 2);
    assert(region->write(0, 2, (uint16_t[]){1, 0}) == 2);
    assert(region->write(0, 1, (uint16_t[]){2}) == 3);
    assert(!pending);

    actual_mode = CH340_MODE_SHELL;
    assert(!region->write(0, 1, &value) && pending);
    assert(region->write(0, 1, (uint16_t[]){0}) == 4);
    assert(requested_mode == CH340_MODE_MODBUS);
    pending(&requested_mode, sizeof(requested_mode));
    pending = NULL;
    assert(!region->read(0, 1, &value) && value == 0);

    actual_mode = CH340_MODE_MODBUS;
    assert(!region->write(0, 1, &value) && pending);
    assert(requested_mode == CH340_MODE_SHELL);
    pending(&requested_mode, sizeof(requested_mode));
    pending = NULL;
    assert(!region->read(0, 1, &value) && value == 1);
    puts("PASS: CH340 mode requests, queue full and unchanged actual mode");
}
