#ifndef _SHELL_H
#define _SHELL_H

#include <stdbool.h>
#include <stddef.h>

void shell_init();
bool shell_log_submit(const void *log, size_t size);

#endif /* _SHELL_H */