#include "main.h"
#include "usart.h"
#include "cmsis_os.h"
#include "stdbool.h"
#include "lwrb/lwrb.h"
#include "dev_conf_port.h"

static uint8_t uartRxBuffer[UART_RX_BUFFER_SIZE];
static __IO uint32_t uwNbReceivedChars;
static osSemaphoreId_t port_rx_sem = NULL;
static lwrb_t* port_rx_rb = NULL;

bool dev_conf_port_init(lwrb_t* rx_rb, osSemaphoreId_t rx_notify_sem)
{
    uwNbReceivedChars = 0;

    port_rx_sem = rx_notify_sem;
    port_rx_rb = rx_rb;

    if (HAL_UARTEx_ReceiveToIdle_DMA(&huart3, uartRxBuffer, UART_RX_BUFFER_SIZE) == HAL_OK)
    {
        return true;
    }

    port_rx_sem = NULL;
    port_rx_rb = NULL;
    return false;
}

static void USART3_RxEventCallback(uint16_t Size)
{
    static uint8_t old_pos = 0;

    if (port_rx_rb == NULL)
    {
        return;
    }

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

void USART3_IRQHandler(void)
{
    uint16_t Size;
    if (__HAL_UART_GET_FLAG(&huart3, UART_FLAG_IDLE))
    {
        __HAL_UART_CLEAR_IDLEFLAG(&huart3);

        Size = UART_RX_BUFFER_SIZE - __HAL_DMA_GET_COUNTER(huart3.hdmarx);
        USART3_RxEventCallback(Size);
    }
    else if (__HAL_UART_GET_FLAG(&huart3, UART_FLAG_RXNE))
    {
        __HAL_UART_CLEAR_FLAG(&huart3, UART_FLAG_RXNE);
    }
    else
    {
        __HAL_UART_CLEAR_PEFLAG(&huart3);
    }
}

void GPDMA1_Channel1_IRQHandler(void)
{
    if (__HAL_DMA_GET_FLAG(huart3.hdmarx, DMA_FLAG_HT))
    {
        __HAL_DMA_CLEAR_FLAG(huart3.hdmarx, DMA_FLAG_HT);
        USART3_RxEventCallback(UART_RX_BUFFER_SIZE / 2);
    }
    else if (__HAL_DMA_GET_FLAG(huart3.hdmarx, DMA_FLAG_TC))
    {
        __HAL_DMA_CLEAR_FLAG(huart3.hdmarx, DMA_FLAG_TC);
        USART3_RxEventCallback(UART_RX_BUFFER_SIZE);
    }
    else
    {
        ;
    }
}
