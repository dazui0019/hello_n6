#include "sdmmc.h"
#include "fx_stm32_sd_driver.h"
#include "shell.h"
#include "shell/port/shell_port.h"
#include "work_queue.h"
#include <errno.h>
#include "printf.h"
#include <stdlib.h>
#include <string.h>

#define SD_USAGE "sd info | sd state | sd read <sector> | sd fxread <sector>"

typedef struct {
    enum { SD_INFO, SD_STATE, SD_READ, SD_FXREAD } action;
    uint32_t sector;
} SdRequest;

/* 仅由串行工作队列使用，避免占用 worker 的 1 KiB 栈。 */
_Alignas(4) static uint8_t block[512] __NON_CACHEABLE;  /* sdmmc idma要求4字节对齐 */
/* 每行 4 位偏移、冒号、16 组空格和十六进制字节、CRLF。 */
static char line[32 * (5 + 16 * 3 + 2)];

static void sd_output(const char *text)
{
    shell_log_submit(text, strlen(text));
}

static void sd_info(void)
{
    HAL_SD_CardInfoTypeDef info;
    if (HAL_SD_GetCardInfo(&hsd1, &info) != HAL_OK) {
        sd_output("Get card info failed\r\n");
        return;
    }

    uint64_t bytes = (uint64_t)info.LogBlockNbr * info.LogBlockSize;
    snprintf(line, sizeof(line),
             "Card type: %lu\r\nCard version: %lu\r\n"
             "Block count: %lu\r\nBlock size: %lu bytes\r\nCapacity: %lu MiB\r\n",
             (unsigned long)info.CardType, (unsigned long)info.CardVersion,
             (unsigned long)info.LogBlockNbr, (unsigned long)info.LogBlockSize,
             (unsigned long)(bytes / (1024U * 1024U)));
    sd_output(line);
}

static void sd_state(void)
{
    /* HAL_SD_GetCardState 只追加错误位，先清除上次操作的错误。 */
    hsd1.ErrorCode = HAL_SD_ERROR_NONE;
    HAL_SD_CardStateTypeDef state = HAL_SD_GetCardState(&hsd1);
    if (hsd1.ErrorCode != HAL_SD_ERROR_NONE) {
        snprintf(line, sizeof(line), "State query failed, error=0x%08lX\r\n",
                 (unsigned long)hsd1.ErrorCode);
    } else {
        snprintf(line, sizeof(line), "Card state: %lu%s\r\n",
                 (unsigned long)state, state == HAL_SD_CARD_TRANSFER ? " (TRANSFER)" : "");
    }
    sd_output(line);
}

static void sd_print_block(void);

static void sd_read(uint32_t sector)
{
    if (sector >= hsd1.SdCard.LogBlockNbr) {
        sd_output("Sector out of range\r\n");
        return;
    }

    HAL_StatusTypeDef ret = HAL_SD_ReadBlocks(&hsd1, block, sector, 1, 1000);
    if (ret != HAL_OK) {
        snprintf(line, sizeof(line), "Read failed, ret=%d, error=0x%08lX\r\n",
                 (int)ret, (unsigned long)hsd1.ErrorCode);
        sd_output(line);
        return;
    }
    sd_print_block();
}

/* CubeMX 的等待宏超时时直接 return FX_IO_ERROR。 */
static UINT sd_fx_wait_read(void)
{
    FX_STM32_SD_READ_CPLT_NOTIFY();
    return FX_SUCCESS;
}

static void sd_fx_read(uint32_t sector)
{
    if (sector >= hsd1.SdCard.LogBlockNbr) {
        sd_output("Sector out of range\r\n");
        return;
    }

    if (fx_stm32_sd_read_blocks(FX_STM32_SD_INSTANCE, (UINT *)block, sector, 1U) != 0) {
        snprintf(line, sizeof(line), "DMA start failed, error=0x%08lX\r\n",
                 (unsigned long)hsd1.ErrorCode);
        sd_output(line);
        return;
    }

    UINT result = sd_fx_wait_read();
    if (result != FX_SUCCESS || hsd1.ErrorCode != HAL_SD_ERROR_NONE) {
        uint32_t error = hsd1.ErrorCode;
        HAL_SD_Abort(&hsd1);
        snprintf(line, sizeof(line), "DMA read failed, wait=%u, error=0x%08lX\r\n",
                 result, (unsigned long)error);
        sd_output(line);
        return;
    }
    sd_print_block();
}

static void sd_print_block(void)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t len = 0;
    for (unsigned i = 0; i < sizeof(block); i += 16) {
        len += snprintf(line + len, sizeof(line) - len, "%04X:", i);
        for (unsigned j = 0; j < 16; ++j) {
            uint8_t byte = block[i + j];
            line[len++] = ' ';
            line[len++] = hex[byte >> 4];
            line[len++] = hex[byte & 15];
        }
        line[len++] = '\r';
        line[len++] = '\n';
    }
    shell_log_submit(line, len);
}

static void sd_work_handler(const void *data, size_t size)
{
    SdRequest req;
    if (size != sizeof(req)) {
        return;
    }
    memcpy(&req, data, sizeof(req));
    switch (req.action) {
    case SD_INFO:
        sd_info();
        break;
    case SD_STATE:
        sd_state();
        break;
    case SD_READ:
        sd_read(req.sector);
        break;
    case SD_FXREAD:
        memset(block, 0xAA, sizeof(block));
        sd_fx_read(req.sector);
        break;
    }
}

static int32_t cmd_sd(int32_t argc, char **argv)
{
    SdRequest req = {0};
    if (argc == 2 && strcmp(argv[1], "info") == 0) {
        req.action = SD_INFO;
    } else if (argc == 2 && strcmp(argv[1], "state") == 0) {
        req.action = SD_STATE;
    } else if (argc == 3 && (strcmp(argv[1], "read") == 0 || strcmp(argv[1], "fxread") == 0)) {
        char *end;
        errno = 0;
        unsigned long sector = strtoul(argv[2], &end, 10);
        if (argv[2][0] < '0' || argv[2][0] > '9' || *end || errno == ERANGE ||
            sector > UINT32_MAX) {
            shell_port_write_str("Invalid sector\r\n");
            return -1;
        }
        req.action = strcmp(argv[1], "fxread") == 0 ? SD_FXREAD : SD_READ;
        req.sector = sector;
    } else {
        shell_port_write_str(SD_USAGE "\r\n");
        return -1;
    }

    if (!work_queue_submit(sd_work_handler, &req, sizeof(req))) {
        shell_port_write_str("Work queue busy or unavailable\r\n");
        return -1;
    }
    return 0;
}

SHELL_CMD_EXPORT(sd, cmd_sd, SD_USAGE);
