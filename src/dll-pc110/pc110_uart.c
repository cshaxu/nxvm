#include "dll-pc110/pc110_uart.h"
#include "dll-pc110/pc110_clock_interface.h"

#define DLL_PC110_UART_BASE 0x03f8u
#define DLL_PC110_UART_INPUT_CLOCK_HZ 1843200u

static void dll_pc110_uart_refresh_irq(dll_pc110_uart *uart)
{
    if (uart->irq == LIB_NULL) return;
    if (ibmpc_hardware_chips_uart16550_irq(uart->chip) && ibmpc_hardware_chips_uart16550_out2(uart->chip))
        ibmpc_hardware_board_base_pic_irq_source_assert(uart->irq);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(uart->irq);
}

static lib_status dll_pc110_uart_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    dll_pc110_uart *uart = owner;
    (void)tick;
    if (uart == LIB_NULL || uart->chip == LIB_NULL || out_value == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_value = ibmpc_hardware_chips_uart16550_read(uart->chip, (lib_u8)(port - DLL_PC110_UART_BASE));
    dll_pc110_uart_refresh_irq(uart);
    return LIB_STATUS_OK;
}

static lib_status dll_pc110_uart_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    dll_pc110_uart *uart = owner;
    (void)access_bytes;
    if (uart == LIB_NULL || uart->chip == LIB_NULL || value > 0xffu)
        return LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_chips_uart16550_write(uart->chip, (lib_u8)(port - DLL_PC110_UART_BASE), (lib_u8)value);
    dll_pc110_uart_refresh_irq(uart);
    return LIB_STATUS_OK;
}

lib_status dll_pc110_uart_create(dll_pc110_uart *uart)
{
    if (uart == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_hardware_chips_uart16550_create(DLL_PC110_CPU_CLOCK_HZ,
        DLL_PC110_UART_INPUT_CLOCK_HZ, &uart->chip);
}

void dll_pc110_uart_destroy(dll_pc110_uart *uart)
{
    if (uart == LIB_NULL) return;
    ibmpc_hardware_chips_uart16550_destroy(uart->chip);
    uart->chip = LIB_NULL;
}

lib_status dll_pc110_uart_bind_irq(dll_pc110_uart *uart,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave)
{
    if (uart == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_hardware_board_base_pic_irq_source_bind(&uart->irq, master, slave, 4u);
}

lib_status dll_pc110_uart_install_routes(x86_core_base_machine_context *machine, dll_pc110_uart *uart)
{
    x86_core_base_machine_port_route routes[8];
    if (machine == LIB_NULL || uart == LIB_NULL || uart->chip == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_u8 i = 0u; i < 8u; ++i)
        routes[i] = (x86_core_base_machine_port_route){(lib_u16)(DLL_PC110_UART_BASE + i),
            dll_pc110_uart_read, dll_pc110_uart_write, uart, LIB_FALSE, 0u};
    return x86_core_base_machine_install_port_routes(machine, routes, 8u);
}

void dll_pc110_uart_reset(dll_pc110_uart *uart)
{
    if (uart == LIB_NULL) return;
    ibmpc_hardware_chips_uart16550_reset(uart->chip);
    dll_pc110_uart_refresh_irq(uart);
}

void dll_pc110_uart_advance(dll_pc110_uart *uart, lib_u64 ticks)
{
    if (uart == LIB_NULL) return;
    ibmpc_hardware_chips_uart16550_advance(uart->chip, ticks);
    dll_pc110_uart_refresh_irq(uart);
}
