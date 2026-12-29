#include "main.h"
#include "app.h"
#include "app_freertos.h"
#include "cmsis_os.h"
#include "log.h"
#include "work_queue.h"
#include "shell.h"
#include "modbus_server.h"
#include "storage_eeprom.h"
LOG_MODULE_REGISTER(app);

void AppMainTask(void *argument)
{
    (void)argument;
    log_init();
    if (!work_queue_init())
    {
        LOG_E("Work queue initialization failed");
    }
    cpu_usage_init();
    shell_init();
    modbus_server_init();
    storage_eeprom_init();

    for (;;) {
        HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
        osDelay(1000);
    }
}
