#include "main.h"
#include "app.h"
#include "app_freertos.h"
#include "cmsis_os.h"
#include "log.h"
#include "shell.h"
#include "charge_config_system.h"
#include "charge_config_server.h"
#include "conf_mb_server.h"
#include "modbus_server.h"
#include "storage_eeprom.h"
LOG_MODULE_REGISTER(app);

void AppMainTask(void *argument)
{
    (void)argument;
    log_init();
    shell_init();
    charge_config_system_init();
    charge_config_server_init();
    conf_mb_init();
    modbus_server_init();
    storage_eeprom_init();

    uint32_t previous_total = getRunTimeCounterValue();
    uint32_t previous_idle = ulTaskGetIdleRunTimeCounter();

    for (;;) {
        HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
        osDelay(1000);

        uint32_t total = getRunTimeCounterValue();
        uint32_t idle = ulTaskGetIdleRunTimeCounter();
        uint32_t total_delta = total - previous_total;
        uint32_t idle_delta = idle - previous_idle;

        /* FreeRTOS can miss one runtime interval when TIM5 wraps. */
        if (total > previous_total && idle_delta <= total_delta) {
            unsigned int usage = (unsigned int)(
                (uint64_t)(total_delta - idle_delta) * 100U / total_delta);
            LOG_I("CPU usage: %u%%", usage);
        }

        previous_total = total;
        previous_idle = idle;
    }
}
