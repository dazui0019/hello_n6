#ifndef SHELL_WORK_H
#define SHELL_WORK_H

#include <stdbool.h>
#include <stddef.h>

#define SHELL_WORK_MAX_PAYLOAD 32U

/* The copied payload is valid only for the duration of the handler. */
typedef void (*shell_work_handler_t)(const void *data, size_t size);

/* Initialize once during startup, before commands can submit work. */
bool shell_work_init(void);

/* Copies size bytes into the queue. Returns false without waiting if full. */
bool shell_work_submit(shell_work_handler_t handler, const void *data, size_t size);

#endif /* SHELL_WORK_H */
