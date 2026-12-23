#include "charge_config_internal.h"
#include "cmsis_os.h"
#include <string.h>

static osMutexId_t config_mutex;

bool charge_config_lock(void)
{
    return config_mutex != NULL && osMutexAcquire(config_mutex, osWaitForever) == osOK;
}

void charge_config_unlock(void)
{
    osMutexRelease(config_mutex);
}

bool charge_config_tables_init(void)
{
    if (config_mutex != NULL)
    {
        return true;
    }
    config_mutex = osMutexNew(NULL);
    if (config_mutex == NULL)
    {
        return false;
    }

    charge_config_system_init();
    charge_config_server_init();
    charge_config_network_init();
    charge_config_ocpp_init();
    charge_config_charging_init();
    charge_config_electrical_init();
    charge_config_billing_init();
    charge_config_hmi_init();
    return true;
}

bool config_table_copy(void *dest, const void *src, size_t size)
{
    if (dest == NULL || src == NULL || !charge_config_lock())
    {
        return false;
    }
    memcpy(dest, src, size);
    charge_config_unlock();
    return true;
}
