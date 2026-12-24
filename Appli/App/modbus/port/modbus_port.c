#include "main.h"
#include "usart.h"
#include "cmsis_os.h"
#include "stdbool.h"
#include "lwrb/lwrb.h"
#include "modbus_port.h"

__NON_CACHEABLE static uint8_t uartRxBuffer[UART_RX_BUFFER_SIZE];
static uint16_t old_pos;
static __IO uint32_t uwNbReceivedChars;
static osSemaphoreId_t port_485_rx_sem = NULL;
static osSemaphoreId_t port_485_tx_sem = NULL;
static lwrb_t* port_485_rx_rb = NULL;

bool dev_conf_port_init(lwrb_t* rx_rb, osSemaphoreId_t rx_notify_sem)
{
    if (port_485_tx_sem != NULL || huart3.hdmatx == NULL)
    {
        return false;
    }
    port_485_tx_sem = osSemaphoreNew(1U, 0U, NULL);
    if (port_485_tx_sem == NULL)
    {
        return false;
    }

    old_pos = 0U;
    uwNbReceivedChars = 0;

    port_485_rx_sem = rx_notify_sem;
    port_485_rx_rb = rx_rb;

    if (HAL_UARTEx_ReceiveToIdle_DMA(&huart3, uartRxBuffer, UART_RX_BUFFER_SIZE) == HAL_OK)
    {
        return true;
    }

    port_485_rx_sem = NULL;
    port_485_rx_rb = NULL;
    (void)osSemaphoreDelete(port_485_tx_sem);
    port_485_tx_sem = NULL;
    return false;
}

void USART3_TxCpltCallback(void)
{
    if (port_485_tx_sem != NULL)
    {
        (void)osSemaphoreRelease(port_485_tx_sem);
    }
}

/* 只唤醒发送任务，由任务中止 TX，避免 HAL 默认 DMA 错误处理连带停止 RX。 */
static void uart3_tx_dma_error(DMA_HandleTypeDef *dma)
{
    (void)dma;
    USART3_TxCpltCallback();
}

bool modbus_port_transmit(const uint8_t *data, uint16_t len)
{
    const uint32_t baud = huart3.Init.BaudRate;
    if (port_485_tx_sem == NULL || data == NULL || len == 0U || baud == 0U)
    {
        return false;
    }

    if ((SCB->CCR & SCB_CCR_DC_Msk) != 0U)
    {
        SCB_CleanDCache_by_Addr((void *)data, len);
    }

    /* 清除上次超时边界可能留下的完成信号。 */
    (void)osSemaphoreAcquire(port_485_tx_sem, 0U);
    HAL_NVIC_DisableIRQ(GPDMA1_Channel3_IRQn);
    HAL_StatusTypeDef status = HAL_UART_Transmit_DMA(&huart3, data, len);
    if (status == HAL_OK)
    {
        huart3.hdmatx->XferErrorCallback = uart3_tx_dma_error;
    }
    HAL_NVIC_EnableIRQ(GPDMA1_Channel3_IRQn);
    if (status != HAL_OK)
    {
        return false;
    }

    /* USART3 使用 8N1，每字节 10 位，另留 20 ms 调度余量。 */
    const uint32_t hz = osKernelGetTickFreq();
    const uint32_t ticks = (uint32_t)(((uint64_t)len * 10U * hz + baud - 1U) / baud)
                           + (hz + 49U) / 50U;
    if (osSemaphoreAcquire(port_485_tx_sem, ticks) == osOK &&
        HAL_DMA_GetError(huart3.hdmatx) == HAL_DMA_ERROR_NONE)
    {
        return true;
    }

    HAL_NVIC_DisableIRQ(GPDMA1_Channel3_IRQn);
    (void)HAL_UART_AbortTransmit(&huart3);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel3_IRQn);
    return false;
}

void USART3_RxEventCallback(uint16_t Size)
{
    if (port_485_rx_rb == NULL)
    {
        return;
    }

    if (Size != old_pos)
    {
        if (Size > old_pos)
        {
            uwNbReceivedChars = Size - old_pos;

            lwrb_write(port_485_rx_rb, uartRxBuffer+old_pos, uwNbReceivedChars);
        }
        else
        {
            /* Size <= old_pos: DMA缓冲区被写满一轮, Size < old_pos 表示有一部分覆盖到DMA缓冲区开头 */
            uwNbReceivedChars = UART_RX_BUFFER_SIZE - old_pos;

            lwrb_write(port_485_rx_rb, uartRxBuffer+old_pos, uwNbReceivedChars);

            /* 处理溢出部分 */
            if (Size > 0)
            {
                lwrb_write(port_485_rx_rb, uartRxBuffer, Size);

                uwNbReceivedChars += Size;
            }
        }
        osSemaphoreRelease(port_485_rx_sem);
    }
    old_pos = Size;
}

static volatile uint32_t uart3_error_count;
static volatile uint32_t uart3_last_error;
static volatile bool uart3_rx_restart_failed;

void USART3_ErrorCallback(void)
{
    uart3_error_count++;
    uart3_last_error = huart3.ErrorCode;

    if (port_485_rx_rb != NULL && huart3.RxState == HAL_UART_STATE_READY)
    {
        old_pos = 0U;
        uart3_rx_restart_failed =
            HAL_UARTEx_ReceiveToIdle_DMA(&huart3, uartRxBuffer, sizeof(uartRxBuffer)) != HAL_OK;
    }
}
