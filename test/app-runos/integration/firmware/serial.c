#include "serial.h"
#include "board/profile_interface.h"
#include "lib/types/file_interface.h"
#include "nxvm-hardware/chips/uart16550/uart16550_interface.h"

#define COM1 0x3f8u

static nxvm_hardware_chips_uart16550_device *uart;
static lib_u64 last_tick;
static lib_bool pending;
static lib_u8 byte_sent;
static const char acpi_map[] = "MEM START\nE801=3C00/3EFF\nE820=3FFFF000\n";
static const char *expected;
static const char legacy_map[] = "MEM START\nE801=3C00/3F00\nE820=40000000\n";
static lib_size received;

static void advance_serial(lib_u64 tick)
{
    nxvm_hardware_chips_uart16550_advance(uart, tick - last_tick);
    last_tick = tick;
}

static lib_status serial_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)owner;
    advance_serial(tick);
    *value = nxvm_hardware_chips_uart16550_read(uart, (lib_u8)(port - COM1));
    /* The diagnostic polls TEMT after every byte. Observe its LSR read
     * without an extra, potentially destructive status read. */
    if (pending && port == COM1 + 5u && (*value & 0x40u)) {
        pending = LIB_FALSE;
        if (received == sizeof(legacy_map) - 1u || byte_sent != (lib_u8)expected[received])
            return LIB_STATUS_IO_ERROR;
        ++received;
        lib_c_printf("%c", (int)byte_sent);
        if (byte_sent == '\n') lib_c_fflush(lib_c_stdout);
    }
    return LIB_STATUS_OK;
}

static lib_status serial_write(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    lib_u64 tick;
    lib_status status = x86_core_base_machine_get_callback_ticks(owner, &tick);
    if (status != LIB_STATUS_OK) return status;
    if (width != 1u) return LIB_STATUS_UNSUPPORTED;
    advance_serial(tick);
    /* Offset zero selects the divisor under DLAB. Loopback stays internal. */
    if (port == COM1 && !(nxvm_hardware_chips_uart16550_read(uart, 3u) & 0x80u) &&
        !(nxvm_hardware_chips_uart16550_read(uart, 4u) & 0x10u)) {
        if (pending) return LIB_STATUS_UNSUPPORTED;
        byte_sent = (lib_u8)value;
        pending = LIB_TRUE;
    }
    nxvm_hardware_chips_uart16550_write(uart, (lib_u8)(port - COM1), (lib_u8)value);
    return LIB_STATUS_OK;
}

lib_status runos_serial_install(x86_core_base_machine_context *core)
{
    static const x86_core_base_machine_port_provider ports = {serial_read, serial_write};
    lib_status status = nxvm_hardware_chips_uart16550_create(
        (lib_u32)runos_profile.time_axis.ticks_per_second, 1843200u, &uart);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_port_provider(core, COM1, COM1 + 7u, &ports, core);
    if (status != LIB_STATUS_OK) runos_serial_destroy();
    return status;
}

void runos_serial_reset(lib_bool acpi)
{
    expected = acpi ? acpi_map : legacy_map;
    nxvm_hardware_chips_uart16550_reset(uart);
    last_tick = 0u;
    received = 0u;
    pending = LIB_FALSE;
}

lib_bool runos_serial_complete(void)
{
    return !pending && received == sizeof(legacy_map) - 1u;
}

void runos_serial_destroy(void)
{
    nxvm_hardware_chips_uart16550_destroy(uart);
    uart = LIB_NULL;
}
