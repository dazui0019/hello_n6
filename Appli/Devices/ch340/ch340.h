#ifndef CH340_H
#define CH340_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    CH340_MODE_SHELL,
    CH340_MODE_MODBUS,
} ch340_mode_t;

/* 中断中调用，返回前应将数据复制到各自的接收队列。 */
typedef void (*ch340_receive_fn)(const uint8_t *data, uint16_t len);

/* USART1 初始化后由任务调用一次。默认 Shell，未提供 Modbus 回调时禁止切换。 */
bool ch340_init(ch340_receive_fn shell_receive, ch340_receive_fn modbus_receive);

/* 在协议帧之间切换。上层先停发并排空队列，设备层等待在途发送完成。
 * 尚未触发接收事件的 DMA 数据将交给切换后的接收方。 */
bool ch340_set_mode(ch340_mode_t mode);
ch340_mode_t ch340_get_mode(void);

/* 任务中同步等待 DMA 完成，调用方须标明发送来源。 */
bool ch340_transmit(ch340_mode_t source, const uint8_t *data, uint16_t len);

/* 由 hal_port.c 在中断中分发。
 * position 为 HAL 的 Size，同一路 UART 和 RX DMA 中断应使用相同抢占优先级。 */
void USART1_RxEventCallback(uint16_t position);
void USART1_TxCpltCallback(void);

#endif
