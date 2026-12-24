#include "kbc_fixture_interface.h"
#include "controller_fixture_interface.h"

static lib_bool nxvm_hardware_test_board_at_reject_kbc_routes;

static lib_status nxvm_hardware_test_board_at_kbc_route_install(x86_core_base_machine_context *machine,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    return nxvm_hardware_test_board_at_reject_kbc_routes ? LIB_STATUS_NO_MEMORY :
        x86_core_base_machine_install_port_routes(machine, routes, count);
}

#define x86_core_base_machine_install_port_routes nxvm_hardware_test_board_at_kbc_route_install
#include "nxvm-hardware/board-at/kbc.c"
#undef x86_core_base_machine_install_port_routes

static lib_status nxvm_hardware_test_board_at_admit_byte(nxvm_hardware_chips_keyboard_device *keyboard, lib_u8 byte)
{
    lib_u8 output;
    lib_size count;
    return nxvm_hardware_chips_keyboard_admit(keyboard, &byte, 1u, &output, 1u, &count);
}

lib_bool nxvm_hardware_test_board_at_kbc_has_repeat(const nxvm_hardware_board_at_kbc *kbc)
{
    return nxvm_hardware_chips_keyboard_get_signals(kbc->connect.keyboard).repeat_bytes != 0u;
}

static lib_status nxvm_hardware_test_board_at_keyboard_repeat_byte(void *context, const lib_u8 *bytes, lib_size count)
{
    if (count != 1u) return LIB_STATUS_INVALID_ARGUMENT;
    *(lib_u8 *)context = bytes[0];
    return LIB_STATUS_OK;
}

lib_bool nxvm_hardware_test_board_at_kbc_cadence_is(nxvm_hardware_board_at_kbc *kbc, lib_u64 initial, lib_u64 interval)
{
    nxvm_hardware_chips_keyboard_device *keyboard = kbc->connect.keyboard;
    nxvm_hardware_chips_keyboard_signals signals;
    lib_u8 byte = 0u;
    lib_bool failed = nxvm_hardware_test_board_at_admit_byte(keyboard, 0x1cu) != LIB_STATUS_OK;
    signals = nxvm_hardware_chips_keyboard_get_signals(keyboard);
    failed |= signals.repeat_bytes == 0u || signals.repeat_ticks != initial;
    failed |= !nxvm_hardware_chips_keyboard_advance(keyboard, initial, nxvm_hardware_test_board_at_keyboard_repeat_byte, &byte) || byte != 0x1cu;
    signals = nxvm_hardware_chips_keyboard_get_signals(keyboard);
    failed |= signals.repeat_bytes == 0u || signals.repeat_ticks != interval;
    failed |= nxvm_hardware_test_board_at_admit_byte(keyboard, 0xf0u) != LIB_STATUS_OK;
    failed |= nxvm_hardware_test_board_at_admit_byte(keyboard, 0x1cu) != LIB_STATUS_OK;
    return !failed;
}

lib_bool nxvm_hardware_test_board_at_kbc_repeat_byte(nxvm_hardware_board_at_kbc *kbc, lib_u8 *byte)
{
    return nxvm_hardware_chips_keyboard_advance(kbc->connect.keyboard, 1u, nxvm_hardware_test_board_at_keyboard_repeat_byte, byte);
}

nxvm_hardware_chips_keyboard_signals nxvm_hardware_test_board_at_kbc_signals(const nxvm_hardware_board_at_kbc *kbc)
{
    return nxvm_hardware_chips_keyboard_get_signals(kbc->connect.keyboard);
}

void nxvm_hardware_test_board_at_kbc_without_aux(nxvm_hardware_board_at_kbc *kbc)
{
    nxvm_hardware_chips_kbc8042_set_aux_present(kbc->chip, LIB_FALSE);
}

