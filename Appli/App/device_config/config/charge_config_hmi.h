/* CCU hmi 数据结构。当前工程只接入 RAM，不负责 EEPROM 读写。 */
#ifndef CHARGE_CONFIG_HMI_H
#define CHARGE_CONFIG_HMI_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "charge_config_limits.h"

/** 账户权限级别数量：权限1 只读，权限2 可读写 */
#define CHARGE_CONFIG_HMI_AUTH_LEVEL_NUM    2U
/** 每个权限级别支持的账户数量 */
#define CHARGE_CONFIG_HMI_ACCOUNT_NUM       5U
/** 用户名/密码字符串最大长度（含结尾 0） */
#define CHARGE_CONFIG_HMI_USERNAME_LEN      17U
#define CHARGE_CONFIG_HMI_PASSWORD_LEN      17U
/** LCD 版本号显示字符串最大长度（含结尾 0） */
#define CHARGE_CONFIG_HMI_VERSION_LEN       32U
/** 二维码字符串最大长度（含结尾 0），暂定 200 */
#define CHARGE_CONFIG_HMI_QRCODE_LEN        200U
/** 管理员密码长度范围 */
#define CHARGE_CONFIG_HMI_ADMIN_PASSWORD_MIN_LEN 6U
#define CHARGE_CONFIG_HMI_ADMIN_PASSWORD_MAX_LEN 10U
/** 峰谷电价时段数量 */
#define CHARGE_CONFIG_HMI_TARIFF_SLOT_NUM   10U
/** 峰谷电价记录标识与版本 */
#define CHARGE_CONFIG_HMI_TARIFF_MAGIC      0x54415246UL
#define CHARGE_CONFIG_HMI_TARIFF_VERSION    1U

/**
 * @brief HMI 显示语种
 */
typedef enum
{
    CHARGE_CONFIG_HMI_LANG_EN = 0,   /**< 英语 */
    CHARGE_CONFIG_HMI_LANG_ZH_CN,    /**< 简体中文 */
    CHARGE_CONFIG_HMI_LANG_FR,       /**< 法语 */
    CHARGE_CONFIG_HMI_LANG_MAX       /**< 语种数量上限 */
} CHARGE_CONFIG_HMI_LANGUAGE_E;

/**
 * @brief HMI 账户权限级别
 */
typedef enum
{
    CHARGE_CONFIG_HMI_AUTH_READONLY = 0,  /**< 权限1：只读，登录后只可读取配置 */
    CHARGE_CONFIG_HMI_AUTH_READWRITE = 1  /**< 权限2：可读写，登录后可读取和修改配置 */
} CHARGE_CONFIG_HMI_AUTH_LEVEL_E;

/**
 * @brief HMI 账户
 *
 */
typedef struct
{
    char username[CHARGE_CONFIG_HMI_USERNAME_LEN]; /**< 用户名，0 结尾，空串表示槽位未使用 */
    char password[CHARGE_CONFIG_HMI_PASSWORD_LEN]; /**< 密码，0 结尾 */
} CHARGE_CONFIG_HMI_ACCOUNT_T;

/**
 * @brief 本地时间
 *
 */
typedef struct
{
    uint16_t year;   /**< 年，如 2026 */
    uint8_t  month;  /**< 月，1~12 */
    uint8_t  day;    /**< 日，1~31 */
    uint8_t  hour;   /**< 时，0~23 */
    uint8_t  minute; /**< 分，0~59 */
    uint8_t  second; /**< 秒，0~59 */
} CHARGE_CONFIG_HMI_LOCAL_TIME_T;

/**
 * @brief 峰谷电价单个时段
 *
 */
typedef struct
{
    uint8_t start_hour;
    uint8_t start_minute;
    uint32_t electricity_price;
} CHARGE_CONFIG_HMI_TARIFF_SLOT_T;

/**
 * @brief HMI 峰谷电价记录
 *
 */
typedef struct
{
    uint32_t magic;
    uint16_t version;
    uint8_t slot_count;
    uint8_t currency_precision;
    char currency_code[4];
    CHARGE_CONFIG_HMI_TARIFF_SLOT_T slots[CHARGE_CONFIG_HMI_TARIFF_SLOT_NUM];
} CHARGE_CONFIG_HMI_TARIFF_T;

/**
 * @brief HMI 配置
 *
 */
typedef struct
{
    /* ---- 功能与显示 ---- */
    uint8_t charge_mode_input_enabled;   /**< 是否启用充电模式功能（通过屏幕输入充电限制） */
    uint8_t bilingual_enabled;           /**< 是否启用双语显示 */
    uint8_t first_language;              /**< 第一语言，取值见 CHARGE_CONFIG_HMI_LANGUAGE_E */
    uint8_t second_language;             /**< 第二语言，取值见 CHARGE_CONFIG_HMI_LANGUAGE_E，双语关闭时忽略 */
    char    lcd_version_text[CHARGE_CONFIG_HMI_VERSION_LEN]; /**< LCD 底部小字版本号，空串显示默认值 */
    uint16_t lcd_sleep_s;                /**< LCD 自动休眠时间，秒；0 表示不灭屏 */
    char    qrcode[CHARGE_CONNECTOR_NUM][CHARGE_CONFIG_HMI_QRCODE_LEN]; /**< 枪头二维码内容，索引 0/1 对应 1 枪/2 枪，空串不显示 */

    /* ---- 账户管理 ---- */
    CHARGE_CONFIG_HMI_ACCOUNT_T account[CHARGE_CONFIG_HMI_AUTH_LEVEL_NUM][CHARGE_CONFIG_HMI_ACCOUNT_NUM];
    /**< 账户表：第一维为权限级别（只读/可读写），第二维为账户槽位 */

    /* ---- 时间 ---- */
    uint8_t server_time_sync_disabled;       /**< 是否禁用服务器时间校准本地时间 */
    CHARGE_CONFIG_HMI_LOCAL_TIME_T local_time; /**< 本地时间，仅 server_time_sync_disabled 时生效 */
    int16_t time_offset_min;                 /**< 本地时间偏移，分钟，支持正负数；
                                              *   服务器时间叠加该偏移后显示在屏幕上 */

    /* ---- 峰谷电价 ---- */
    CHARGE_CONFIG_HMI_TARIFF_T tariff; /**< 峰谷电价配置 */
} CONFIG_HMI_T;

/**
 * @brief HMI 配置在 EEPROM 中独占的固定存储块大小，字节
 *
 */
#define CHARGE_CONFIG_HMI_BLOCK_SIZE 2048U

typedef struct
{
    CONFIG_HMI_T hmi;
    char reserved[CHARGE_CONFIG_HMI_BLOCK_SIZE - sizeof(CONFIG_HMI_T)];
} CHARGE_CONFIG_HMI_T;

void charge_config_hmi_init(void);
bool charge_config_hmi_get(CONFIG_HMI_T *out);

#ifdef __cplusplus
}
#endif
#endif
