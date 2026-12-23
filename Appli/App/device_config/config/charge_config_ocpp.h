/* CCU ocpp 数据结构。当前工程只接入 RAM，不负责 EEPROM 读写。 */
#ifndef CHARGE_CONFIG_OCPP_H
#define CHARGE_CONFIG_OCPP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief OCPP 配置
 *
 */
typedef struct
{
    uint8_t  always_boot_notification;      /**< 每次离线后重新上线，是否始终发送 BootNotification */
    uint8_t  always_heartbeat;              /**< 是否始终定时发送心跳（Heartbeat） */
    uint16_t connect_delay_s;               /**< 服务器延迟连接秒数：复位或上电后延迟该时长再连接 */
    uint8_t  pos_transaction_report;        /**< POS 交易是否上报 OCPP */
    uint8_t  status_notify_recon_send_only_change; /**< 离线重连后是否只补发发生变化的状态：1 只补发变化，0 全部补发 */
    uint8_t  oca_certification_mode;        /**< 是否进入 OCA 认证模式 */
    uint8_t  forbid_remote_auth_after_unplug; /**< 是否禁止拔枪后远程鉴权 */
    uint8_t  offline_metervalue_enabled;    /**< 离线 MeterValue 使能：离线期间是否本地缓存电表采样数据 */
} CONFIG_OCPP_T;

/**
 * @brief OCPP 配置在 EEPROM 中独占的固定存储块大小，字节
 *
 */
#define CHARGE_CONFIG_OCPP_BLOCK_SIZE 2048U

typedef struct
{
    CONFIG_OCPP_T ocpp;
    char reserved[CHARGE_CONFIG_OCPP_BLOCK_SIZE - sizeof(CONFIG_OCPP_T)];
} CHARGE_CONFIG_OCPP_T;

void charge_config_ocpp_init(void);
bool charge_config_ocpp_get(CONFIG_OCPP_T *out);

#ifdef __cplusplus
}
#endif
#endif
