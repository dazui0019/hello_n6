#include "main.h"
#include "lwrb/lwrb.h"
#include "cmsis_os2.h"
#include "shell_port.h"
#include "usart.h"
#include "stdbool.h"
#include <string.h>

static uint8_t uartRxBuffer[UART_RX_BUFFER_SIZE];
static __IO uint32_t uwNbReceivedChars;

/* 接收任务使用 */
static osSemaphoreId_t port_rx_sem = NULL;
static lwrb_t* port_rx_rb = NULL;

/* 发送任务使用 */
static lwrb_t* port_tx_rb = NULL;
static osSemaphoreId_t port_tx_sem = NULL;

void shell_port_transmit(const uint8_t *data, uint16_t len)
{
    (void)HAL_UART_Transmit(&huart1, data, len, 100U);
}

/* 写入发送缓冲区 */
bool shell_port_write_bytes(const char *data, size_t len)
{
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
    uwNbReceivedChars = 0;

    port_rx_sem = rx_notify_sem;
    port_tx_sem = tx_notify_sem;
    port_rx_rb = rx_rb;
    port_tx_rb = tx_rb;
    HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uartRxBuffer, UART_RX_BUFFER_SIZE);

    return true;
}

static void USART1_RxEventCallback(uint16_t Size)
{
    static uint8_t old_pos = 0;

    if (Size != old_pos)
    {
        if (Size > old_pos)
        {
            uwNbReceivedChars = Size - old_pos;

            lwrb_write(port_rx_rb, uartRxBuffer+old_pos, uwNbReceivedChars);
        }
        else
        {
            /* Size <= old_pos: DMA缓冲区被写满一轮, Size < old_pos 表示有一部分覆盖到DMA缓冲区开头 */
            uwNbReceivedChars = UART_RX_BUFFER_SIZE - old_pos;

            lwrb_write(port_rx_rb, uartRxBuffer+old_pos, uwNbReceivedChars);

            /* 处理溢出部分 */
            if (Size > 0)
            {
                lwrb_write(port_rx_rb, uartRxBuffer, Size);

                uwNbReceivedChars += Size;
            }
        }
        osSemaphoreRelease(port_rx_sem);
    }
    old_pos = Size;
}

void USART1_IRQHandler(void)
{
    uint16_t Size;
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE))
    {
        __HAL_UART_CLEAR_IDLEFLAG(&huart1);

        Size = UART_RX_BUFFER_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);
        USART1_RxEventCallback(Size);
    }
    else if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE))
    {
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_RXNE);
    }
    else
    {
        __HAL_UART_CLEAR_PEFLAG(&huart1);
    }
}

void GPDMA1_Channel0_IRQHandler(void)
{
    if (__HAL_DMA_GET_FLAG(huart1.hdmarx, DMA_FLAG_HT))
    {
        __HAL_DMA_CLEAR_FLAG(huart1.hdmarx, DMA_FLAG_HT);
        USART1_RxEventCallback(UART_RX_BUFFER_SIZE / 2);
    }
    else if (__HAL_DMA_GET_FLAG(huart1.hdmarx, DMA_FLAG_TC))
    {
        __HAL_DMA_CLEAR_FLAG(huart1.hdmarx, DMA_FLAG_TC);
        USART1_RxEventCallback(UART_RX_BUFFER_SIZE);
    }
    else
    {
        ;
    }
}
