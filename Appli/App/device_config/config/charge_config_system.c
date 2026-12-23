/**
 * @file    charge_config_system.c
 * @brief   系统相关配置读取接口实现
 * @note    上电初始化配置 RAM 镜像，供 Modbus 读写。当前未接入 EEPROM 读写。
 *          EEPROM 存储块大小由 CHARGE_CONFIG_SYSTEM_BLOCK_SIZE 固定，结构体之后的空间全部为预留，
 *          新增字段追加在 CHARGE_CONFIG_SYSTEM_T 尾部即可，
 *          不得调整已有字段的顺序与类型。
 */

#include "charge_config_system.h"
#include "charge_config_internal.h"

#include <stddef.h>
#include <string.h>

/** EEPROM 数据名称，仅用于日志打印 */
#define CHARGE_CONFIG_SYSTEM_NAME "system"

/**
 * @brief EEPROM 存储块：配置结构体 + 尾部预留区，整块固定 CHARGE_CONFIG_SYSTEM_BLOCK_SIZE 字节
 */
typedef union
{
    CHARGE_CONFIG_SYSTEM_T data;                        /**< 有效配置字段 */
    uint8_t block[CHARGE_CONFIG_SYSTEM_BLOCK_SIZE];     /**< 整块，data 之后全部为预留 */
} CHARGE_CONFIG_SYSTEM_STORE_T;

/* 编译期检查：配置结构体不得超出存储块，超出说明预留区已耗尽 */
typedef char charge_config_system_store_check_t
    [(sizeof(CHARGE_CONFIG_SYSTEM_T) <= CHARGE_CONFIG_SYSTEM_BLOCK_SIZE) ? 1 : -1];

/** 配置 RAM 镜像，上电由 charge_config_system_init() 填充 */
static CHARGE_CONFIG_SYSTEM_STORE_T s_config;

/* ============================================================================
 * 接口函数实现
 * ==========================================================================*/

void charge_config_system_init(void)
{
    memset(&s_config, 0, sizeof(s_config));
    s_config.data.system.modbus_slave_addr = 1;
    s_config.data.system.modbus_baudrate = 115200;
}

void charge_config_system_save(void)
{
    return;
}

void charge_config_system_get(CHARGE_CONFIG_SYSTEM_T *config)
{
    if (config == NULL || !charge_config_lock())
    {
        return;
    }

    memcpy(config, &s_config.data, sizeof(*config));
    charge_config_unlock();
}

CONFIG_SYSTEM_T *charge_config_system_instance(void)
{
    return &s_config.data.system;
}
