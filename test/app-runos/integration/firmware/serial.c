#include "serial.h"
#include "board/profile_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-hardware/chips/uart16550/uart16550_interface.h"

#define APP_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1 0x3f8u

static ibmpc_hardware_chips_uart16550_device *app_runos_test_integration_firmware_uart;
static lib_u64 app_runos_test_integration_firmware_last_tick;
static lib_bool app_runos_test_integration_firmware_pending;
static lib_u8 app_runos_test_integration_firmware_byte_sent;
static const char app_runos_test_integration_firmware_high_map[] = "MEM START\nE801=3C00/DEFF\nE820=DFFFF000\n";
static const char app_runos_test_integration_firmware_acpi_map[] = "MEM START\nE801=3C00/3EFF\nE820=3FFFF000\n";
static const char *app_runos_test_integration_firmware_expected;
static const char app_runos_test_integration_firmware_legacy_map[] = "MEM START\nE801=3C00/7F00\nE820=80000000\n";
static lib_size app_runos_test_integration_firmware_received;

static void app_runos_test_integration_firmware_advance_serial(lib_u64 tick)
{
    ibmpc_hardware_chips_uart16550_advance(app_runos_test_integration_firmware_uart, tick - app_runos_test_integration_firmware_last_tick);
    app_runos_test_integration_firmware_last_tick = tick;
}

static lib_status app_runos_test_integration_firmware_serial_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)owner;
    app_runos_test_integration_firmware_advance_serial(tick);
    *value = ibmpc_hardware_chips_uart16550_read(app_runos_test_integration_firmware_uart, (lib_u8)(port - APP_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1));
    /* The diagnostic polls TEMT after every byte. Observe its LSR read
     * without an extra, potentially destructive status read. */
    if (app_runos_test_integration_firmware_pending && port == APP_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1 + 5u && (*value & 0x40u)) {
        app_runos_test_integration_firmware_pending = LIB_FALSE;
        if (app_runos_test_integration_firmware_received == sizeof(app_runos_test_integration_firmware_legacy_map) - 1u || app_runos_test_integration_firmware_byte_sent != (lib_u8)app_runos_test_integration_firmware_expected[app_runos_test_integration_firmware_received])
            return LIB_STATUS_IO_ERROR;
        ++app_runos_test_integration_firmware_received;
        lib_c_printf("%c", (int)app_runos_test_integration_firmware_byte_sent);
        if (app_runos_test_integration_firmware_byte_sent == '\n') lib_c_fflush(lib_c_stdout);
    }
    return LIB_STATUS_OK;
}

static lib_status app_runos_test_integration_firmware_serial_write(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    lib_u64 tick;
    lib_status status = x86_core_base_machine_get_callback_ticks(owner, &tick);
    if (status != LIB_STATUS_OK) return status;
    if (width != 1u) return LIB_STATUS_UNSUPPORTED;
    app_runos_test_integration_firmware_advance_serial(tick);
    /* Offset zero selects the divisor under DLAB. Loopback stays internal. */
    if (port == APP_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1 && !(ibmpc_hardware_chips_uart16550_read(app_runos_test_integration_firmware_uart, 3u) & 0x80u) &&
        !(ibmpc_hardware_chips_uart16550_read(app_runos_test_integration_firmware_uart, 4u) & 0x10u)) {
        if (app_runos_test_integration_firmware_pending) return LIB_STATUS_UNSUPPORTED;
        app_runos_test_integration_firmware_byte_sent = (lib_u8)value;
        app_runos_test_integration_firmware_pending = LIB_TRUE;
    }
    ibmpc_hardware_chips_uart16550_write(app_runos_test_integration_firmware_uart, (lib_u8)(port - APP_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1), (lib_u8)value);
    return LIB_STATUS_OK;
}

lib_status app_runos_test_integration_firmware_serial_install(x86_core_base_machine_context *core)
{
    static const x86_core_base_machine_port_provider ports = {app_runos_test_integration_firmware_serial_read, app_runos_test_integration_firmware_serial_write};
    lib_status status = ibmpc_hardware_chips_uart16550_create(
        (lib_u32)app_runos_board_profile.time_axis.ticks_per_second, 1843200u, &app_runos_test_integration_firmware_uart);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_port_provider(core, APP_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1, APP_RUNOS_TEST_INTEGRATION_FIRMWARE_COM1 + 7u, &ports, core);
    if (status != LIB_STATUS_OK) app_runos_test_integration_firmware_serial_destroy();
    return status;
}

void app_runos_test_integration_firmware_serial_reset(lib_bool acpi, lib_bool high)
{
    app_runos_test_integration_firmware_expected = high ? app_runos_test_integration_firmware_high_map :
        acpi ? app_runos_test_integration_firmware_acpi_map : app_runos_test_integration_firmware_legacy_map;
    ibmpc_hardware_chips_uart16550_reset(app_runos_test_integration_firmware_uart);
    app_runos_test_integration_firmware_last_tick = 0u;
    app_runos_test_integration_firmware_received = 0u;
    app_runos_test_integration_firmware_pending = LIB_FALSE;
}

lib_bool app_runos_test_integration_firmware_serial_complete(void)
{
    return !app_runos_test_integration_firmware_pending && app_runos_test_integration_firmware_received == sizeof(app_runos_test_integration_firmware_legacy_map) - 1u;
}

void app_runos_test_integration_firmware_serial_destroy(void)
{
    ibmpc_hardware_chips_uart16550_destroy(app_runos_test_integration_firmware_uart);
    app_runos_test_integration_firmware_uart = LIB_NULL;
}
