#include "sdmmc.h"
#include "fx_stm32_sd_driver.h"
#include "shell.h"
#include "shell/port/shell_port.h"
#include "work_queue.h"
#include <errno.h>
#include "printf.h"
#include <stdlib.h>
#include <string.h>

#define SD_USAGE "sd info | sd state | sd read <poll|dma> <sector> | " \
                 "sd stress <poll|dma> <sector> <count> | sd stress stop"

typedef struct {
    enum { SD_INFO, SD_STATE, SD_READ_POLL, SD_READ_DMA, SD_STRESS_POLL, SD_STRESS_DMA, SD_STOP } action;
    uint32_t sector;
    uint32_t count;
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

static bool sd_read_block(uint32_t sector)
{
    if (sector >= hsd1.SdCard.LogBlockNbr) {
        sd_output("Sector out of range\r\n");
        return false;
    }

    HAL_StatusTypeDef ret = HAL_SD_ReadBlocks(&hsd1, block, sector, 1, 1000);
    if (ret != HAL_OK) {
        snprintf(line, sizeof(line), "Read failed, ret=%d, error=0x%08lX\r\n",
                 (int)ret, (unsigned long)hsd1.ErrorCode);
        sd_output(line);
        return false;
    }
    return true;
}

static bool sd_fx_read_block(uint32_t sector)
{
    if (sector >= hsd1.SdCard.LogBlockNbr) {
        sd_output("Sector out of range\r\n");
        return false;
    }

    if (fx_stm32_sd_read_blocks(FX_STM32_SD_INSTANCE, (UINT *)block, sector, 1U) != 0) {
        snprintf(line, sizeof(line), "DMA start failed, error=0x%08lX\r\n",
                 (unsigned long)hsd1.ErrorCode);
        sd_output(line);
        return false;
    }

    UINT result = fx_stm32_sd_wait();
    if (result != FX_SUCCESS) {
        uint32_t error = hsd1.ErrorCode;
        snprintf(line, sizeof(line), "DMA read failed, wait=%u, error=0x%08lX\r\n",
                 result, (unsigned long)error);
        sd_output(line);
        return false;
    }
    return true;
}

typedef bool (*SdReadBlock)(uint32_t sector);

/* 状态只由串行 worker 访问。每批结束重新排队，允许其他命令和 stop 执行。 */
static struct {
    SdReadBlock read_block;
    uint32_t sector;
    uint32_t count;
    uint32_t passed;
    uint32_t start;
    bool stop;
    uint8_t reference[sizeof(block)];
} stress;

static void sd_stress_batch(const void *data, size_t size)
{
    (void)data;
    (void)size;
    const char *status = "stopped";
    for (unsigned n = 0; n < 16 && !stress.stop; ++n) {
        /* 若读取没有覆盖整个缓冲区，未写入的字节一定不同于基准。 */
        for (size_t i = 0; i < sizeof(block); ++i) {
            block[i] = (uint8_t)~stress.reference[i];
        }
        if (!stress.read_block(stress.sector)) {
            status = "read failed";
            break;
        }
        if (memcmp(block, stress.reference, sizeof(block)) != 0) {
            status = "data mismatch";
            break;
        }
        if (++stress.passed == stress.count) {
            status = "passed";
            break;
        }
        if (n == 15) {
            if (work_queue_submit(sd_stress_batch, NULL, 0)) {
                return;
            }
            status = "queue full";
        }
    }

    uint32_t elapsed = HAL_GetTick() - stress.start;
    snprintf(line, sizeof(line), "SD stress %s: sector=%lu, verified=%lu/%lu, elapsed=%lu ms\r\n",
             status, (unsigned long)stress.sector, (unsigned long)stress.passed,
             (unsigned long)stress.count, (unsigned long)elapsed);
    sd_output(line);
    stress.count = 0;
}

static void sd_stress_start(uint32_t sector, uint32_t count, SdReadBlock read_block)
{
    if (stress.count != 0) {
        sd_output("SD stress already running\r\n");
        return;
    }
    if (!read_block(sector)) {
        return;
    }
    stress.read_block = read_block;
    memcpy(stress.reference, block, sizeof(block));
    stress.sector = sector;
    stress.count = count;
    stress.passed = 0;
    stress.stop = false;
    sd_output(read_block == sd_read_block
              ? "SD polling stress started, use 'sd stress stop' to stop\r\n"
              : "SD DMA stress started, use 'sd stress stop' to stop\r\n");
    stress.start = HAL_GetTick();
    sd_stress_batch(NULL, 0);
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
    case SD_READ_POLL:
        if (sd_read_block(req.sector)) {
            sd_print_block();
        }
        break;
    case SD_READ_DMA:
        memset(block, 0xAA, sizeof(block));
        if (sd_fx_read_block(req.sector)) {
            sd_print_block();
        }
        break;
    case SD_STRESS_DMA:
        sd_stress_start(req.sector, req.count, sd_fx_read_block);
        break;
    case SD_STRESS_POLL:
        sd_stress_start(req.sector, req.count, sd_read_block);
        break;
    case SD_STOP:
        if (stress.count != 0) {
            stress.stop = true;
        } else {
            sd_output("SD stress not running\r\n");
        }
        break;
    }
}

static bool sd_parse_uint(const char *text, uint32_t *value)
{
    char *end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);
    if (text[0] < '0' || text[0] > '9' || *end || errno == ERANGE || number > UINT32_MAX) {
        return false;
    }
    *value = (uint32_t)number;
    return true;
}

static int32_t cmd_sd(int32_t argc, char **argv)
{
    SdRequest req = {0};
    if (argc == 2 && strcmp(argv[1], "info") == 0) {
        req.action = SD_INFO;
    } else if (argc == 2 && strcmp(argv[1], "state") == 0) {
        req.action = SD_STATE;
    } else if (argc == 3 && strcmp(argv[1], "stress") == 0 && strcmp(argv[2], "stop") == 0) {
        req.action = SD_STOP;
    } else if ((argc == 4 && strcmp(argv[1], "read") == 0) ||
               (argc == 5 && strcmp(argv[1], "stress") == 0)) {
        bool dma = strcmp(argv[2], "dma") == 0;
        if (!dma && strcmp(argv[2], "poll") != 0) {
            shell_port_write_str("Expected poll or dma\r\n");
            return -1;
        }
        if (!sd_parse_uint(argv[3], &req.sector)) {
            shell_port_write_str("Invalid sector\r\n");
            return -1;
        }
        if (argc == 4) {
            req.action = dma ? SD_READ_DMA : SD_READ_POLL;
        } else {
            if (!sd_parse_uint(argv[4], &req.count) || req.count == 0) {
                shell_port_write_str("Expected a positive count\r\n");
                return -1;
            }
            req.action = dma ? SD_STRESS_DMA : SD_STRESS_POLL;
        }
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
