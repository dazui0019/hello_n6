#include "main.h"
#include "shell.h"
#include "log.h"
#include "lwshell.h"
#include "lwrb/lwrb.h"
#include "port/shell_port.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
#include "shell/cmd/shell_cmd.h"
#include "shell_log_buffer.h"
#include "ch340.h"
#include "device_control.h"
#include "modbus_server.h"
#include <stdatomic.h>
#include <string.h>

extern const lwshell_cmd_t __shell_cmd_start[];
extern const lwshell_cmd_t __shell_cmd_end[];

static const char shell_prompt[] = "shell:~$ ";
static const lwshell_t *shell_instance;
static bool terminal_mode = true;
/* 累计自启动以来两个缓冲区丢弃的日志条数。 */
static volatile uint32_t logRbDropCount;    /* shell接收缓冲区写入失败计数 */
static volatile uint32_t txRbDropCount;     /* 发送缓冲区写入失败计数 */
/* ch340 模式切换 */
static atomic_bool switch_pending;  /* 触发模式切换后, 禁止新的TX数据写入(旧数据照常发送) */
static uint32_t switch_start;

static uint8_t shellReadBuffer[UART_RX_BUFFER_SIZE];    // shell 模块读取
static osSemaphoreId_t shellRxSemaphore;
static uint8_t rb_rxBuffer[RX_RB_SIZE] = {0};           // DMA RX 输入
static lwrb_t rx_rb;
static osThreadId_t shellRcvTaskHandle;
const static osThreadAttr_t shellRcvTask_attributes = {
  .name = "shellRcvTask",
  .stack_size = 2048U,  /* Command callbacks and snprintf run on this stack. */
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

const lwshell_t *shell_get_instance(void)
{
    return shell_instance;
}

bool shell_active(void)
{
    return !atomic_load(&switch_pending) && ch340_get_mode() == CH340_MODE_SHELL;
}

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
    static const char clear_line[] = "\r\x1B[2K";
    size_t required = log_size;

    if (terminal_mode)
    {
        required += sizeof(clear_line) - 1U;
        required += sizeof(shell_prompt) - 1U;

        if (shell_instance != NULL)
        {
            required += shell_instance->buff_ptr;
        }
    }

    if (lwrb_get_free(&tx_rb) < required)
    {
        ++txRbDropCount;
        return;
    }

    if (terminal_mode)
    {
        shell_port_write_str(clear_line);
    }

    if (!shell_port_write_bytes(log, log_size))
    {
        ++txRbDropCount;
    }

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

SHELL_CMD_EXPORT(terminal, shell_cmd_terminal, "terminal on|off");

/* 外部任务只通知 RX，避免和命令回显同时写 tx_rb。 */
#define SHELL_REQUEST_MODBUS (1U << 0)

bool shell_request_modbus(void)
{
    if (!modbus_ch340_ready() || shellRcvTaskHandle == NULL || shellTxTaskHandle == NULL)
    {
        return false;
    }
    if (!shell_active())
    {
        return true;
    }
    if (osThreadFlagsSet(shellRcvTaskHandle, SHELL_REQUEST_MODBUS) & osFlagsError)
    {
        return false;
    }
    (void)osSemaphoreRelease(shellRxSemaphore);
    return true;
}

static void shell_begin_modbus_switch(void)
{
    /* 置位后 shell_active() 会禁止新输出，先把最后一条提示入队。 */
    shell_port_write_str("Switching to Modbus RTU.\r\n");
    switch_start = osKernelGetTickCount();
    atomic_store(&switch_pending, true);
    (void)osSemaphoreRelease(shellTxSemaphore);
}

static int32_t shell_cmd_ch340(int32_t argc, char **argv)
{
    if (argc != 2 || strcmp(argv[1], "modbus") != 0)
    {
        shell_port_write_str("Usage: ch340 modbus\r\n");
        return -1;
    }
    if (!modbus_ch340_ready())
    {
        shell_port_write_str("CH340 Modbus not ready\r\n");
        return -1;
    }
    shell_begin_modbus_switch();
    return 0;
}

SHELL_CMD_EXPORT(ch340, shell_cmd_ch340, "ch340 modbus");

/* 仅由 TX 任务调用。DMA 完成后才从队列移除数据。 */
static void shell_enter_modbus(size_t remaining)
{
    bool timeout = osKernelGetTickCount() - switch_start >= osKernelGetTickFreq() / 2U;
    if (!timeout && remaining != 0U)
    {
        return;
    }
    bool switched = !timeout && device_control_set_ch340_mode(CH340_MODE_MODBUS);
    atomic_store(&switch_pending, false);
    if (!switched)
    {
        (void)osSemaphoreRelease(shellRxSemaphore);
    }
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
            if (osThreadFlagsGet() & SHELL_REQUEST_MODBUS)
            {
                (void)osThreadFlagsClear(SHELL_REQUEST_MODBUS);
                if (shell_active())
                {
                    shell_begin_modbus_switch();
                }
                break;
            }
            if (!shell_active())
            {
                break;
            }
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
                    /* 如果在lwshell_input里面发生ch340模式切换, 则立即退出当前输入处理流程 */
                    if (!shell_active())
                    {
                        break;
                    }
                    shell_print_input_line();
                    start = i + 1U;
                }
            }
            if (!shell_active())
            {
                break;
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
            /* 先读请求再取队列长度，避免用提示入队前的空队列判断。 */
            bool pending = atomic_load(&switch_pending);
            size_t count = lwrb_get_linear_block_read_length(&tx_rb);
            if (pending)
            {
                shell_enter_modbus(count);
            }
            /* 切换等待期间仍需发完已入队的数据。 */
            if (count == 0U || ch340_get_mode() != CH340_MODE_SHELL)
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
    if (shellRxSemaphore == NULL || !shell_active()) {
        return false;
    }

    /* 日志任务和异步命令共用单写者缓冲区，记录头和正文必须连续写入。 */
    vTaskSuspendAll();
    bool queued = shell_log_buffer_write(log, size);
    if (!queued) {
        ++logRbDropCount;
    }
    (void)xTaskResumeAll();
    if (!queued) {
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

    lwshell_register_static_cmds(
        __shell_cmd_start,
        __shell_cmd_end - __shell_cmd_start
    );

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
}
