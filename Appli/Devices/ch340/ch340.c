#include "ch340.h"
#include "main.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "cmsis_os.h"
#include <stdatomic.h>

#define CH340_RX_SIZE 10240U

__NON_CACHEABLE static uint8_t rx_buffer[CH340_RX_SIZE];
static uint16_t rx_pos;
static ch340_receive_fn receivers[2];
static atomic_uint active_mode = CH340_MODE_SHELL;
_Static_assert(ATOMIC_INT_LOCK_FREE == 2, "CH340 mode must be lock-free in ISR");

static StaticSemaphore_t tx_lock_storage;
static StaticSemaphore_t tx_done_storage;
static osMutexId_t tx_lock;
static osSemaphoreId_t tx_done;

bool ch340_init(ch340_receive_fn shell_receive, ch340_receive_fn modbus_receive)
{
    static const osMutexAttr_t lock_attr = {
        .cb_mem = &tx_lock_storage,
        .cb_size = sizeof(tx_lock_storage),
    };
    static const osSemaphoreAttr_t done_attr = {
        .cb_mem = &tx_done_storage,
        .cb_size = sizeof(tx_done_storage),
    };

    if (tx_lock != NULL || shell_receive == NULL || huart1.hdmarx == NULL ||
        huart1.hdmatx == NULL || huart1.Init.BaudRate == 0U ||
        huart1.RxState != HAL_UART_STATE_READY || huart1.gState != HAL_UART_STATE_READY)
    {
        return false;
    }

    tx_lock = osMutexNew(&lock_attr);
    if (tx_lock == NULL)
    {
        return false;
    }
    tx_done = osSemaphoreNew(1U, 0U, &done_attr);
    if (tx_done != NULL)
    {
        receivers[CH340_MODE_SHELL] = shell_receive;
        receivers[CH340_MODE_MODBUS] = modbus_receive;
        rx_pos = 0U;
        if (HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rx_buffer, sizeof(rx_buffer)) == HAL_OK)
        {
            return true;
        }
        (void)osSemaphoreDelete(tx_done);
        tx_done = NULL;
    }
    (void)osMutexDelete(tx_lock);
    tx_lock = NULL;
    return false;
}

ch340_mode_t ch340_get_mode(void)
{
    return (ch340_mode_t)atomic_load(&active_mode);
}

bool ch340_set_mode(ch340_mode_t mode)
{
    if (tx_lock == NULL || (mode != CH340_MODE_SHELL && mode != CH340_MODE_MODBUS) ||
        receivers[mode] == NULL || osMutexAcquire(tx_lock, osWaitForever) != osOK)
    {
        return false;
    }
    atomic_store(&active_mode, mode);
    (void)osMutexRelease(tx_lock);
    return true;
}

void USART1_RxEventCallback(uint16_t position)
{
    if (tx_lock == NULL || position == 0U || position > sizeof(rx_buffer) || position == rx_pos)
    {
        return;
    }

    /* 同一次 DMA 事件只选一次接收方，回绕的两段数据交给同一协议。 */
    ch340_receive_fn receive = receivers[ch340_get_mode()];
    if (position < rx_pos)
    {
        if (rx_pos < sizeof(rx_buffer))
        {
            receive(rx_buffer + rx_pos, sizeof(rx_buffer) - rx_pos);
        }
        rx_pos = 0U;
    }
    receive(rx_buffer + rx_pos, position - rx_pos);
    rx_pos = position;
}

void USART1_TxCpltCallback(void)
{
    if (tx_done != NULL)
    {
        (void)osSemaphoreRelease(tx_done);
    }
}

/* 只唤醒发送任务，由任务中止 TX，避免 HAL 默认 DMA 错误处理连带停止 RX。 */
static void ch340_tx_dma_error(DMA_HandleTypeDef *dma)
{
    (void)dma;
    USART1_TxCpltCallback();
}

static bool transmit_dma(const uint8_t *data, uint16_t len)
{
    if ((SCB->CCR & SCB_CCR_DC_Msk) != 0U)
    {
        SCB_CleanDCache_by_Addr((void *)data, len);
    }

    (void)osSemaphoreAcquire(tx_done, 0U);
    HAL_NVIC_DisableIRQ(GPDMA1_Channel2_IRQn);
    HAL_StatusTypeDef status = HAL_UART_Transmit_DMA(&huart1, data, len);
    if (status == HAL_OK)
    {
        huart1.hdmatx->XferErrorCallback = ch340_tx_dma_error;
    }
    HAL_NVIC_EnableIRQ(GPDMA1_Channel2_IRQn);
    if (status != HAL_OK)
    {
        return false;
    }

    /* USART1 使用 8N1，每字节 10 位，另留 20 ms 调度余量。 */
    const uint32_t baud = huart1.Init.BaudRate;
    const uint32_t hz = osKernelGetTickFreq();
    const uint32_t ticks = (uint32_t)(((uint64_t)len * 10U * hz + baud - 1U) / baud)
                           + (hz + 49U) / 50U;
    if (osSemaphoreAcquire(tx_done, ticks) == osOK &&
        HAL_DMA_GetError(huart1.hdmatx) == HAL_DMA_ERROR_NONE)
    {
        return true;
    }

    HAL_NVIC_DisableIRQ(GPDMA1_Channel2_IRQn);
    (void)HAL_UART_AbortTransmit(&huart1);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel2_IRQn);
    return false;
}

bool ch340_transmit(ch340_mode_t source, const uint8_t *data, uint16_t len)
{
    if (tx_lock == NULL || data == NULL || len == 0U ||
        osMutexAcquire(tx_lock, osWaitForever) != osOK)
    {
        return false;
    }
    const bool sent = source == ch340_get_mode() && transmit_dma(data, len);
    (void)osMutexRelease(tx_lock);
    return sent;
}

static volatile uint32_t uart_error_count;
static volatile uint32_t uart_last_error;
static volatile bool rx_restart_failed;

void USART1_ErrorCallback(void)
{
    uart_error_count++;
    uart_last_error = huart1.ErrorCode;

    if (huart1.RxState == HAL_UART_STATE_READY)
    {
        rx_pos = 0U;

        rx_restart_failed =
            HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rx_buffer, sizeof(rx_buffer)) != HAL_OK;
    }
}