void nxvm_hardware_test_board_at_kbc_set_test_inputs(nxvm_hardware_board_at_kbc *kbc, lib_u8 inputs)
{
    nxvm_hardware_chips_kbc8042_set_test_inputs(kbc->chip, inputs);
}

static lib_bool nxvm_hardware_test_board_at_kbc_unpublished(const nxvm_hardware_board_at_kbc *kbc)
{
    return kbc->connect.aux_device == LIB_NULL &&
        kbc->connect.keyboard == LIB_NULL && kbc->chip == LIB_NULL;
}

lib_bool nxvm_hardware_test_board_at_kbc_bat_ready(const nxvm_hardware_board_at_kbc *kbc)
{
    return nxvm_hardware_chips_keyboard_get_signals(kbc->connect.keyboard).bat_ready;
}

static lib_status nxvm_hardware_test_board_at_kbc_existing_write(void *owner, lib_u16 address,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    (void)address;
    (void)value;
    *(lib_u8 *)owner = 0x5au;
    return LIB_STATUS_OK;
}

lib_bool nxvm_hardware_test_board_at_kbc_construction_rollback(void)
{
    nxvm_hardware_board_at_kbc kbc = {0};
    x86_core_base_machine_context *machine = nxvm_hardware_test_board_at_kbc_create_executor();
    lib_bool failed;

    nxvm_hardware_test_board_at_reject_kbc_routes = LIB_TRUE;
    failed = nxvm_hardware_board_at_kbc_initialize(&kbc, machine) != LIB_STATUS_NO_MEMORY ||
        !nxvm_hardware_test_board_at_kbc_unpublished(&kbc);
    nxvm_hardware_test_board_at_reject_kbc_routes = LIB_FALSE;
    failed |= nxvm_hardware_board_at_kbc_initialize(&kbc, machine) != LIB_STATUS_OK;
    if (!failed) {
        nxvm_hardware_test_board_at_kbc_port_write(machine, 0x64u, 0xaau);
        failed |= nxvm_hardware_test_board_at_kbc_port_read(machine, 0x60u) != 0x55u;
    }
    failed |= x86_core_base_machine_remove_port_routes(machine, &kbc) != LIB_STATUS_OK;
    nxvm_hardware_board_at_kbc_finalize(&kbc);
    nxvm_hardware_board_at_kbc_finalize(&kbc);
    failed |= x86_core_base_machine_bus_read(machine, 0x60u, &(lib_u32){0u}) !=
        LIB_STATUS_UNSUPPORTED;
    x86_core_base_machine_destroy(machine);
    machine = nxvm_hardware_test_board_at_kbc_create_executor();
    {
        lib_u8 marker = 0u;
        const x86_core_base_machine_port_provider provider = {LIB_NULL, nxvm_hardware_test_board_at_kbc_existing_write};

        failed |= x86_core_base_machine_install_port_provider(machine, 0x64u, 0x64u,
            &provider, &marker) != LIB_STATUS_OK ||
            nxvm_hardware_board_at_kbc_initialize(&kbc, machine) != LIB_STATUS_INVALID_STATE ||
            !nxvm_hardware_test_board_at_kbc_unpublished(&kbc) ||
            nxvm_hardware_board_at_kbc_initialize(&kbc, machine) != LIB_STATUS_INVALID_STATE ||
            !nxvm_hardware_test_board_at_kbc_unpublished(&kbc) ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_read(machine, 0x60u, &(lib_u32){0u}) != LIB_STATUS_UNSUPPORTED ||
            x86_core_base_machine_bus_write(machine, 0x60u, 0u) != LIB_STATUS_UNSUPPORTED ||
            x86_core_base_machine_bus_read(machine, 0x64u, &(lib_u32){0u}) != LIB_STATUS_UNSUPPORTED ||
            x86_core_base_machine_bus_write(machine, 0x64u, 0u) != LIB_STATUS_OK || marker != 0x5au;
        nxvm_hardware_board_at_kbc_finalize(&kbc);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}
