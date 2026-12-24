#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "FreeRTOS.h"
#include <string.h>
#include "charge_config_tables.h"
#include "charge_config_charging_mb.h"
#include "charge_config_electrical_mb.h"
#include "charge_config_pos_mb.h"
#include "modbus_entry.h"
#include "conf_mb_server.h"
#include "modbus_map.h"
#include "modbus_region.h"

static const modbus_region_t *current;
static unsigned checked;
extern int locked;
void check_device_control(void);
static bool fail_alloc;
static void *active;
static size_t allocated;

void *pvPortMalloc(size_t size)
{
    assert(locked && !active && size > 0);
    allocated = size;
    if (fail_alloc)
        return NULL;
    active = malloc(size);
    assert(active);
    return active;
}

void vPortFree(void *ptr)
{
    assert(locked && ptr && ptr == active);
    for (size_t i = 0; i < allocated; ++i)
        assert(((uint8_t *)ptr)[i] == 0);
    free(ptr);
    active = NULL;
}

static void region(unsigned base, unsigned count)
{
    current = modbus_region_find(base);
    assert(current && current->start == base && current->count == count);
}

static void read_range(unsigned addr, unsigned count)
{
    uint16_t out[125];
    assert(count <= 125 && !current->read(NULL, addr - current->start, count, out));
}

static void check(unsigned addr, unsigned count, const uint16_t *initial,
                  const uint16_t *sample, int secret)
{
    uint16_t out[130];
    unsigned offset = addr - current->start;
    assert(count <= 130);
    memset(out, 0xFF, sizeof(out));
    assert(!current->read(NULL, offset, count, out));
    for (unsigned i = 0; i < count; ++i)
        assert(out[i] == (secret ? 0 : initial[i]));
    ++checked;
    if (!sample)
    {
        if (current->write)
            assert(current->write(NULL, offset, count, initial) == 2);
        return;
    }
    assert(count <= 123 && current->write);
    if (count > 1)
        assert(current->write(NULL, offset + 1, count - 1, sample) == 3);
    assert(!current->write(NULL, offset, count, sample));
    memset(out, 0xFF, sizeof(out));
    assert(!current->read(NULL, offset, count, out));
    for (unsigned i = 0; i < count; ++i)
        assert(out[i] == (secret ? 0 : sample[i]));
}

static void check_binary_writes(void)
{
    struct sample {
        int64_t values[2];
        uint8_t bytes[5];
        uint8_t guard;
    } cfg = {.guard = 0x55};
    modbus_entry_t map[] = {
        {0, 8, offsetof(struct sample, values), MODBUS_TYPE_I64, MODBUS_REG_RW, true, NULL, sizeof(cfg.values)},
        {8, 3, offsetof(struct sample, bytes), MODBUS_TYPE_BYTES, MODBUS_REG_RW, true, NULL, sizeof(cfg.bytes)},
    };
    const uint16_t input[] = {0x8000,0,0,0, 0x7FFF,0xFFFF,0xFFFF,0xFFFF, 0xFF00,0x0180,0xABCD};
    uint16_t out[11];
    assert(!modbus_entry_write(map, 2, 0, 11, input, &cfg));
    assert(cfg.values[0] == INT64_MIN && cfg.values[1] == INT64_MAX);
    assert(!memcmp(cfg.bytes, (uint8_t[]){0xFF,0,1,0x80,0xAB}, 5) && cfg.guard == 0x55);
    assert(!modbus_entry_read(map, 2, 0, 11, out, &cfg));
    assert(!memcmp(input, out, 10 * sizeof(*out)) && out[10] == 0xAB00);

    assert(modbus_entry_write(map, 2, 3, 2, input, &cfg) == 3);
    assert(modbus_entry_write(map, 2, 9, 1, input, &cfg) == 3);
    map[0].full_write = map[1].full_write = false;
    assert(!modbus_entry_write(map, 2, 3, 2, (uint16_t[]){1,0xFFFF}, &cfg));
    assert(cfg.values[0] == INT64_MIN + 1 && cfg.values[1] == -1);
    assert(!modbus_entry_write(map, 2, 9, 1, input, &cfg));
    assert(!memcmp(cfg.bytes, (uint8_t[]){0xFF,0,0x80,0,0xAB}, 5));
    map[0].access = MODBUS_REG_RO;
    map[1].access = MODBUS_REG_WO;
    assert(modbus_entry_write(map, 2, 0, 1, input, &cfg) == 2);
    assert(!modbus_entry_write(map, 2, 8, 1, input, &cfg) && cfg.bytes[0] == 0x80);
    assert(!modbus_entry_read(map, 2, 8, 1, out, &cfg) && out[0] == 0);
    map[1].field_size = 4;
    assert(modbus_entry_write(map, 2, 10, 1, input, &cfg) == 2);
    puts("PASS: I64 and BYTES writes, partial updates, padding and permissions");
}

