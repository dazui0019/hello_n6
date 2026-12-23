/* CCU pos 数据结构。当前工程只接入 RAM，不负责 EEPROM 读写。 */
#ifndef CHARGE_CONFIG_POS_H
#define CHARGE_CONFIG_POS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#define POS_DEVICE_CONNECTOR_MAX 2U
#define POS_DEVICE_REFERENCE_SIZE 36U
#define POS_DEVICE_HOST_DATA_SIZE 260U
#define POS_DEVICE_ACCOUNT_SIZE 20U

/**
 * @brief 离线订单所处阶段，决定掉电后补发的命令
 */
typedef enum
{
    CHARGE_CONFIG_POS_STAGE_NONE = 0,   /**< 无记录 */
    CHARGE_CONFIG_POS_STAGE_AUTHORIZED, /**< TransactionStart 已成功，等待完成或撤销 */
    CHARGE_CONFIG_POS_STAGE_COMPLETING  /**< Completion 已发出，等待 POS 确认 */
} CHARGE_CONFIG_POS_STAGE_E;

/**
 * @brief 单把枪的离线订单记录
 *
 */
/**
 * @brief 单把枪的离线订单（接口传输用，不直接持久化）
 *
 */
typedef struct
{
    uint8_t valid;                                          /**< 1=记录有效 */
    uint8_t stage;                                          /**< CHARGE_CONFIG_POS_STAGE_E */
    uint8_t connector_index;                                /**< 枪头索引 */
    uint8_t amount_scale;                                   /**< 金额小数位 */
    uint8_t amount_valid;                                   /**< 1=amount 有效 */
    uint8_t reserved0[3];                                   /**< 对齐保留 */

    int64_t amount;                                         /**< 最小货币单位金额 */

    char reference[POS_DEVICE_REFERENCE_SIZE];              /**< 本机订单流水号 */
    char host_reference[POS_DEVICE_REFERENCE_SIZE];         /**< POS 后台流水号 */
    char host_data[POS_DEVICE_HOST_DATA_SIZE];              /**< POS 后台数据 */
    char account[POS_DEVICE_ACCOUNT_SIZE];                  /**< 卡号，可为空 */
} CHARGE_CONFIG_POS_ORDER_T;

/**
 * @brief POS 离线订单持久化数据
 *
 */
typedef struct
{
    uint8_t valid[POS_DEVICE_CONNECTOR_MAX];                /**< 1=记录有效 */
    uint8_t stage[POS_DEVICE_CONNECTOR_MAX];                /**< CHARGE_CONFIG_POS_STAGE_E */
    uint8_t connector_index[POS_DEVICE_CONNECTOR_MAX];      /**< 枪头索引 */
    uint8_t amount_scale[POS_DEVICE_CONNECTOR_MAX];         /**< 金额小数位 */
    uint8_t amount_valid[POS_DEVICE_CONNECTOR_MAX];         /**< 1=amount 有效 */
    uint8_t reserved0[POS_DEVICE_CONNECTOR_MAX];            /**< 对齐保留 */

    int64_t amount[POS_DEVICE_CONNECTOR_MAX];               /**< 最小货币单位金额 */

    char reference[POS_DEVICE_CONNECTOR_MAX][POS_DEVICE_REFERENCE_SIZE];     /**< 本机订单流水号 */
    char host_reference[POS_DEVICE_CONNECTOR_MAX][POS_DEVICE_REFERENCE_SIZE];/**< POS 后台流水号 */
    char host_data[POS_DEVICE_CONNECTOR_MAX][POS_DEVICE_HOST_DATA_SIZE];     /**< POS 后台数据 */
    char account[POS_DEVICE_CONNECTOR_MAX][POS_DEVICE_ACCOUNT_SIZE];         /**< 卡号，可为空 */
} CONFIG_POS_ORDER_T;

/**
 * @brief POS 离线订单在 EEPROM 中独占的固定存储块大小，字节
 *
 */
#define CHARGE_CONFIG_POS_BLOCK_SIZE 1024U

/**
 * @brief EEPROM 存储块：数据 + 尾部预留区
 */
typedef struct
{
    CONFIG_POS_ORDER_T pos_order;
    char reserved[CHARGE_CONFIG_POS_BLOCK_SIZE - sizeof(CONFIG_POS_ORDER_T)];
} CHARGE_CONFIG_POS_T;

bool charge_config_pos_publish(const CONFIG_POS_ORDER_T *snapshot);

#ifdef __cplusplus
}
#endif
#endif
