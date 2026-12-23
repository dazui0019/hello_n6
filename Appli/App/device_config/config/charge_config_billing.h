/* CCU billing 数据结构。当前工程只接入 RAM，不负责 EEPROM 读写。 */
#ifndef CHARGE_CONFIG_BILLING_H
#define CHARGE_CONFIG_BILLING_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/** 峰谷电价时刻表槽位数量（预留） */
#define CHARGE_CONFIG_TARIFF_SLOT_NUM   10U

/**
 * @brief 服务费计费单位
 */
typedef enum
{
    CHARGE_CONFIG_SERVICE_FEE_PER_HOUR = 0, /**< 按小时计费 */
    CHARGE_CONFIG_SERVICE_FEE_PER_KWH  = 1  /**< 按 kWh 计费 */
} CHARGE_CONFIG_SERVICE_FEE_UNIT_E;

/**
 * @brief 峰谷电价时刻表槽位
 *
 */
typedef struct
{
    uint8_t  start_hour;          /**< 时段起始小时，0~23，0xFF 表示槽位未使用 */
    uint8_t  start_minute;        /**< 时段起始分钟，0~59 */
    uint32_t electricity_price;   /**< 电费，最小货币单位/kWh */
    uint32_t service_fee;         /**< 服务费，最小货币单位/计费单位 */
} CHARGE_CONFIG_TARIFF_SLOT_T;

/**
 * @brief 计费参数配置
 *
 */
typedef struct
{
    /* ---- 货币 ---- */
    char     currency_code[4];             /**< 货币单位，ISO 4217 三字母代码，如 "USD"、"CNY"，0 结尾 */
    uint8_t  currency_precision;           /**< 货币精度：2=分，3=厘（3 位小数） */


    /* ---- 计费开关与方式 ---- */
    uint8_t  local_billing_enabled;        /**< 是否启用本地计费 */
    uint32_t pos_pre_deduct;               /**< POS 预扣款金额，最小货币单位 */
    uint8_t  service_fee_unit;             /**< 服务费计费单位，见 CHARGE_CONFIG_SERVICE_FEE_UNIT_E */

    /* ---- 峰谷电价时刻表 ---- */
    CHARGE_CONFIG_TARIFF_SLOT_T tariff[CHARGE_CONFIG_TARIFF_SLOT_NUM]; /**< 峰谷电价槽位，预留 10 组 */


} CONFIG_BILLING_T;

/**
 * @brief 计费参数配置在 EEPROM 中独占的固定存储块大小，字节
 *
 */
#define CHARGE_CONFIG_BILLING_BLOCK_SIZE 2048U

typedef struct
{
    CONFIG_BILLING_T billing;
    char reserved[CHARGE_CONFIG_BILLING_BLOCK_SIZE - sizeof(CONFIG_BILLING_T)];
} CHARGE_CONFIG_BILLING_T;

void charge_config_billing_init(void);
bool charge_config_billing_get(CONFIG_BILLING_T *out);

#ifdef __cplusplus
}
#endif
#endif
