/* CCU boot 数据结构。当前工程只接入 RAM，不负责 EEPROM 读写。 */
#ifndef CHARGE_CONFIG_BOOT_H
#define CHARGE_CONFIG_BOOT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/* ============================================================================
 * 固件封装格式
 * ==========================================================================*/

/** 固定包头长度（AES128 加密，全 0 IV），字节 */
#define BOOT_PKG_HEADER_SIZE    1024U
/** 固件 SHA256 签名长度（AES128 加密，全 0 IV），字节 */
#define BOOT_PKG_SIGNATURE_SIZE 1024U
/** 固件签名证书 leaf_cert.pem 长度（AES128 加密，全 0 IV），字节 */
#define BOOT_PKG_CERT_SIZE      4096U

/** 固件包记录总长度，字节 */
#define BOOT_PKG_RECORD_SIZE \
    (BOOT_PKG_HEADER_SIZE + BOOT_PKG_SIGNATURE_SIZE + BOOT_PKG_CERT_SIZE)

/** 包头固定开头标识符，必须校验 */
#define BOOT_PKG_MAGIC      "DCBINFIRM0"
/** 包头固定开头标识符长度，字节 */
#define BOOT_PKG_MAGIC_SIZE 10U

/** 包头内字符串字段（硬件版本/软件版本/产品型号）长度，字节，不保证 0 结尾 */
#define BOOT_PKG_STRING_SIZE 50U

/** 包头明文字段偏移，字节 */
#define BOOT_PKG_HW_VER_OFFSET   10U  /**< 硬件版本，字符串 */
#define BOOT_PKG_SW_VER_OFFSET   60U  /**< 软件版本，字符串 */
#define BOOT_PKG_MODEL_OFFSET    110U /**< 产品型号，字符串 */
#define BOOT_PKG_BIN_SIZE_OFFSET 160U /**< 原始 bin 固件大小，4 字节大端 */
#define BOOT_PKG_SHA256_OFFSET   164U /**< 固件 SHA256 */
#define BOOT_PKG_SHA256_SIZE     32U
#define BOOT_PKG_SIG_CRC_OFFSET  196U /**< 签名密文 CRC16 MODBUS，2 字节大端 */
#define BOOT_PKG_CERT_CRC_OFFSET 198U /**< 证书密文 CRC16 MODBUS，2 字节大端 */

/** 固件包记录在 EEPROM 中的分块长度，字节 */
#define CHARGE_CONFIG_BOOT_BLOCK_SIZE 2048U

/** 固件包记录占用的配置块数量 */
#define CHARGE_CONFIG_BOOT_BLOCK_NUM \
    ((BOOT_PKG_RECORD_SIZE) / (CHARGE_CONFIG_BOOT_BLOCK_SIZE))

/**
 * @brief 固件包记录
 *
 */
typedef struct boot_fw_record_s
{
    uint8_t header[BOOT_PKG_HEADER_SIZE];       /**< 固定包头密文，AES-128-CBC，全 0 IV */
    uint8_t signature[BOOT_PKG_SIGNATURE_SIZE]; /**< 签名密文，AES-128-CBC，全 0 IV */
    uint8_t certificate[BOOT_PKG_CERT_SIZE];    /**< 证书密文，AES-128-CBC，全 0 IV */
} boot_fw_record_t;

/**
 * @brief 从包头解析出的固件包信息
 *
 */
typedef struct
{
    uint8_t  valid;                                 /**< 1 包头解密且标识校验通过，0 无效 */
    char     hw_version[BOOT_PKG_STRING_SIZE + 1U]; /**< 硬件版本 */
    char     sw_version[BOOT_PKG_STRING_SIZE + 1U]; /**< 软件版本 */
    char     model[BOOT_PKG_STRING_SIZE + 1U];      /**< 产品型号 */
    uint32_t bin_size;                              /**< 原始 bin 固件大小，字节 */
    uint8_t  bin_sha256[BOOT_PKG_SHA256_SIZE];      /**< 固件 SHA256 */
    uint16_t signature_crc;                         /**< 签名密文 CRC16 MODBUS */
    uint16_t certificate_crc;                       /**< 证书密文 CRC16 MODBUS */
} BOOT_PKG_INFO_T;

typedef struct
{
    BOOT_PKG_INFO_T info;
    boot_fw_record_t record;
} CONFIG_BOOT_T;

bool charge_config_boot_publish(const BOOT_PKG_INFO_T *snapshot);

bool charge_config_record_publish(const boot_fw_record_t *snapshot);

#ifdef __cplusplus
}
#endif
#endif
