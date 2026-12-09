#ifndef SHELL_LOG_BUFFER_H
#define SHELL_LOG_BUFFER_H

#include <stdbool.h>
#include <stddef.h>

/* Initialize before use. */
bool shell_log_buffer_init(void);

/* One writer at a time. Returns false if the record cannot fit. */
bool shell_log_buffer_write(const void *data, size_t length);

/*
 * One reader at a time. Reads one complete record without appending a NUL.
 * On failure, *length is zero if no complete record is ready, or the required
 * capacity if the destination is too small or NULL. The record stays queued.
 */
bool shell_log_buffer_read(void *data, size_t capacity, size_t *length);

#endif /* SHELL_LOG_BUFFER_H */
