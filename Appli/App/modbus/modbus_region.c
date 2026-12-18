#include "modbus_region.h"

static const modbus_region_t *region_table;
static size_t region_count;

void modbus_region_init(const modbus_region_t *regions, size_t count)
{
    region_table = regions;
    region_count = regions != NULL ? count : 0;
}

const modbus_region_t *modbus_region_find(uint16_t address)
{
    size_t low = 0;
    size_t high = region_count;

    while (low < high)
    {
        const size_t mid = low + (high - low) / 2;
        const modbus_region_t *region = &region_table[mid];

        if (address < region->start)
        {
            high = mid;
        }
        else if (address - region->start >= region->count)
        {
            low = mid + 1;
        }
        else
        {
            return region;
        }
    }
    return NULL;
}
