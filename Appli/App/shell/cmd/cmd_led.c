#include "main.h"
#include "shell/cmd/cmd_led.h"
#include "shell/port/shell_port.h"
#include "work_queue.h"
#include "shell.h"
#include <string.h>

typedef enum {
    LED_ACTION_TOGGLE,
    LED_ACTION_SET_LOW,
    LED_ACTION_SET_HIGH,
} LedAction;

static void led_work_handler(const void *data, size_t size)
{
    (void)size;
    LedAction action;
    memcpy(&action, data, sizeof(action));

    if (action == LED_ACTION_TOGGLE) {
        HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
    } else {
        GPIO_PinState state = action == LED_ACTION_SET_HIGH ? GPIO_PIN_SET : GPIO_PIN_RESET;
        HAL_GPIO_WritePin(LED0_GPIO_Port, LED0_Pin, state);
    }
}

int32_t cmd_led(int32_t argc, char **argv)
{
    LedAction action;
    if (argc == 1) {
        action = LED_ACTION_TOGGLE;
    } else if (argc == 2 && strcmp(argv[1], "0") == 0) {
        action = LED_ACTION_SET_LOW;
    } else if (argc == 2 && strcmp(argv[1], "1") == 0) {
        action = LED_ACTION_SET_HIGH;
    } else {
        return -1;
    }

    if (!work_queue_submit(led_work_handler, &action, sizeof(action))) {
        (void)shell_port_write_str("work queue busy or unavailable\r\n");
        return -1;
    }
    return 0;
}

SHELL_CMD_EXPORT(led, cmd_led, "led [0|1] - toggle LED or set pin level");
