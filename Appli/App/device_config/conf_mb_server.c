#include "conf_mb_server.h"
#include "charge_config_system_mb.h"
#include "charge_config_server_mb.h"
#include "modbus_region.h"
#include "cmsis_os.h"
#include "main.h"

static osMutexId_t config_mutex;

bool charge_config_lock(void)
{
    return config_mutex != NULL && osMutexAcquire(config_mutex, osWaitForever) == osOK;
}

void charge_config_unlock(void)
{
    osMutexRelease(config_mutex);
}

static const modbus_region_t regions[] = {
    {0x0000, 0x0100, charge_config_system_mb_read, charge_config_system_mb_write},
    {0x0100, 0x0100, charge_config_server_mb_read, charge_config_server_mb_write},
};

void conf_mb_init(void)
{
    config_mutex = osMutexNew(NULL);
    if (config_mutex == NULL)
    {
        Error_Handler();
        return;
    }

    modbus_region_init(regions, sizeof(regions) / sizeof(regions[0]));
}
