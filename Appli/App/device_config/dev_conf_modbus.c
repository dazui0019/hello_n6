#include "dev_conf_modbus.h"

#include "dev_conf_port.h"
#include "log.h"
#include "nanomodbus.h"
#include "usart.h"

#define MODBUS_SLAVE_ADDRESS  1U
#define MODBUS_REGISTER_COUNT 4U
#define MODBUS_BYTE_TIMEOUT_MS 20

LOG_MODULE_REGISTER(dev_conf_modbus);

static nmbs_t modbus;
static lwrb_t rx_rb;
static uint8_t rx_buffer[RX_RB_SIZE];
static uint16_t holding_registers[MODBUS_REGISTER_COUNT] = {100U, 200U, 300U, 400U};

static int32_t modbus_read(uint8_t *buffer, uint16_t count, int32_t timeout_ms, void *arg)
{
    osSemaphoreId_t rx_sem = arg;
    const uint32_t start = osKernelGetTickCount();
    const uint32_t timeout_ticks = timeout_ms > 0
        ? (uint32_t)(((uint64_t)timeout_ms * osKernelGetTickFreq() + 999U) / 1000U)
        : 0U;
    size_t received = 0;

    while (received < count)
    {
        received += lwrb_read(&rx_rb, buffer + received, count - received);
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

        if (osSemaphoreAcquire(rx_sem, remaining) != osOK)
        {
            break;
        }
    }

    return (int32_t)received;
}

static int32_t modbus_write(const uint8_t *buffer, uint16_t count, int32_t timeout_ms, void *arg)
{
    (void)arg;
    const uint32_t timeout = timeout_ms < 0 ? HAL_MAX_DELAY : (uint32_t)timeout_ms;

    return HAL_UART_Transmit(&huart3, buffer, count, timeout) == HAL_OK ? (int32_t)count : -1;
}

/* FC 0x03: Read Holding Registers. */
static nmbs_error read_holding_registers(uint16_t address, uint16_t quantity,
                                         uint16_t *registers_out, uint8_t unit_id, void *arg)
{
    (void)unit_id;
    (void)arg;
    if (address >= MODBUS_REGISTER_COUNT || quantity > MODBUS_REGISTER_COUNT - address)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }

    for (uint16_t i = 0; i < quantity; ++i)
    {
        registers_out[i] = holding_registers[address + i];
    }
    return NMBS_ERROR_NONE;
}

/* FC 0x06: Write Single Register. */
static nmbs_error write_single_register(uint16_t address, uint16_t value, uint8_t unit_id, void *arg)
{
    (void)unit_id;
    (void)arg;
    if (address >= MODBUS_REGISTER_COUNT)
    {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }

    holding_registers[address] = value;
    return NMBS_ERROR_NONE;
}

static void modbus_task(void *argument)
{
    (void)argument;
    osSemaphoreId_t rx_sem = osSemaphoreNew(1, 0, NULL);
    if (rx_sem == NULL)
    {
        LOG_E("Modbus RX semaphore creation failed");
        osThreadExit();
    }

    nmbs_platform_conf platform;
    nmbs_platform_conf_create(&platform);
    platform.transport = NMBS_TRANSPORT_RTU;
    platform.read = modbus_read;
    platform.write = modbus_write;
    platform.arg = rx_sem;

    nmbs_callbacks callbacks;
    nmbs_callbacks_create(&callbacks);
    callbacks.read_holding_registers = read_holding_registers;
    callbacks.write_single_register = write_single_register;

    if (nmbs_server_create(&modbus, MODBUS_SLAVE_ADDRESS, &platform, &callbacks) != NMBS_ERROR_NONE ||
        !lwrb_init(&rx_rb, rx_buffer, sizeof(rx_buffer)) ||
        !dev_conf_port_init(&rx_rb, rx_sem))
    {
        LOG_E("Modbus server initialization failed");
        (void)osSemaphoreDelete(rx_sem);
        osThreadExit();
    }

    nmbs_set_read_timeout(&modbus, -1);
    nmbs_set_byte_timeout(&modbus, MODBUS_BYTE_TIMEOUT_MS);

    for (;;)
    {
        (void)nmbs_server_poll(&modbus);
    }
}

void dev_conf_modbus_init(void)
{
    static const osThreadAttr_t task_attributes = {
        .name = "devConfModbus",
        .stack_size = 4*256U,
        .priority = osPriorityNormal,
    };

    if (osThreadNew(modbus_task, NULL, &task_attributes) == NULL)
    {
        LOG_E("Modbus task creation failed");
    }
}
