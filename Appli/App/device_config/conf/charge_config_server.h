/**
 * @file    charge_config_server.h
 * @brief   服务器相关配置读取接口
 * @note    集中定义后台服务器连接参数，数据来源为配置表（EEPROM/配置文件等），
 *          上电初始化后只读，运行期不允许修改；
 *          字符串字段均为 0 结尾的 ASCII 串，未配置时为空串。
 */

#ifndef CHARGE_CONFIG_SERVER_H
#define CHARGE_CONFIG_SERVER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "modbus_reg_map.h"

/** OCPP URL 最大长度（含结尾 0） */
#define CHARGE_CONFIG_OCPP_URL_MAX_LEN     128U

/** HTTP Basic 认证密钥最大长度（含结尾 0） */
#define CHARGE_CONFIG_HTTP_AUTH_KEY_MAX_LEN 64U

/** 自定义厂商名最大长度（含结尾 0） */
#define CHARGE_CONFIG_VENDOR_MAX_LEN       32U

/** 自定义机型名最大长度（含结尾 0） */
#define CHARGE_CONFIG_MODEL_MAX_LEN        32U

/**
 * @brief 服务器配置
 * @note  所有字段为只读快照，一次读取后由调用方保存，
 *        避免在循环任务中反复访问配置文件。
 */
typedef struct
{
    char ocpp_url[CHARGE_CONFIG_OCPP_URL_MAX_LEN];          /**< OCPP 后台地址，如 ws://或wss://开头的完整 URL */
    char http_auth_key[CHARGE_CONFIG_HTTP_AUTH_KEY_MAX_LEN];/**< HTTP Basic 认证密钥（Authorization 头 base key） */
    char vendor[CHARGE_CONFIG_VENDOR_MAX_LEN];              /**< 自定义厂商名（OCPP vendor） */
    char model[CHARGE_CONFIG_MODEL_MAX_LEN];                /**< 自定义机型名（OCPP model） */
} CONFIG_SERVER_T;

/**
 * @brief 服务器配置在 EEPROM 中独占的固定存储块大小，字节
 * @note  新增字段只能追加在 CONFIG_SERVER_T 尾部，且不得使结构体超出该块大小。
 */
#define CHARGE_CONFIG_SERVER_BLOCK_SIZE 2048U

typedef struct
{
    CONFIG_SERVER_T server;
    char reserved[CHARGE_CONFIG_SERVER_BLOCK_SIZE - sizeof(CONFIG_SERVER_T)];
} CHARGE_CONFIG_SERVER_T;

extern const modbus_reg_map_t charge_config_server_reg_map[];
extern const size_t charge_config_server_reg_count;

#ifdef __cplusplus
}
#endif

#endif /* CHARGE_CONFIG_SERVER_H */
