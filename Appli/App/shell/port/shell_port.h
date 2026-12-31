#ifndef _SHELL_PORT_H
#define _SHELL_PORT_H

#include "stdbool.h"
#include "lwrb/lwrb.h"
#include "cmsis_os2.h"
#include <stdint.h>

bool shell_port_init(lwrb_t* rx_rb, lwrb_t* tx_rb, osSemaphoreId_t rx_notify_sem, osSemaphoreId_t tx_notify_sem);
/* Returns true when the UART has finished sending the block. */
bool shell_port_transmit(const uint8_t *data, uint16_t len);

/* shell 命令的即时反馈使用下面的接口(只能在ShellRcv任务的上下文中调用) */
bool shell_port_write_bytes(const char *data, size_t len);
bool shell_port_write_str(const char *str);

#define UART_RX_BUFFER_SIZE   (10240)
#define RX_RB_SIZE (2*UART_RX_BUFFER_SIZE)
#define TX_RB_SIZE (10240)

#endif /* _SHELL_PORT_H */
