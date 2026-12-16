#include "main.h"
#include "shell.h"
#include "log.h"
#include "lwshell.h"
#include "lwrb/lwrb.h"
#include "port/shell_port.h"
#include "cmsis_os.h"
#include "shell/cmd/shell_cmd.h"
#include "shell_log_buffer.h"
#include "shell_work.h"
#include <string.h>

static const char shell_prompt[] = "shell:~$ ";
static const lwshell_t *shell_instance;
static bool terminal_mode = true;

static uint8_t shellReadBuffer[UART_RX_BUFFER_SIZE];    // shell 模块读取
static osSemaphoreId_t shellRxSemaphore;
static uint8_t rb_rxBuffer[RX_RB_SIZE] = {0};           // DMA RX 输入
static lwrb_t rx_rb;
static osThreadId_t shellRcvTaskHandle;
const static osThreadAttr_t shellRcvTask_attributes = {
  .name = "shellRcvTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static osSemaphoreId_t shellTxSemaphore;
static uint8_t rb_txBuffer[TX_RB_SIZE] = {0};
static lwrb_t tx_rb;                                    // DMA TX
static osThreadId_t shellTxTaskHandle;
const static osThreadAttr_t shellTxTask_attributes = {
  .name = "shellTxTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static void shell_print_input_line(void)
{
    if (!terminal_mode)
    {
        return;
    }

    shell_port_write_str(shell_prompt);
    if (shell_instance != NULL && shell_instance->buff_ptr != 0U)
    {
        shell_port_write_bytes(shell_instance->buff, shell_instance->buff_ptr);
    }
}

static void shell_print_log(const char *log, size_t log_size)
{
    if (terminal_mode)
    {
        shell_port_write_str("\r\x1B[2K");
    }
    shell_port_write_bytes(log, log_size);
    shell_print_input_line();
}

/* 终端模式切换 */
static int32_t shell_cmd_terminal(int32_t argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "on") == 0)
    {
        terminal_mode = true;
    }
    else if (argc == 2 && strcmp(argv[1], "off") == 0)
    {
        terminal_mode = false;
    }
    else
    {
        shell_port_write_str("Usage: terminal on|off\r\n");
        return -1;
    }

    shell_port_write_str(terminal_mode ? "Terminal mode on\r\n" : "Terminal mode off\r\n");
    return 0;
}

static void shellRcvTask(void *argument)
{
    (void)argument;
    bool previous_was_cr = false;
    shell_print_input_line();

    for (;;)
    {
        if (osSemaphoreAcquire(shellRxSemaphore, osWaitForever) != osOK)
        {
            continue;
        }

        for (;;)
        {
            size_t count = lwrb_read(&rx_rb, shellReadBuffer, sizeof(shellReadBuffer));

            size_t input_count = 0;
            for (size_t i = 0; i < count; ++i)
            {
                const uint8_t byte = shellReadBuffer[i];
                if (byte != '\n' || !previous_was_cr)
                {
                    shellReadBuffer[input_count++] = (byte == '\r') ? '\n' : byte;
                }
                previous_was_cr = (byte == '\r');
            }

            /* 处理回车, 终端模式下回车后需要重新打印prompt */
            size_t start = 0;
            for (size_t i = 0; i < input_count; ++i)
            {
                if (shellReadBuffer[i] == '\n')
                {
                    lwshell_input(&shellReadBuffer[start], i - start + 1U);
                    shell_print_input_line();
                    start = i + 1U;
                }
            }
            if (start < input_count)
            {
                lwshell_input(&shellReadBuffer[start], input_count - start);
            }

            /* 处理日志输出, 终端模式下需要重绘 */
            size_t log_size;
            bool got_log = shell_log_buffer_read(shellReadBuffer, sizeof(shellReadBuffer),
                                                &log_size);
            if (got_log)
            {
                shell_print_log((const char *)shellReadBuffer, log_size);
            }

            if (count == 0 && !got_log)
            {
                break;
            }
        }
    }
}

/* 发送任务 */
static void shellTxTask(void *argument)
{
    (void) argument;
    for(;;)
    {
        if (osSemaphoreAcquire(shellTxSemaphore, osWaitForever) != osOK)
        {
            continue;
        }
        for(;;)
        {
            size_t count = lwrb_get_linear_block_read_length(&tx_rb);
            if (count == 0U)
            {
                break;
            }

            const uint8_t *data = lwrb_get_linear_block_read_address(&tx_rb);
            if (!shell_port_transmit(data, (uint16_t)count))
            {
                osDelay(1U);
                continue;
            }
            lwrb_skip(&tx_rb, count);
        }
    }
}

static void shell_output(const char *str, lwshell_t *shell)
{
    shell_instance = shell;
    if (str[0] == '\n' && str[1] == '\0')
    {
        str = "\r\n";
    }
    shell_port_write_str(str);
}

bool shell_log_submit(const void *log, size_t size)
{
    if (shellRxSemaphore == NULL || !shell_log_buffer_write(log, size)) {
        return false;
    }

    (void)osSemaphoreRelease(shellRxSemaphore);
    return true;
}

void shell_init()
{
    lwrb_init(&rx_rb, rb_rxBuffer, sizeof(rb_rxBuffer));
    lwrb_init(&tx_rb, rb_txBuffer, sizeof(rb_txBuffer));

    if (!shell_log_buffer_init()) {
        return;
    }

    if(lwshellOK != lwshell_init())
    {
        return;
    }

    lwshell_register_cmd("led", cmd_led, "led [0|1] - toggle LED or set pin level");
    lwshell_register_cmd("terminal", shell_cmd_terminal, "terminal on|off");
    log_register_shell_commands();

    if (lwshell_set_output_fn(shell_output) != lwshellOK) {
        return;
    }

    shellRxSemaphore = osSemaphoreNew(1U, 0U, NULL);
    if (shellRxSemaphore == NULL)
    {
        return;
    }

    shellTxSemaphore = osSemaphoreNew(1U, 0U, NULL);
    if (shellTxSemaphore == NULL)
    {
        return;
    }

    if (!shell_port_init(&rx_rb, &tx_rb, shellRxSemaphore, shellTxSemaphore))
    {
        return;
    }

    shellRcvTaskHandle = osThreadNew(shellRcvTask, NULL, &shellRcvTask_attributes);
    if (shellRcvTaskHandle == NULL)
    {
        return;
    }

    shellTxTaskHandle = osThreadNew(shellTxTask, NULL, &shellTxTask_attributes);
    if (shellTxTaskHandle == NULL)
    {
        return;
    }

    (void)shell_work_init();
}
