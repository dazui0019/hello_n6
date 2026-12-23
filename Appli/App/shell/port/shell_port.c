#include "shell_port.h"
#include "ch340.h"
#include "modbus_server.h"
#include <string.h>

static osSemaphoreId_t port_rx_sem;
static lwrb_t *port_rx_rb;
static lwrb_t *port_tx_rb;
static osSemaphoreId_t port_tx_sem;

static void shell_receive(const uint8_t *data, uint16_t len)
{
    if (lwrb_write(port_rx_rb, data, len) != 0U)
    {
        (void)osSemaphoreRelease(port_rx_sem);
    }
}

bool shell_port_transmit(const uint8_t *data, uint16_t len)
{
    return ch340_transmit(CH340_MODE_SHELL, data, len);
}

/* 写入发送缓冲区 */
bool shell_port_write_bytes(const char *data, size_t len)
{
    if (ch340_get_mode() != CH340_MODE_SHELL) {
        return false;
    }
    if (len == 0U) {
        return true;
    }

    /* 如果rb剩余空间小于len, 则不会写入 */
    if (!lwrb_write_ex(port_tx_rb, data, len, NULL, LWRB_FLAG_WRITE_ALL)) {
        return false;
    }

    (void)osSemaphoreRelease(port_tx_sem);
    return true;
}

bool shell_port_write_str(const char *str)
{
    size_t len = strlen(str);
    if (len != 0U) {
        return shell_port_write_bytes((char *)str, len);
    }
    return true;
}

bool shell_port_init(lwrb_t* rx_rb, lwrb_t* tx_rb, osSemaphoreId_t rx_notify_sem, osSemaphoreId_t tx_notify_sem)
{
    port_rx_sem = rx_notify_sem;
    port_tx_sem = tx_notify_sem;
    port_rx_rb = rx_rb;
    port_tx_rb = tx_rb;
    return ch340_init(shell_receive, modbus_ch340_receive);
}
