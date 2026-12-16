#include "usart.h"

/* 各串口可用同名的非 static 函数覆盖默认回调，回调在中断上下文执行。 */
__weak void USART1_RxEventCallback(uint16_t Size)
{
    UNUSED(Size);
}

__weak void USART1_ErrorCallback(void)
{
}

__weak void USART1_TxCpltCallback(void)
{
}

__weak void USART3_RxEventCallback(uint16_t Size)
{
    UNUSED(Size);
}

__weak void USART3_TxCpltCallback(void)
{
}

__weak void USART3_ErrorCallback(void)
{
}

/* ReceiveToIdle 的 Size 表示接收缓冲区中的写入位置。 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart == &huart1)
    {
        USART1_RxEventCallback(Size);
    }
    else if (huart == &huart3)
    {
        USART3_RxEventCallback(Size);
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart1)
    {
        USART1_TxCpltCallback();
    }
    else if (huart == &huart3)
    {
        USART3_TxCpltCallback();
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart1)
    {
        USART1_ErrorCallback();
    }
    else if (huart == &huart3)
    {
        USART3_ErrorCallback();
    }
}
