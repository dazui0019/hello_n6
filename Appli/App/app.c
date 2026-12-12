#include "main.h"
#include "app.h"
#include "cmsis_os.h"
#include "log.h"
#include "shell.h"
#include "dev_conf_modbus.h"
LOG_MODULE_REGISTER(app);

void AppMainTask(void *argument)
{
    (void)argument;
    log_init();
    shell_init();
    dev_conf_modbus_init();
    for(;;){
        LOG_I("toggle led_1");
        HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
        osDelay(1000);
    }
}
