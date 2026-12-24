#ifndef _DEV_CONF_PORT_H
#define _DEV_CONF_PORT_H

#include "stdbool.h"
#include "lwrb/lwrb.h"
#include "cmsis_os.h"

#define UART_RX_BUFFER_SIZE   (128)
#define RX_RB_SIZE (2*UART_RX_BUFFER_SIZE)
#define TX_RB_SIZE (4*UART_RX_BUFFER_SIZE)

bool dev_conf_port_init(lwrb_t* rx_rb, osSemaphoreId_t rx_notify_sem);
/* 仅由 RS485 任务调用。等待串口发送完成，超时为整帧传输时间加 20 ms。 */
bool modbus_port_transmit(const uint8_t *data, uint16_t len);

#endif /* _DEV_CONF_PORT_H */
