/**
 * @file    charge_config_system.h
 * @brief   系统相关配置读取接口
 * @note    集中定义系统级参数（通讯、鉴权方式、CAN 地址等），
 *          数据来源为配置表（EEPROM/配置文件等），
 *          Modbus 写入更新 RAM 镜像。
 */

#ifndef CHARGE_CONFIG_SYSTEM_H
#define CHARGE_CONFIG_SYSTEM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include "charge_config_limits.h"

/**
 * @brief 系统配置
 * @note  调用方获取的快照不会随 RAM 镜像更新。
 */
typedef struct
{
    /* ---- Modbus ---- */
    uint8_t  modbus_slave_addr;        /**< Modbus 从机地址 */
    uint32_t modbus_baudrate;          /**< Modbus 波特率，bps */
    uint8_t  modbus_power_ctrl_enabled;/**< 是否允许 Modbus 控制本机功率 */

    /* ---- 鉴权方式 ---- */
    uint8_t mac_auth_enabled;          /**< MAC 鉴权是否启用 */
    uint8_t pos_auth_enabled;          /**< POS 鉴权是否启用 */
    uint8_t rfid_auth_enabled;         /**< RFID 鉴权是否启用 */

    /* ---- 分体机 CAN ---- */
    uint8_t split_can_addr[CHARGE_CONNECTOR_NUM]; /**< 分体机枪头 CAN 地址，索引 0/1 对应 1 枪/2 枪 */
} CONFIG_SYSTEM_T;

/**
 * @brief 系统配置在 EEPROM 中独占的固定存储块大小，字节
 * @note  新增字段只能追加在 CONFIG_SYSTEM_T 尾部，且不得使结构体超出该块大小。
 */
#define CHARGE_CONFIG_SYSTEM_BLOCK_SIZE 2048U

typedef struct
{
    CONFIG_SYSTEM_T system;
    char reserved[CHARGE_CONFIG_SYSTEM_BLOCK_SIZE - sizeof(CONFIG_SYSTEM_T)];
} CHARGE_CONFIG_SYSTEM_T;

void charge_config_system_init(void);
bool charge_config_system_get(CONFIG_SYSTEM_T *out);

#ifdef __cplusplus
}
#endif

#endif /* CHARGE_CONFIG_SYSTEM_H */