int main(void)
{
    check_binary_writes();
    uint16_t out[125];
    assert(charge_config_charging_mb_read(NULL, 0, 1, out) == 4);
    assert(!modbus_region_find(0x3000));
    modbus_map_init();
    check_device_control();
    region(0x3000, 0x0400);
    read_range(0x3000, 1);
    fail_alloc = true;
    assert(charge_config_charging_mb_write(NULL, 6, 1, (uint16_t[]){80}) == 4);
    assert(!locked && !active && allocated == sizeof(CONFIG_CHARGING_T));
    assert(!charge_config_charging_mb_read(NULL, 6, 1, out) && out[0] == 100);
    fail_alloc = false;
#include "cases.inc"

    /* 重新绑定不能清空之前通过映射表写入的配置。 */
    conf_mb_init();
    CONFIG_CHARGING_T charging;
    assert(charge_config_charging_get(&charging));
    assert(strlen(charging.offline.card[49]) == 16 && strlen(charging.offline.vin[49]) == 17);
    uint16_t card[9] = { 0x4100 };
    assert(!charge_config_charging_mb_write(NULL, 0x10, 9, card));
    assert(charge_config_charging_get(&charging));
    assert(strlen(charging.offline.card[1]) == 16);
    memset(card, 'X', sizeof(card));
    assert(charge_config_charging_mb_write(NULL, 0x10, 9, card) == 3);
    assert(charge_config_charging_mb_write(NULL, 5, 2, (uint16_t[]){0,101}) == 3);
    assert(!locked && !active);
    assert(charge_config_charging_get(&charging));
    assert(!strcmp(charging.offline.card[0],"A") && charging.boost_mode_enabled == 1);
    assert(charge_config_electrical_mb_write(NULL, 26, 1, (uint16_t[]){4}) == 3);

    CONFIG_POS_ORDER_T pos = {0};
    pos.amount[1] = -2;
    memcpy(pos.account[1],"test",5);
    assert(charge_config_pos_publish(&pos));
    assert(!charge_config_pos_mb_read(NULL, 0x105, 4, out));
    assert(out[0] == 0xffff && out[3] == 0xfffe);
    assert(!charge_config_pos_mb_read(NULL, 0x1af, 10, out) && !out[0] && !out[1]);
    const modbus_region_t *boot = modbus_region_find(0x8000);
    assert(boot && !boot->write && boot == modbus_region_find(0x8FFF));
    assert(!modbus_region_find(0x9000));
    BOOT_PKG_INFO_T info = { .valid = 1 };
    assert(charge_config_boot_publish(&info));
    boot_fw_record_t record = {0};
    record.header[0] = 0x11;
    record.signature[0] = 0x22;
    record.certificate[0] = 0x33;
    record.certificate[4095] = 0x55;
    assert(charge_config_record_publish(&record));
    assert(!boot->read(NULL, 0, 1, out) && out[0] == 1);
    info.valid = 0;
    assert(charge_config_boot_publish(&info));
    assert(boot->read(NULL, 0x063, 1, out) == 2);
    assert(!boot->read(NULL, 0x100, 1, out) && out[0] == 0x1100);
    assert(!boot->read(NULL, 0x300, 1, out) && out[0] == 0x2200);
    assert(!boot->read(NULL, 0x500, 1, out) && out[0] == 0x3300);
    assert(!boot->read(NULL, 0xCFF, 1, out) && out[0] == 0x55);
    assert(boot->read(NULL, 0xD00, 1, out) == 2);
    assert(!locked && !active);
    printf("PASS: %u fields, page reads, permissions, allocation failure, cleanup, rollback, snapshots\n", checked);
    return 0;
}
