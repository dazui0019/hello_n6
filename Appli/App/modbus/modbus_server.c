#include "modbus_server.h"

#include "cmsis_os.h"
#include "modbus_map.h"
#include "modbus_port.h"
#include "modbus_region.h"
#include "log.h"
#include "nanomodbus.h"
#include "usart.h"
#include "ch340.h"
#include <stdatomic.h>

#define MODBUS_SLAVE_ADDRESS  1U
#define MODBUS_BYTE_TIMEOUT_MS 20

LOG_MODULE_REGISTER(conf_modbus_server);

struct modbus_server
{
    nmbs_t modbus;
    lwrb_t rx_rb;
    uint8_t rx_buffer[RX_RB_SIZE];
    osSemaphoreId_t rx_sem;
    modbus_post_action_t post_action;   /* 回调绑定在modbus实例上, 无法区分报文 */
};

static modbus_server_t modbus_server_485;
static modbus_server_t modbus_server_ch340;
static atomic_bool ch340_ready;

bool modbus_server_set_post_action(modbus_server_t *server, modbus_post_action_t action)
{
    if (server == NULL || action == NULL || __get_IPSR() != 0U ||
        server->modbus.msg.broadcast || server->post_action != NULL)
    {
        return false;
    }

    server->post_action = action;
    return true;
}

bool modbus_ch340_ready(void)
{
    return atomic_load(&ch340_ready);
}

void modbus_ch340_receive(const uint8_t *data, uint16_t len)
{
    if (modbus_ch340_ready() && lwrb_write(&modbus_server_ch340.rx_rb, data, len) != 0U)
    {
        (void)osSemaphoreRelease(modbus_server_ch340.rx_sem);
    }
}

static int32_t modbus_read(uint8_t *buffer, uint16_t count, int32_t timeout_ms, void *arg)
{
    modbus_server_t *server = arg;
    const uint32_t start = osKernelGetTickCount();
    const uint32_t timeout_ticks = timeout_ms > 0
        ? (uint32_t)(((uint64_t)timeout_ms * osKernelGetTickFreq() + 999U) / 1000U)
        : 0U;
    size_t received = 0;

    while (received < count)
    {
        received += lwrb_read(&server->rx_rb, buffer + received, count - received);
        if (received == count || timeout_ms == 0)
        {
            break;
        }

        uint32_t remaining = osWaitForever;
        if (timeout_ms > 0)
        {
            const uint32_t elapsed = osKernelGetTickCount() - start;
            if (elapsed >= timeout_ticks)
            {
                break;
            }
            remaining = timeout_ticks - elapsed;
        }

        if (osSemaphoreAcquire(server->rx_sem, remaining) != osOK)
        {
            break;
        }
    }

    return (int32_t)received;
}

static int32_t modbus_write(const uint8_t *buffer, uint16_t count, int32_t timeout_ms, void *arg)
{
    modbus_server_t *server = arg;
    if (server == &modbus_server_ch340)
    {
        return ch340_transmit(CH340_MODE_MODBUS, buffer, count) ? (int32_t)count : -1;
    }
    /* 动态调整串口超时时间, nanoMODBUS 传入字节超时，HAL 却限制整帧。8N1 每字节另计 10 位发送时间。 */
    const uint32_t baud = huart3.Init.BaudRate;
    if (baud == 0U)
    {
        return -1;
    }
    const uint32_t wire_ms = ((uint32_t)count * 10000U + baud - 1U) / baud;
    const uint32_t timeout = timeout_ms < 0 ? HAL_MAX_DELAY : (uint32_t)timeout_ms + wire_ms;
    return HAL_UART_Transmit(&huart3, buffer, count, timeout) == HAL_OK ? (int32_t)count : -1;
}

/* 单次请求必须完整落在同一个 Region 内。 */
static const modbus_region_t *find_request_region(uint16_t address, uint16_t quantity)
{
    const modbus_region_t *region = modbus_region_find(address);
    if (region == NULL || quantity > region->count - (address - region->start))
    {
        return NULL;
    }
    return region;
}

/* 模块返回 0 表示成功，1～4 为 Modbus 异常码，其余错误统一返回设备故障。 */
static nmbs_error region_result(modbus_server_t *server, int result)
{
    if (result == NMBS_ERROR_NONE)
    {
        return NMBS_ERROR_NONE;
    }

    /* 请求执行失败: FC 0x17 先写后读，读失败时也要取消写阶段注册的动作。 */
    server->post_action = NULL;
    return nmbs_error_is_exception(result) ? (nmbs_error)result : NMBS_EXCEPTION_SERVER_DEVICE_FAILURE;
}

