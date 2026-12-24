#include "device_control.h"
#include "shell.h"
#include "modbus_region.h"
#include <assert.h>
#include <stdio.h>

static ch340_mode_t actual_mode;
static bool fail_switch;
static bool requested;

struct modbus_server {
    modbus_post_action_t post_action;
};

bool modbus_server_set_post_action(modbus_server_t *server, modbus_post_action_t action)
{
    if (!server || !action || server->post_action)
        return false;
    server->post_action = action;
    return true;
}

bool shell_request_modbus(void)
{
    requested = !fail_switch;
    return requested;
}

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
    fail_switch = true;
    assert(region->write(NULL, 0, 1, &value) == 4 && !requested);
    fail_switch = false;
    assert(!region->write(NULL, 0, 1, &value) && requested);
    assert(!region->read(NULL, 0, 1, &value) && value == 0);
    /* 模拟 TX 任务排空后切换。 */
    assert(device_control_set_ch340_mode(CH340_MODE_MODBUS));
    assert(!region->read(NULL, 0, 1, &value) && value == 1);

    modbus_server_t server = {0};
    assert(region->write(NULL, 0, 1, (uint16_t[]){0}) == 4);
    assert(!region->write(&server, 0, 1, (uint16_t[]){0}));
    assert(server.post_action);
    assert(!region->read(NULL, 0, 1, &value) && value == 1);
    /* 模拟正常应答发送完成。 */
    server.post_action();
    assert(!region->read(NULL, 0, 1, &value) && value == 0);
    puts("PASS: CH340 switch request, actual mode readback and failure");
}
