#include "app-mypc110/pc110_uart.h"
#include "app-mypc110/pc110_clock_interface.h"

#define APP_MYPC110_UART_BASE 0x03f8u
#define APP_MYPC110_UART_INPUT_CLOCK_HZ 1843200u

static void app_mypc110_uart_refresh_irq(app_mypc110_uart *uart)
{
    if (uart->irq == LIB_NULL) return;
    if (nxvm_hardware_chips_uart16550_irq(uart->chip) && nxvm_hardware_chips_uart16550_out2(uart->chip))
        nxvm_hardware_board_base_pic_irq_source_assert(uart->irq);
    else nxvm_hardware_board_base_pic_irq_source_deassert(uart->irq);
}

static lib_status app_mypc110_uart_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    app_mypc110_uart *uart = owner;
    (void)tick;
    if (uart == LIB_NULL || uart->chip == LIB_NULL || out_value == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_value = nxvm_hardware_chips_uart16550_read(uart->chip, (lib_u8)(port - APP_MYPC110_UART_BASE));
    app_mypc110_uart_refresh_irq(uart);
    return LIB_STATUS_OK;
}

static lib_status app_mypc110_uart_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    app_mypc110_uart *uart = owner;
    (void)access_bytes;
    if (uart == LIB_NULL || uart->chip == LIB_NULL || value > 0xffu)
        return LIB_STATUS_INVALID_ARGUMENT;
    nxvm_hardware_chips_uart16550_write(uart->chip, (lib_u8)(port - APP_MYPC110_UART_BASE), (lib_u8)value);
    app_mypc110_uart_refresh_irq(uart);
    return LIB_STATUS_OK;
}

lib_status app_mypc110_uart_create(app_mypc110_uart *uart)
{
    if (uart == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return nxvm_hardware_chips_uart16550_create(APP_MYPC110_CPU_CLOCK_HZ,
        APP_MYPC110_UART_INPUT_CLOCK_HZ, &uart->chip);
}

void app_mypc110_uart_destroy(app_mypc110_uart *uart)
{
    if (uart == LIB_NULL) return;
    nxvm_hardware_chips_uart16550_destroy(uart->chip);
    uart->chip = LIB_NULL;
}

lib_status app_mypc110_uart_bind_irq(app_mypc110_uart *uart,
    nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave)
{
    if (uart == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return nxvm_hardware_board_base_pic_irq_source_bind(&uart->irq, master, slave, 4u);
}

lib_status app_mypc110_uart_install_routes(x86_core_base_machine_context *machine, app_mypc110_uart *uart)
{
    x86_core_base_machine_port_route routes[8];
    if (machine == LIB_NULL || uart == LIB_NULL || uart->chip == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_u8 i = 0u; i < 8u; ++i)
        routes[i] = (x86_core_base_machine_port_route){(lib_u16)(APP_MYPC110_UART_BASE + i),
            app_mypc110_uart_read, app_mypc110_uart_write, uart, LIB_FALSE, 0u};
    return x86_core_base_machine_install_port_routes(machine, routes, 8u);
}

void app_mypc110_uart_reset(app_mypc110_uart *uart)
{
    if (uart == LIB_NULL) return;
    nxvm_hardware_chips_uart16550_reset(uart->chip);
    app_mypc110_uart_refresh_irq(uart);
}

void app_mypc110_uart_advance(app_mypc110_uart *uart, lib_u64 ticks)
{
    if (uart == LIB_NULL) return;
    nxvm_hardware_chips_uart16550_advance(uart->chip, ticks);
    app_mypc110_uart_refresh_irq(uart);
}
