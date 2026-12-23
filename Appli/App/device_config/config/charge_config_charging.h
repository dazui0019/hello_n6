/* CCU charging 数据结构。当前工程只接入 RAM，不负责 EEPROM 读写。 */
#ifndef CHARGE_CONFIG_CHARGING_H
#define CHARGE_CONFIG_CHARGING_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/** 离线卡号槽位数量 */
#define CHARGE_CONFIG_OFFLINE_CARD_NUM   50U
/** 离线车辆 MAC/VIN 槽位数量 */
#define CHARGE_CONFIG_OFFLINE_VIN_NUM    50U
/** 离线卡号字符串最大长度（含结尾 0） */
#define CHARGE_CONFIG_OFFLINE_CARD_LEN   17U
/** 车辆 MAC/VIN 字符串最大长度（含结尾 0），VIN 为 17 位 */
#define CHARGE_CONFIG_OFFLINE_VIN_LEN    18U

/**
 * @brief 离线充电配置
 *
 */
typedef struct
{
    char card[CHARGE_CONFIG_OFFLINE_CARD_NUM][CHARGE_CONFIG_OFFLINE_CARD_LEN]; /**< 离线卡号白名单 */
    char vin[CHARGE_CONFIG_OFFLINE_VIN_NUM][CHARGE_CONFIG_OFFLINE_VIN_LEN];     /**< 车辆 MAC/VIN 白名单 */
    uint8_t pnc_enabled;            /**< 离线模式下 PnC（即插即充）使能 */
} CHARGE_CONFIG_OFFLINE_T;

/**
 * @brief 充电行为配置
 *
 */
typedef struct
{
    uint8_t  mac_auto_countdown_enabled;  /**< MAC 模式下是否启用自动倒计时启动 */
    uint8_t  lcd_direct_stop_enabled;     /**< 是否允许 LCD 按钮直接停止充电（无需刷卡确认） */
    uint16_t mac_auto_countdown_s;        /**< 自动 MAC 充电倒计时秒数 */
    uint32_t grid_power_limit_w;          /**< 电网功率限制，1W */
    uint8_t  boost_mode_enabled;          /**< 是否启用 Boost 模式 */
    uint8_t  soc_limit_percent;           /**< 充电 SOC 用户设定上限，%，100 表示不限制 */

    /* ---- 离线充电（仅离线模式生效） ---- */
    CHARGE_CONFIG_OFFLINE_T offline;
} CONFIG_CHARGING_T;

/**
 * @brief 充电行为配置在 EEPROM 中独占的固定存储块大小，字节
 *
 */
#define CHARGE_CONFIG_CHARGING_BLOCK_SIZE 2048U

typedef struct
{
    CONFIG_CHARGING_T charging;
    char reserved[CHARGE_CONFIG_CHARGING_BLOCK_SIZE - sizeof(CONFIG_CHARGING_T)];
} CHARGE_CONFIG_CHARGING_T;

void charge_config_charging_init(void);
bool charge_config_charging_get(CONFIG_CHARGING_T *out);

#ifdef __cplusplus
}
#endif
#endif
