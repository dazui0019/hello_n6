#include "shell_log_buffer.h"
#include "lwrb/lwrb.h"
#include <stdint.h>

#define SHELL_LOG_HEADER_SIZE 2U

static lwrb_t log_rb;
static uint8_t shell_log_storage[10240];

bool shell_log_buffer_init(void)
{
    return lwrb_init(&log_rb, shell_log_storage, sizeof(shell_log_storage)) != 0U;
}

bool shell_log_buffer_write(const void *data, size_t length)
{
    if (data == NULL || length == 0U || length > UINT16_MAX ||
        lwrb_get_free(&log_rb) < SHELL_LOG_HEADER_SIZE + length) {
        return false;
    }

    const uint8_t header[SHELL_LOG_HEADER_SIZE] = {
        (uint8_t)length,
        (uint8_t)(length >> 8)
    };

    /* Only the reader can change available space between these two writes. */
    (void)lwrb_write(&log_rb, header, sizeof(header));
    (void)lwrb_write(&log_rb, data, (lwrb_sz_t)length);
    return true;
}

bool shell_log_buffer_read(void *data, size_t capacity, size_t *length)
{
    if (length == NULL) {
        return false;
    }
    *length = 0U;

    uint8_t header[SHELL_LOG_HEADER_SIZE];
    if (lwrb_peek(&log_rb, 0U, header, sizeof(header)) != sizeof(header)) {
        return false;
    }

    const size_t payload_length = (size_t)header[0] | ((size_t)header[1] << 8);
    const size_t record_length = sizeof(header) + payload_length;
    if (lwrb_get_full(&log_rb) < record_length) {
        return false;
    }

    *length = payload_length;
    if (data == NULL || capacity < payload_length) {
        return false;
    }

    (void)lwrb_peek(&log_rb, sizeof(header), data, (lwrb_sz_t)payload_length);
    (void)lwrb_skip(&log_rb, (lwrb_sz_t)record_length);
    return true;
}
