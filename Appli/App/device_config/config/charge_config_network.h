/* CCU network 数据结构。当前工程只接入 RAM，不负责 EEPROM 读写。 */
#ifndef CHARGE_CONFIG_NETWORK_H
#define CHARGE_CONFIG_NETWORK_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/** IP 地址类字段最大长度（含结尾 0，IPv4 点分十进制） */
#define CHARGE_CONFIG_IP_ADDR_MAX_LEN  16U

/** APN 相关字段最大长度（含结尾 0） */
#define CHARGE_CONFIG_APN_MAX_LEN      32U

/** WIFI 名称最大长度（含结尾 0） */
#define CHARGE_CONFIG_WIFI_SSID_MAX_LEN 32U

/** WIFI 密码最大长度（含结尾 0） */
#define CHARGE_CONFIG_WIFI_PWD_MAX_LEN  64U

/**
 * @brief 联网配置
 *
 */
typedef struct
{
    /* ---- 模式 ---- */
    uint8_t offline_mode_enabled;    /**< 是否启用离线模式，1 启用（不联网），0 联网 */
    uint8_t ethernet_enabled;        /**< 是否启用以太网 */
    uint8_t lte_enabled;             /**< 是否启用 LTE（4G） */
    uint8_t wifi_enabled;            /**< 是否启用 WIFI */
    uint8_t auto_switch_enabled;     /**< 是否启用自动网络模式切换 */
    uint16_t auto_switch_time_s;     /**< 自动网络切换时长（判定无网的等待时间），秒 */

    /* ---- LTE ---- */
    char apn[CHARGE_CONFIG_APN_MAX_LEN];          /**< LTE APN */
    char apn_user[CHARGE_CONFIG_APN_MAX_LEN];     /**< LTE APN 用户名，空串表示无需认证 */
    char apn_password[CHARGE_CONFIG_APN_MAX_LEN]; /**< LTE APN 密码 */
    char lte_dns_primary[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< LTE 主 DNS，空串表示使用运营商默认 */
    char lte_dns_backup[CHARGE_CONFIG_IP_ADDR_MAX_LEN];  /**< LTE 备用 DNS，空串表示使用运营商默认 */

    /* ---- WIFI ---- */
    char wifi_ssid[CHARGE_CONFIG_WIFI_SSID_MAX_LEN];      /**< WIFI 名称 */
    char wifi_password[CHARGE_CONFIG_WIFI_PWD_MAX_LEN];   /**< WIFI 密码 */
    uint8_t wifi_dhcp_enabled;                            /**< WIFI 是否启用 DHCP，1 动态获取，0 使用静态地址 */
    char wifi_static_ip[CHARGE_CONFIG_IP_ADDR_MAX_LEN];   /**< WIFI 静态 IP，DHCP 关闭时生效 */
    char wifi_subnet_mask[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< WIFI 子网掩码，DHCP 关闭时生效 */
    char wifi_default_gateway[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< WIFI 默认网关，DHCP 关闭时生效 */
    char wifi_dns_primary[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< WIFI 主 DNS，空串表示未配置 */
    char wifi_dns_backup[CHARGE_CONFIG_IP_ADDR_MAX_LEN];  /**< WIFI 备用 DNS，空串表示未配置 */

    /* ---- W5500 通道 0 ---- */
    uint8_t w5500_0_dhcp_enabled;                            /**< 通道 0 是否启用 DHCP，1 动态获取，0 使用静态地址 */
    char w5500_0_static_ip[CHARGE_CONFIG_IP_ADDR_MAX_LEN];   /**< 通道 0 静态 IP，DHCP 关闭时生效 */
    char w5500_0_subnet_mask[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< 通道 0 子网掩码，DHCP 关闭时生效 */
    char w5500_0_default_gateway[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< 通道 0 默认网关，DHCP 关闭时生效 */
    char w5500_0_dns_primary[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< 通道 0 主 DNS，空串表示未配置 */
    char w5500_0_dns_backup[CHARGE_CONFIG_IP_ADDR_MAX_LEN];  /**< 通道 0 备用 DNS，空串表示未配置 */

    /* ---- W5500 通道 1 ---- */
    uint8_t w5500_1_dhcp_enabled;                            /**< 通道 1 是否启用 DHCP，1 动态获取，0 使用静态地址 */
    char w5500_1_static_ip[CHARGE_CONFIG_IP_ADDR_MAX_LEN];   /**< 通道 1 静态 IP，DHCP 关闭时生效 */
    char w5500_1_subnet_mask[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< 通道 1 子网掩码，DHCP 关闭时生效 */
    char w5500_1_default_gateway[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< 通道 1 默认网关，DHCP 关闭时生效 */
    char w5500_1_dns_primary[CHARGE_CONFIG_IP_ADDR_MAX_LEN]; /**< 通道 1 主 DNS，空串表示未配置 */
    char w5500_1_dns_backup[CHARGE_CONFIG_IP_ADDR_MAX_LEN];  /**< 通道 1 备用 DNS，空串表示未配置 */
} CONFIG_NETWORK_T;

/**
 * @brief 联网配置在 EEPROM 中独占的固定存储块大小，字节
 *
 */
#define CHARGE_CONFIG_NETWORK_BLOCK_SIZE 2048U

typedef struct
{
    CONFIG_NETWORK_T network;
    char reserved[CHARGE_CONFIG_NETWORK_BLOCK_SIZE - sizeof(CONFIG_NETWORK_T)];
} CHARGE_CONFIG_NETWORK_T;

void charge_config_network_init(void);
bool charge_config_network_get(CONFIG_NETWORK_T *out);

#ifdef __cplusplus
}
#endif
#endif
