#ifndef _DEV_CONF_PORT_H
#define _DEV_CONF_PORT_H

#include "stdbool.h"
#include "lwrb/lwrb.h"
#include "cmsis_os.h"

#define UART_RX_BUFFER_SIZE   (128)
#define RX_RB_SIZE (2*UART_RX_BUFFER_SIZE)
#define TX_RB_SIZE (4*UART_RX_BUFFER_SIZE)

bool dev_conf_port_init(lwrb_t* rx_rb, osSemaphoreId_t rx_notify_sem);

#endif /* _DEV_CONF_PORT_H */