#include "serial.h"
#include "board/profile_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-hardware/chips/uart16550/uart16550_interface.h"

#define DLL_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1 0x3f8u

static ibmpc_hardware_chips_uart16550_device *dll_runos_test_integration_firmware_uart;
static lib_u64 dll_runos_test_integration_firmware_last_tick;
static lib_bool dll_runos_test_integration_firmware_pending;
static lib_u8 dll_runos_test_integration_firmware_byte_sent;
static const char dll_runos_test_integration_firmware_high_map[] = "MEM START\nE801=3C00/DEFF\nE820=DFFFF000\n";
static const char dll_runos_test_integration_firmware_acpi_map[] = "MEM START\nE801=3C00/3EFF\nE820=3FFFF000\n";
static const char *dll_runos_test_integration_firmware_expected;
static const char dll_runos_test_integration_firmware_legacy_map[] = "MEM START\nE801=3C00/7F00\nE820=80000000\n";
static lib_size dll_runos_test_integration_firmware_received;

static void dll_runos_test_integration_firmware_advance_serial(lib_u64 tick)
{
    ibmpc_hardware_chips_uart16550_advance(dll_runos_test_integration_firmware_uart, tick - dll_runos_test_integration_firmware_last_tick);
    dll_runos_test_integration_firmware_last_tick = tick;
}

static lib_status dll_runos_test_integration_firmware_serial_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)owner;
    dll_runos_test_integration_firmware_advance_serial(tick);
    *value = ibmpc_hardware_chips_uart16550_read(dll_runos_test_integration_firmware_uart, (lib_u8)(port - DLL_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1));
    /* The diagnostic polls TEMT after every byte. Observe its LSR read
     * without an extra, potentially destructive status read. */
    if (dll_runos_test_integration_firmware_pending && port == DLL_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1 + 5u && (*value & 0x40u)) {
        dll_runos_test_integration_firmware_pending = LIB_FALSE;
        if (dll_runos_test_integration_firmware_received == sizeof(dll_runos_test_integration_firmware_legacy_map) - 1u || dll_runos_test_integration_firmware_byte_sent != (lib_u8)dll_runos_test_integration_firmware_expected[dll_runos_test_integration_firmware_received])
            return LIB_STATUS_IO_ERROR;
        ++dll_runos_test_integration_firmware_received;
        lib_c_printf("%c", (int)dll_runos_test_integration_firmware_byte_sent);
        if (dll_runos_test_integration_firmware_byte_sent == '\n') lib_c_fflush(lib_c_stdout);
    }
    return LIB_STATUS_OK;
}

static lib_status dll_runos_test_integration_firmware_serial_write(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    lib_u64 tick;
    lib_status status = x86_core_base_machine_get_callback_ticks(owner, &tick);
    if (status != LIB_STATUS_OK) return status;
    if (width != 1u) return LIB_STATUS_UNSUPPORTED;
    dll_runos_test_integration_firmware_advance_serial(tick);
    /* Offset zero selects the divisor under DLAB. Loopback stays internal. */
    if (port == DLL_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1 && !(ibmpc_hardware_chips_uart16550_read(dll_runos_test_integration_firmware_uart, 3u) & 0x80u) &&
        !(ibmpc_hardware_chips_uart16550_read(dll_runos_test_integration_firmware_uart, 4u) & 0x10u)) {
        if (dll_runos_test_integration_firmware_pending) return LIB_STATUS_UNSUPPORTED;
        dll_runos_test_integration_firmware_byte_sent = (lib_u8)value;
        dll_runos_test_integration_firmware_pending = LIB_TRUE;
    }
    ibmpc_hardware_chips_uart16550_write(dll_runos_test_integration_firmware_uart, (lib_u8)(port - DLL_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1), (lib_u8)value);
    return LIB_STATUS_OK;
}

lib_status dll_runos_test_integration_firmware_serial_install(x86_core_base_machine_context *core)
{
    static const x86_core_base_machine_port_provider ports = {dll_runos_test_integration_firmware_serial_read, dll_runos_test_integration_firmware_serial_write};
    lib_status status = ibmpc_hardware_chips_uart16550_create(
        (lib_u32)dll_runos_board_profile.time_axis.ticks_per_second, 1843200u, &dll_runos_test_integration_firmware_uart);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_port_provider(core, DLL_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1, DLL_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1 + 7u, &ports, core);
    if (status != LIB_STATUS_OK) dll_runos_test_integration_firmware_serial_destroy();
    return status;
}

void dll_runos_test_integration_firmware_serial_reset(lib_bool acpi, lib_bool high)
{
    dll_runos_test_integration_firmware_expected = high ? dll_runos_test_integration_firmware_high_map :
        acpi ? dll_runos_test_integration_firmware_acpi_map : dll_runos_test_integration_firmware_legacy_map;
    ibmpc_hardware_chips_uart16550_reset(dll_runos_test_integration_firmware_uart);
    dll_runos_test_integration_firmware_last_tick = 0u;
    dll_runos_test_integration_firmware_received = 0u;
    dll_runos_test_integration_firmware_pending = LIB_FALSE;
}

lib_bool dll_runos_test_integration_firmware_serial_complete(void)
{
    return !dll_runos_test_integration_firmware_pending && dll_runos_test_integration_firmware_received == sizeof(dll_runos_test_integration_firmware_legacy_map) - 1u;
}

void dll_runos_test_integration_firmware_serial_destroy(void)
{
    ibmpc_hardware_chips_uart16550_destroy(dll_runos_test_integration_firmware_uart);
    dll_runos_test_integration_firmware_uart = LIB_NULL;
}
