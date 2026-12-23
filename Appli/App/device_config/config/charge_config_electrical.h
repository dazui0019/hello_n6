/* CCU electrical 数据结构。当前工程只接入 RAM，不负责 EEPROM 读写。 */
#ifndef CHARGE_CONFIG_ELECTRICAL_H
#define CHARGE_CONFIG_ELECTRICAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "charge_config_limits.h"
typedef enum
{
    CHARGE_CONNECTOR_TYPE_CCS2 = 0, /**< CCS2 */
    CHARGE_CONNECTOR_TYPE_GBT,      /**< GB/T */
    CHARGE_CONNECTOR_TYPE_CCS1,     /**< CCS1 */
    CHARGE_CONNECTOR_TYPE_NACS,     /**< NACS */
    CHARGE_CONNECTOR_TYPE_NONE,     /**< 无该枪头：仅允许配置在 2 枪，表示单枪版本 */
    CHARGE_CONNECTOR_TYPE_CCS2_LIB  /**< CCS2 板载库：走 libsecc_n6 直控，不走 CAN 外盒；
                                     *   枚举值追加在 NONE 之后，避免改变已有 EEPROM 取值 */
} CHARGE_CONNECTOR_TYPE_E;

/** 电源模块组数量，对应 ABCD 四组 */
#define CHARGE_CONFIG_POWERUNIT_GROUP_NUM 4U

/** 充电桩 SN 缓冲区长度（含结尾 0），最长 50 个字符 */
#define CHARGE_CONFIG_SN_MAX_LEN 51U

/** 枪温默认告警、故障、温差和恢复回差，单位 0.1℃ */
#define CHARGE_CONFIG_DEFAULT_CONNECTOR_WARN_TEMP_0D1C       650
#define CHARGE_CONFIG_DEFAULT_CONNECTOR_FAULT_TEMP_0D1C      800
#define CHARGE_CONFIG_DEFAULT_CONNECTOR_TEMP_DIFF_0D1C       200U
#define CHARGE_CONFIG_DEFAULT_CONNECTOR_TEMP_HYSTERESIS_0D1C 100U

/**
 * @brief 功率分配模式
 */
typedef enum
{
    CHARGE_CONFIG_SEG_MODE_2SEG = 0, /**< 2 段机 */
    CHARGE_CONFIG_SEG_MODE_4SEG,     /**< 4 段机 */
    CHARGE_CONFIG_SEG_MODE_POWERSTACK /**< 功率堆 */
} CHARGE_CONFIG_SEG_MODE_E;

/**
 * @brief POS 读卡/支付终端类型
 */
typedef enum
{
    CHARGE_CONFIG_POS_TYPE_NONE = 0, /**< 无 POS */
    CHARGE_CONFIG_POS_TYPE_PAX       /**< 百富（PAX）POS */
} CHARGE_CONFIG_POS_TYPE_E;

/**
 * @brief 直流电表型号
 *
 */
typedef enum
{
    CHARGE_CONFIG_DC_METER_ACREL = 0, /**< Acrel/AKR 电表，默认型号 */
    CHARGE_CONFIG_DC_METER_YADA       /**< Yada/YD 电表 */
} CHARGE_CONFIG_DC_METER_MODEL_E;

/**
 * @brief 绝缘监测模块型号
 *
 */
typedef enum
{
    CHARGE_CONFIG_IM_MODEL_GY = 0 /**< 共元 GYIM-DAR 绝缘监测仪，默认型号 */
} CHARGE_CONFIG_IM_MODEL_E;

/**
 * @brief 整机电气配置
 *
 */