/* FC 0x03: Read Holding Registers. */
static nmbs_error read_holding_registers(uint16_t address, uint16_t quantity,
                                         uint16_t *registers_out, uint8_t unit_id, void *arg)
{
    (void)unit_id;
    modbus_server_t *server = arg;
    const modbus_region_t *region = find_request_region(address, quantity);
    if (region == NULL || region->read == NULL)
    {
        return region_result(server, NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS);
    }

    int result = region->read(server, address - region->start, quantity, registers_out);
    return region_result(server, result);
}

/* FC 0x10: Write Multiple Registers. */
static nmbs_error write_multiple_registers(uint16_t address, uint16_t quantity,
                                           const uint16_t *registers, uint8_t unit_id, void *arg)
{
    (void)unit_id;
    modbus_server_t *server = arg;
    const modbus_region_t *region = find_request_region(address, quantity);
    if (region == NULL || region->write == NULL)
    {
        return region_result(server, NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS);
    }

    int result = region->write(server, address - region->start, quantity, registers);
    return region_result(server, result);
}

/* FC 0x06: Write Single Register. */
static nmbs_error write_single_register(uint16_t address, uint16_t value, uint8_t unit_id, void *arg)
{
    return write_multiple_registers(address, 1, &value, unit_id, arg);
}

static void modbus_poll_once(modbus_server_t *server)
{
    nmbs_error err = nmbs_server_poll(&server->modbus);
    /* 一次报文处理完成后, 执行post_action()回调 */
    modbus_post_action_t action = server->post_action;
    server->post_action = NULL;
    if (err == NMBS_ERROR_NONE && action != NULL)
    {
        action();
    }
}

static void modbus_task(void *argument)
{
    modbus_server_t *server = argument;
    server->rx_sem = osSemaphoreNew(1, 0, NULL);
    if (server->rx_sem == NULL)
    {
        LOG_E("Modbus RX semaphore creation failed");
        osThreadExit();
    }

    nmbs_platform_conf platform;
    nmbs_platform_conf_create(&platform);
    platform.transport = NMBS_TRANSPORT_RTU;
    platform.read = modbus_read;
    platform.write = modbus_write;
    platform.arg = server;

    nmbs_callbacks callbacks;
    nmbs_callbacks_create(&callbacks);
    callbacks.arg = server;
    callbacks.read_holding_registers = read_holding_registers;
    callbacks.write_single_register = write_single_register;
    callbacks.write_multiple_registers = write_multiple_registers;

    if (nmbs_server_create(&server->modbus, MODBUS_SLAVE_ADDRESS, &platform, &callbacks) != NMBS_ERROR_NONE ||
        !lwrb_init(&server->rx_rb, server->rx_buffer, sizeof(server->rx_buffer)) ||
        (server == &modbus_server_485 && !dev_conf_port_init(&server->rx_rb, server->rx_sem)))
    {
        LOG_E("Modbus server initialization failed");
        (void)osSemaphoreDelete(server->rx_sem);
        server->rx_sem = NULL;
        osThreadExit();
    }

    nmbs_set_read_timeout(&server->modbus, -1);
    nmbs_set_byte_timeout(&server->modbus, MODBUS_BYTE_TIMEOUT_MS);
    if (server == &modbus_server_ch340)
    {
        atomic_store(&ch340_ready, true);
    }

    for (;;)
    {
        modbus_poll_once(server);
    }
}

void modbus_server_init(void)
{
    static const osThreadAttr_t task_attr_485 = {
        .name = "modbus_485",
        .stack_size = 4*256U,
        .priority = osPriorityNormal,
    };

    static const osThreadAttr_t task_attr_ch340 = {
        .name = "modbus_ch340",
        .stack_size = 4*256U,
        .priority = osPriorityNormal,
    };

    modbus_map_init();

    if (osThreadNew(modbus_task, &modbus_server_485, &task_attr_485) == NULL)
    {
        LOG_E("Modbus 485 task creation failed");
    }

    if (osThreadNew(modbus_task, &modbus_server_ch340, &task_attr_ch340) == NULL)
    {
        LOG_E("Modbus CH340 task creation failed");
    }
}
