#include "rtc.h"
#include "shell.h"
#include "shell/port/shell_port.h"
#include "printf.h"

static int32_t cmd_rtc(int32_t argc, char **argv)
{
    (void)argv;
    if (argc != 1) {
        shell_port_write_str("Usage: rtc\r\n");
        return -1;
    }

    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;
    /* 先读时间，再读日期，解除 RTC 影子寄存器锁定。 */
    if (HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN) != HAL_OK ||
        HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN) != HAL_OK) {
        shell_port_write_str("RTC read failed\r\n");
        return -1;
    }

    char line[32];
    snprintf(line, sizeof(line), "%04u-%02u-%02u %02u:%02u:%02u\r\n",
             2000U + date.Year, date.Month, date.Date,
             time.Hours, time.Minutes, time.Seconds);
    return shell_port_write_str(line) ? 0 : -1;
}

SHELL_CMD_EXPORT(rtc, cmd_rtc, "rtc - read RTC date and time");