typedef struct
{
    /* ---- 充电桩 SN ---- */
    char sn[CHARGE_CONFIG_SN_MAX_LEN]; /**< 充电桩序列号，最长 50 个字符，0 结尾 */

    /* ---- 连接器 ---- */
    CHARGE_CONNECTOR_TYPE_E connector_type[CHARGE_CONNECTOR_NUM]; /**< 每把枪的连接器类型，索引 0/1；
                                                                   *   2 枪配置为 NONE 表示单枪版本；
                                                                   *   1 枪不允许 NONE，读取接口会按 CCS2 兜底 */

    /* ---- 功率与电压电流限制 ---- */
    uint32_t power_limit_w;              /**< 整桩功率限制，1W */
    uint16_t connector_max_voltage_0d1v; /**< 连接器最大输出电压，0.1V */
    uint16_t connector_min_voltage_0d1v; /**< 连接器最小输出电压，0.1V */
    uint16_t connector_max_current_0d1a; /**< 连接器最大输出电流，0.1A */
    uint16_t connector_min_current_0d1a; /**< 连接器最小输出电流，0.1A */

    /* ---- 电网 ---- */
    uint16_t grid_rated_voltage_v; /**< 交流电网额定电压，V */

    /* ---- 热管理 ---- */
    uint8_t heater_supported;       /**< 是否支持加热器，1 支持，0 不支持 */
    uint8_t liquid_pump_supported;  /**< 是否支持液冷泵，1 支持，0 不支持 */

    /* ---- 功率分配 ---- */
    CHARGE_CONFIG_SEG_MODE_E seg_mode;                     /**< 功率分配模式：2 段 / 4 段 / 功率堆 */
    uint8_t group_powerunit_num[CHARGE_CONFIG_POWERUNIT_GROUP_NUM];  /**< ABCD 各组电源模块数量 */

    /* ---- 电源模块 ---- */
    uint8_t  powerunit_brand;                    /**< 电源模块品牌编码，取值由配置表约定，0 未知 */
    uint32_t powerunit_power_w;                  /**< 单个电源模块额定功率，1W */

    /* ---- 电表 ---- */
    CHARGE_CONFIG_DC_METER_MODEL_E dc_meter_model; /**< 直流电表型号，必须为表中型号之一；0 = ACREL */
    uint8_t ac_grid_meter_supported; /**< 是否支持交流电网电表，1 支持，0 不支持 */

    /* ---- 绝缘检测 ---- */
    CHARGE_CONFIG_IM_MODEL_E im_model; /**< 绝缘监测模块型号，必须为表中型号之一；0 = GY */

    /* ---- 环境检测 ---- */
    uint8_t water_detect_enabled;  /**< 水浸检测使能，1 使能，0 关闭 */

    uint8_t smoke_alarm_enabled;   /**< 烟雾报警使能，1 使能，0 关闭 */

    /* ---- 辅助电源 ---- */
    uint8_t aux_24v_supported; /**< 是否支持 24V 辅助电源，仅 GB/T 枪头使用 */

    /* ---- 枪归位检测 ---- */
    uint8_t connector_home_detect[CHARGE_CONNECTOR_NUM]; /**< 每把枪是否带归位检测，1 带，0 不带 */

    /* ---- 电源模块类型（追加字段，保持已有 EEPROM 布局不变） ---- */
    uint8_t powerunit_type; /**< POWERUNIT_TYPE_ACDC / POWERUNIT_TYPE_DCDC，0 未知 */

    /* ---- POS 终端（追加字段，保持已有 EEPROM 布局不变） ---- */
    uint8_t pos_type; /**< CHARGE_CONFIG_POS_TYPE_E，0 = 无 POS */

    /* ---- 枪温检测阈值（追加字段） ---- */
    int16_t connector_warn_temperature_0d1c[CHARGE_CONNECTOR_NUM];
    int16_t connector_fault_temperature_0d1c[CHARGE_CONNECTOR_NUM];
    uint16_t connector_temp_diff_warning_0d1c[CHARGE_CONNECTOR_NUM];
    uint16_t connector_temp_hysteresis_0d1c[CHARGE_CONNECTOR_NUM];

} CONFIG_ELECTRICAL_T;

/**
 * @brief 电气配置在 EEPROM 中独占的固定存储块大小，字节
 *
 */
#define CHARGE_CONFIG_ELECTRICAL_BLOCK_SIZE 2048U

typedef struct
{
    CONFIG_ELECTRICAL_T electrical;
    char reserved[CHARGE_CONFIG_ELECTRICAL_BLOCK_SIZE - sizeof(CONFIG_ELECTRICAL_T)];
} CHARGE_CONFIG_ELECTRICAL_T;

void charge_config_electrical_init(void);
bool charge_config_electrical_get(CONFIG_ELECTRICAL_T *out);

#ifdef __cplusplus
}
#endif
#endif
