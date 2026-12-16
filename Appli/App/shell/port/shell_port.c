#include "main.h"
#include "lwrb/lwrb.h"
#include "cmsis_os2.h"
#include "shell_port.h"
#include "usart.h"
#include "stdbool.h"
#include <string.h>

#define SHELL_TX_TIMEOUT_TICKS 100U /* DMA发送超时时间, 数据量大时需要根据波特率来调整 */

__NON_CACHEABLE static uint8_t uartRxBuffer[UART_RX_BUFFER_SIZE];
static __IO uint32_t uwNbReceivedChars;

/* 接收任务使用 */
static osSemaphoreId_t port_rx_sem = NULL;
static lwrb_t* port_rx_rb = NULL;

/* 发送任务使用 */
static lwrb_t* port_tx_rb = NULL;
static osSemaphoreId_t port_tx_sem = NULL;
static osSemaphoreId_t dma_tx_sem;

static void shell_tx_dma_error(DMA_HandleTypeDef *dma)
{
    UNUSED(dma);
    (void)osSemaphoreRelease(dma_tx_sem);
}

bool shell_port_transmit(const uint8_t *data, uint16_t len)
{
    if (data == NULL || len == 0U)
    {
        return false;
    }

    if ((SCB->CCR & SCB_CCR_DC_Msk) != 0U)
    {
        SCB_CleanDCache_by_Addr((void *)data, len);
    }

    /* HAL 默认的 DMA 错误回调会同时停止接收。 */
    HAL_NVIC_DisableIRQ(GPDMA1_Channel2_IRQn);
    HAL_StatusTypeDef status = HAL_UART_Transmit_DMA(&huart1, data, len);
    if (status == HAL_OK)
    {
        huart1.hdmatx->XferErrorCallback = shell_tx_dma_error;
    }
    HAL_NVIC_EnableIRQ(GPDMA1_Channel2_IRQn);
    if (status != HAL_OK)
    {
        return false;
    }

    osStatus_t done = osSemaphoreAcquire(dma_tx_sem, SHELL_TX_TIMEOUT_TICKS);
    /* 故障处理 */
    if (done != osOK || HAL_DMA_GetError(huart1.hdmatx) != HAL_DMA_ERROR_NONE)
    {
        HAL_NVIC_DisableIRQ(GPDMA1_Channel2_IRQn);
        (void)HAL_UART_AbortTransmit(&huart1);
        HAL_NVIC_EnableIRQ(GPDMA1_Channel2_IRQn);

        /* 超时和发送完成可能同时发生，检查本次传输的最后一次通知。 */
        done = osSemaphoreAcquire(dma_tx_sem, 0U);
    }
    return done == osOK && HAL_DMA_GetError(huart1.hdmatx) == HAL_DMA_ERROR_NONE;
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
    dma_tx_sem = osSemaphoreNew(1U, 0U, NULL);
    if (dma_tx_sem == NULL)
    {
        return false;
    }

    uwNbReceivedChars = 0;

    port_rx_sem = rx_notify_sem;
    port_tx_sem = tx_notify_sem;
    port_rx_rb = rx_rb;
    port_tx_rb = tx_rb;
    HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uartRxBuffer, UART_RX_BUFFER_SIZE);

    return true;
}

void USART1_RxEventCallback(uint16_t Size)
{
    static uint16_t old_pos = 0;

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

void USART1_TxCpltCallback(void)
{
    (void)osSemaphoreRelease(dma_tx_sem);
}
