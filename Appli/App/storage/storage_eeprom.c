#include "storage_eeprom.h"
#include "ee24.h"
#include "i2c.h"
#include "log.h"
LOG_MODULE_REGISTER(eeprom);

ee24_t at24c02;

bool storage_eeprom_init()
{
    if(EE24_ERR_NONE != ee24_init(&at24c02, &hi2c4, EE24_ADDRESS_DEFAULT, 2, NULL, 0))
    {
        return false;
    }

    return true;
}

static bool storage_eeprom_write(uint32_t address, const uint8_t *data, size_t len)
{
    if(EE24_ERR_NONE != ee24_write(&at24c02, address, data, len))
    {
        return false;
    }

    return true;
}

static bool storage_eeprom_read(uint32_t address, uint8_t *data, size_t len)
{
    if(EE24_ERR_NONE != ee24_read(&at24c02, address, data, len))
    {
        return false;
    }

    return true;
}
