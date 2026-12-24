#include "modbus_entry.h"
#include "nanomodbus.h"

#include <string.h>

static bool valid_i64_layout(const modbus_entry_t *entry)
{
    return entry->count % 4 == 0 &&
           (entry->field_size == 0 || entry->field_size == 2U * entry->count);
}

const modbus_entry_t *modbus_entry_find(const modbus_entry_t *entries, size_t entry_count,
                                        uint16_t offset)
{
    if (entries == NULL)
    {
        return NULL;
    }

    size_t low = 0;
    size_t high = entry_count;

    while (low < high)
    {
        const size_t mid = low + (high - low) / 2;
        const modbus_entry_t *entry = &entries[mid];

        if (offset < entry->offset)
        {
            high = mid;
        }
        else if (offset - entry->offset >= entry->count)
        {
            low = mid + 1;
        }
        else
        {
            return entry;
        }
    }
    return NULL;
}

int modbus_entry_read(const modbus_entry_t *entries, size_t entry_count,
                      uint16_t offset, uint16_t count, uint16_t *data, const void *ctx)
{
    if (data == NULL || ctx == NULL || count == 0)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }
    if ((uint32_t)offset + count > UINT16_MAX + 1U)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }

    for (size_t done = 0; done < count; )
    {
        const uint16_t current = offset + done;
        const modbus_entry_t *entry = modbus_entry_find(entries, entry_count, current);
        if (entry == NULL)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }

        const size_t pos = current - entry->offset;
        size_t words = entry->count - pos;
        if (words > count - done)
        {
            words = count - done;
        }

        /* 只写字段按请求范围填零，不访问实际数据。 */
        if (entry->access == MODBUS_REG_WO || entry->access == MODBUS_REG_MASKED)
        {
            memset(data + done, 0, words * sizeof(*data));
            done += words;
            continue;
        }
        if (!(entry->access & MODBUS_REG_RO))
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }

        const uint8_t *field = (const uint8_t *)ctx + entry->data_offset;
        switch (entry->type)
        {
        case MODBUS_TYPE_U8:
            for (size_t i = 0; i < words; ++i)
            {
                data[done + i] = field[pos + i];
            }
            break;
        case MODBUS_TYPE_ENUM:
            if (entry->count != 1 || (entry->field_size != 1 && entry->field_size != 2 && entry->field_size != 4))
            {
                return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
            }
            if (entry->field_size == 4)
            {
                uint32_t value;
                memcpy(&value, field, sizeof(value));
                data[done] = (uint16_t)value;
            }
            else if (entry->field_size == 2)
            {
                memcpy(data + done, field, sizeof(*data));
            }
            else
            {
                data[done] = field[0];
            }
            break;
        case MODBUS_TYPE_I16:
        case MODBUS_TYPE_U16:
            memcpy(data + done, field + pos * sizeof(*data), words * sizeof(*data));
            break;
        case MODBUS_TYPE_U32:
            if (entry->count % 2 != 0)
            {
                return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
            }
            for (size_t i = 0; i < words; )
            {
                const size_t index = pos + i;
                uint32_t value;
                memcpy(&value, field + (index / 2) * sizeof(value), sizeof(value));
                if (index % 2 == 0)
                {
                    data[done + i++] = (uint16_t)(value >> 16);
                }
                if (i < words)
                {
                    data[done + i++] = (uint16_t)value;
                }
            }
            break;
        case MODBUS_TYPE_I64:
            if (!valid_i64_layout(entry))
            {
                return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
            }
            for (size_t i = 0; i < words; ++i)
            {
                const size_t index = pos + i;
                uint64_t value;
                memcpy(&value, field + (index / 4) * sizeof(value), sizeof(value));
                data[done + i] = (uint16_t)(value >> (16 * (3 - index % 4)));
            }
            break;
        case MODBUS_TYPE_BYTES:
        case MODBUS_TYPE_STRING:
        {
            const unsigned char *str = field;
            const size_t capacity = entry->field_size ? entry->field_size : 2U * entry->count;
            if ((capacity + 1) / 2 != entry->count)
            {
                return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
            }
            size_t len = capacity;
            if (entry->type == MODBUS_TYPE_STRING)
            {
                const unsigned char *end = memchr(str, 0, capacity);
                if (end != NULL)
                {
                    len = (size_t)(end - str);
                }
            }
            for (size_t i = 0; i < words; ++i)
            {
                const size_t index = 2U * (pos + i);
                const uint16_t high = index < len ? str[index] : 0;
                const uint16_t low = index + 1 < len ? str[index + 1] : 0;
                data[done + i] = (uint16_t)((high << 8) | low);
            }
            break;
        }
        default:
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }
        done += words;
    }
    return NMBS_ERROR_NONE;
}

