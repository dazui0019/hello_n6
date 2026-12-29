#include "main.h"
#include "app.h"
#include "app_freertos.h"
#include "app_filex.h"
#include "cmsis_os.h"
#include "log.h"
#include "work_queue.h"
#include "shell.h"
#include "modbus_server.h"
#include "storage_eeprom.h"
LOG_MODULE_REGISTER(app);

static void mount_sd_on_startup(const void *data, size_t size)
{
    (void)data;
    (void)size;
    UINT status = fs_mount();
    if (status != FX_SUCCESS)
    {
        LOG_E("FileX mount failed: 0x%02X", status);
    }
}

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
    if (!work_queue_submit(mount_sd_on_startup, NULL, 0))
    {
        LOG_E("Failed to queue SD mount");
    }
    modbus_server_init();
    storage_eeprom_init();

    for (;;) {
        HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
        osDelay(1000);
    }
}