static int write_field(const modbus_entry_t *entry, uint8_t *field, size_t pos,
                       size_t words, const uint16_t *data)
{
    switch (entry->type)
    {
    case MODBUS_TYPE_U8:
        for (size_t i = 0; i < words; ++i)
        {
            if (data[i] > UINT8_MAX)
            {
                return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
            }
            field[pos + i] = (uint8_t)data[i];
        }
        break;
    case MODBUS_TYPE_ENUM:
        if (entry->count != 1 || (entry->field_size != 1 && entry->field_size != 2 && entry->field_size != 4))
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }
        if (data[0] > UINT8_MAX)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }
        if (entry->field_size == 4)
        {
            const uint32_t value = data[0];
            memcpy(field, &value, sizeof(value));
        }
        else if (entry->field_size == 2)
        {
            memcpy(field, data, sizeof(*data));
        }
        else
        {
            field[0] = (uint8_t)data[0];
        }
        break;
    case MODBUS_TYPE_I16:
    case MODBUS_TYPE_U16:
        memcpy(field + pos * sizeof(*data), data, words * sizeof(*data));
        break;
    case MODBUS_TYPE_U32:
        if (entry->count % 2 != 0)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }
        for (size_t i = 0; i < words; ++i)
        {
            const size_t index = pos + i;
            uint8_t *dest = field + (index / 2) * sizeof(uint32_t);
            /* 高字在前。允许部分写入时，保留未覆盖的半字。 */
            uint32_t value;
            memcpy(&value, dest, sizeof(value));
            value = index % 2 == 0 ? ((uint32_t)data[i] << 16) | (value & 0xFFFFU)
                                   : (value & 0xFFFF0000U) | data[i];
            memcpy(dest, &value, sizeof(value));
        }
        break;
    case MODBUS_TYPE_I64:
        if (!valid_i64_layout(entry))
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }
        for (size_t i = 0; i < words; ++i)
        {
            const size_t index = pos + i;
            uint8_t *dest = field + (index / 4) * sizeof(uint64_t);
            const unsigned shift = 16 * (3 - index % 4);
            /* 按补码位模式替换当前寄存器，保留其余三个字。 */
            uint64_t value;
            memcpy(&value, dest, sizeof(value));
            value = (value & ~((uint64_t)UINT16_MAX << shift)) | ((uint64_t)data[i] << shift);
            memcpy(dest, &value, sizeof(value));
        }
        break;
    case MODBUS_TYPE_BYTES:
    case MODBUS_TYPE_STRING:
    {
        const size_t capacity = entry->field_size ? entry->field_size : 2U * entry->count;
        if ((capacity + 1) / 2 != entry->count)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }
        for (size_t i = 0; i < words; ++i)
        {
            const size_t index = 2 * (pos + i);
            field[index] = (uint8_t)(data[i] >> 8);
            if (index + 1 < capacity)
            {
                field[index + 1] = (uint8_t)data[i];
            }
        }
        if (entry->type == MODBUS_TYPE_BYTES)
        {
            return NMBS_ERROR_NONE;
        }
        /* 校验整个字段，首个 NUL 之后统一补零。 */
        for (size_t i = 0; i < capacity; ++i)
        {
            if (field[i] == 0)
            {
                memset(field + i, 0, capacity - i);
                return NMBS_ERROR_NONE;
            }
            if (field[i] > 0x7F)
            {
                return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
            }
        }
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }
    default:
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    return NMBS_ERROR_NONE;
}

int modbus_entry_write(const modbus_entry_t *entries, size_t entry_count,
                       uint16_t offset, uint16_t count, const uint16_t *data, void *ctx)
{
    if (data == NULL || ctx == NULL || count == 0)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
    }
    if ((uint32_t)offset + count > UINT16_MAX + 1U)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }

    for (uint16_t done = 0; done < count; )
    {
        const uint16_t current = offset + done; /* 当前处理的寄存器起始地址 */
        const modbus_entry_t *entry = modbus_entry_find(entries, entry_count, current);
        if (entry == NULL || !(entry->access & MODBUS_REG_WO))
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
        }

        /* 起始寄存器地址在参数里面的偏移量, pos = 0, 说明本次是从头开始写入 */
        const uint16_t pos = current - entry->offset;
        /* 计算本次写入的寄存器数量 */
        uint16_t words = entry->count - pos;
        /* count - done: 请求报文中剩余可用寄存器数量 */
        if (words > count - done)
        {
            /* 剩余寄存器数量不足写满参数时, 按剩余可用数量来执行写入 */
            words = count - done;
        }
        /* 检查本次写入操作是否完整 */
        if (entry->full_write && words != entry->count)
        {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }

        uint8_t *field = (uint8_t *)ctx + entry->data_offset;
        int result = write_field(entry, field, pos, words, data + done);
        if (result == NMBS_ERROR_NONE && entry->on_write != NULL)
        {
            result = entry->on_write(ctx, field);
        }
        if (result != NMBS_ERROR_NONE)
        {
            return result;
        }
        done += words;  /* 更新已写入寄存器数量 */
    }
    return NMBS_ERROR_NONE;
}
