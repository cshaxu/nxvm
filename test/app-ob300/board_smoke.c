#include "app-ob300/ob300_board_interface.h"
#include "app-ob300/ob300_card.h"
#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "card_fixture_interface.h"

static void app_ob300_test_write_port(x86_core_base_machine_context *core, lib_u16 port, lib_u8 value)
{
    lib_test_assert(x86_core_base_machine_bus_write(core, port, value) == LIB_STATUS_OK);
}

static void app_ob300_test_write_indexed(x86_core_base_machine_context *core, lib_u16 port, lib_u16 data_port,
    lib_u8 index, lib_u8 value)
{
    app_ob300_test_write_port(core, port, index);
    app_ob300_test_write_port(core, data_port, value);
}

static void app_ob300_test_expect_port(x86_core_base_machine_context *core, lib_u16 port, lib_u8 expected)
{
    lib_u32 value;

    lib_test_assert(x86_core_base_machine_bus_read(core, port, &value) == LIB_STATUS_OK);
    if ((lib_u8)value != expected)
        lib_c_fprintf(lib_c_stderr, "port %04x: expected %02x, received %02x\n",
            (lib_u32)port, (lib_u32)expected, value);
    lib_test_assert((lib_u8)value == expected);
}

static void app_ob300_test_chipset(x86_core_base_machine_context *core, app_ob300_board *profile)
{
    lib_u32 value;

    app_ob300_test_expect_port(core, 0xb4u, 128u);
    app_ob300_test_expect_port(core, 0xb6u, 180u);
    app_ob300_test_write_port(core, 0xecu, 0x18u);
    app_ob300_test_expect_port(core, 0xecu, 0u);
    app_ob300_test_expect_port(core, 0xedu, 0x6au);
    app_ob300_test_write_port(core, 0xfbu, 0x39u);
    app_ob300_test_write_port(core, 0xecu, 0x13u);
    app_ob300_test_expect_port(core, 0xedu, 0x05u);
    app_ob300_test_write_port(core, 0xedu, 0x83u);
    app_ob300_test_expect_port(core, 0xedu, 0x85u);
    app_ob300_test_write_port(core, 0xedu, 0x01u);
    app_ob300_test_expect_port(core, 0xedu, 0x05u);
    app_ob300_test_write_port(core, 0xecu, 0x18u);
    app_ob300_test_expect_port(core, 0xedu, 0x20u);
    app_ob300_test_write_port(core, 0xedu, 0x2fu);
    app_ob300_test_expect_port(core, 0xedu, 0x27u);
    app_ob300_test_write_port(core, 0xf9u, 0xa4u);
    app_ob300_test_write_port(core, 0xedu, 0u);
    app_ob300_test_expect_port(core, 0xedu, 0x27u);
    app_ob300_test_write_port(core, 0xfbu, 0u);
    app_ob300_test_write_port(core, 0xedu, 0x37u);
    app_ob300_test_write_port(core, 0xedu, 0x20u);
    app_ob300_test_expect_port(core, 0xedu, 0x37u);
    /* Holes inside the latch bank and the first index past it must stay unmapped. */
    const lib_u8 holes[] = {0x01u, 0x04u, 0x1du, 0x49u, 0xffu};
    for (lib_size i = 0u; i < sizeof(holes); ++i) {
        app_ob300_test_write_port(core, 0xecu, holes[i]);
        lib_test_assert(x86_core_base_machine_bus_read(core, 0xedu, &value) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(x86_core_base_machine_bus_write(core, 0xedu, 0u) == LIB_STATUS_UNSUPPORTED);
    }
    app_ob300_test_write_port(core, 0xecu, 0x07u);
    app_ob300_test_expect_port(core, 0xedu, 0x10u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x48u, 0xffu);
    app_ob300_test_expect_port(core, 0xedu, 0xffu);
    lib_test_assert(x86_core_base_machine_bus_read(core, 0x3d8u, &value) == LIB_STATUS_UNSUPPORTED);

    app_ob300_test_write_port(core, 0xecu, 0x03u);
    app_ob300_test_expect_port(core, 0xedu, 0x03u);
    app_ob300_test_write_port(core, 0xedu, 0x13u);
    app_ob300_test_expect_port(core, 0xedu, 0x13u);

    app_ob300_test_write_port(core, 0xecu, 0x33u);
    app_ob300_test_expect_port(core, 0xedu, 0x08u);
    app_ob300_test_write_port(core, 0xedu, 0x20u);
    app_ob300_test_expect_port(core, 0xedu, 0x28u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x35u, 0x18u);
    app_ob300_test_expect_port(core, 0xedu, 0u);
    app_ob300_test_write_port(core, 0xecu, 0x3eu);
    app_ob300_test_expect_port(core, 0xedu, 0u);
    app_ob300_test_write_port(core, 0xedu, 0u);
    app_ob300_test_expect_port(core, 0xedu, 0u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x3fu, 0x04u);
    app_ob300_test_expect_port(core, 0xedu, 0x04u);

    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x3au, 0xfeu);
    app_ob300_test_expect_port(core, 0xedu, 0xfeu);
    app_ob300_test_write_port(core, 0xecu, 0x3bu);
    app_ob300_test_expect_port(core, 0xedu, 0xffu);

    lib_test_assert(app_ob300_board_set_matrix_key(profile, 0u, 4u, LIB_TRUE) == LIB_STATUS_OK);
    app_ob300_test_expect_port(core, 0xedu, 0xefu);
    app_ob300_test_write_port(core, 0xedu, 0u);
    app_ob300_test_expect_port(core, 0xedu, 0xefu);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x3cu, 0u);
    app_ob300_test_expect_port(core, 0xedu, 0xffu);
    lib_test_assert(app_ob300_board_set_matrix_key(profile, 0u, 4u, LIB_FALSE) == LIB_STATUS_OK);
    app_ob300_test_write_port(core, 0xecu, 0x3bu);
    app_ob300_test_expect_port(core, 0xedu, 0xffu);

    app_ob300_test_write_port(core, 0xecu, 0x45u);
    app_ob300_test_expect_port(core, 0xedu, 0u);
    app_ob300_test_write_port(core, 0xedu, 0x41u);
    app_ob300_test_write_port(core, 0xecu, 0x46u);
    app_ob300_test_expect_port(core, 0xedu, 0u);
    app_ob300_test_write_port(core, 0xedu, 0x81u);
    app_ob300_test_expect_port(core, 0xedu, 0x81u);
    app_ob300_test_write_port(core, 0xecu, 0x45u);
    app_ob300_test_expect_port(core, 0xedu, 0x41u);

    app_ob300_test_write_indexed(core, 0x70u, 0x71u, 0x42u, 0x68u);
    app_ob300_test_write_indexed(core, 0x70u, 0x71u, 0x44u, 0x11u);
    app_ob300_test_write_port(core, 0x70u, 0x42u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x14u, 0x19u);
    app_ob300_test_expect_port(core, 0x71u, 0u);
    app_ob300_test_write_port(core, 0x71u, 0x55u);
    app_ob300_test_expect_port(core, 0x71u, 0x55u);
    app_ob300_test_write_indexed(core, 0x70u, 0x71u, 0x44u, 0x5au);
    app_ob300_test_write_indexed(core, 0x70u, 0x71u, 0x79u, 0x22u);
    app_ob300_test_write_indexed(core, 0x70u, 0x71u, 0x7au, 0x33u);
    app_ob300_test_write_port(core, 0xedu, 0x11u);
    app_ob300_test_expect_port(core, 0x71u, 0x33u);
    app_ob300_test_write_port(core, 0x70u, 0x79u);
    app_ob300_test_expect_port(core, 0x71u, 0u);
    app_ob300_test_write_port(core, 0x70u, 0x44u);
    app_ob300_test_expect_port(core, 0x71u, 0x11u);
    app_ob300_test_write_port(core, 0x70u, 0x42u);
    app_ob300_test_expect_port(core, 0x71u, 0x68u);
    app_ob300_test_write_port(core, 0xedu, 0x19u);
    app_ob300_test_expect_port(core, 0x71u, 0x55u);
    app_ob300_test_write_port(core, 0x70u, 0x44u);
    app_ob300_test_expect_port(core, 0x71u, 0x5au);
    app_ob300_test_write_port(core, 0x70u, 0x79u);
    app_ob300_test_expect_port(core, 0x71u, 0x22u);
    app_ob300_test_write_port(core, 0xedu, 0x11u);
}

static void app_ob300_test_configure_pic(x86_core_base_machine_context *core)
{
    const struct {
        lib_u16 port;
        lib_u8 value;
    } pic_initialization[] = {
        {0x20u, 0x11u}, {0x21u, 0x08u}, {0x21u, 0x04u}, {0x21u, 0x01u},
        {0xa0u, 0x11u}, {0xa1u, 0x70u}, {0xa1u, 0x02u}, {0xa1u, 0x01u}
    };
    for (lib_size index = 0u; index < sizeof(pic_initialization) / sizeof(pic_initialization[0]);
         ++index)
        app_ob300_test_write_port(core, pic_initialization[index].port, pic_initialization[index].value);
}

static void app_ob300_test_support_devices(x86_core_base_machine_context *core, ibmpc_hardware_board_base_state *board)
{
    lib_bool enabled = LIB_FALSE;
    lib_u32 value;

    app_ob300_test_expect_port(core, 0x378u, 0u);
    app_ob300_test_write_port(core, 0x378u, 0xa5u);
    app_ob300_test_expect_port(core, 0x378u, 0xa5u);
    app_ob300_test_write_port(core, 0x378u, 0x5au);
    app_ob300_test_expect_port(core, 0x378u, 0x5au);

    app_ob300_test_configure_pic(core);
    app_ob300_test_write_port(core, 0x21u, 0xf1u);
    app_ob300_test_write_port(core, 0xa1u, 0x1fu);
    app_ob300_test_expect_port(core, 0x21u, 0xf1u);
    app_ob300_test_expect_port(core, 0xa1u, 0x1fu);

    app_ob300_test_write_port(core, 0x43u, 0x30u);
    app_ob300_test_write_port(core, 0x40u, 0x56u);
    app_ob300_test_write_port(core, 0x40u, 0x34u);
    app_ob300_test_write_port(core, 0x43u, 0xe2u);
    app_ob300_test_expect_port(core, 0x40u, 0x70u);

    app_ob300_test_write_port(core, 0x81u, 0x17u);
    app_ob300_test_expect_port(core, 0x81u, 0x17u);
    app_ob300_test_write_port(core, 0x70u, 0x20u);
    app_ob300_test_write_port(core, 0x71u, 0x65u);
    app_ob300_test_expect_port(core, 0x71u, 0x65u);
    app_ob300_test_write_port(core, 0x70u, 0xf8u);
    app_ob300_test_write_port(core, 0x71u, 0x5cu);
    app_ob300_test_write_port(core, 0x70u, 0x38u);
    app_ob300_test_expect_port(core, 0x71u, 0u);
    app_ob300_test_write_port(core, 0x70u, 0x78u);
    app_ob300_test_expect_port(core, 0x71u, 0x5cu);

    lib_test_assert(ibmpc_hardware_board_base_observe_a20(board, &enabled) == LIB_STATUS_OK && !enabled);
    app_ob300_test_write_port(core, 0x92u, 2u);
    lib_test_assert(ibmpc_hardware_board_base_observe_a20(board, &enabled) == LIB_STATUS_OK && enabled);
    app_ob300_test_write_port(core, 0x92u, 0u);
    lib_test_assert(ibmpc_hardware_board_base_observe_a20(board, &enabled) == LIB_STATUS_OK && !enabled);

    app_ob300_test_expect_port(core, 0xeeu, 0xffu);
    app_ob300_test_expect_port(core, 0x92u, 2u);
    lib_test_assert(ibmpc_hardware_board_base_observe_a20(board, &enabled) == LIB_STATUS_OK && enabled);
    app_ob300_test_write_port(core, 0xeeu, 0xffu);
    app_ob300_test_expect_port(core, 0x92u, 0u);
    lib_test_assert(ibmpc_hardware_board_base_observe_a20(board, &enabled) == LIB_STATUS_OK && !enabled);

    app_ob300_test_write_port(core, 0x64u, 0xd1u);
    app_ob300_test_write_port(core, 0x60u, 3u);
    app_ob300_test_expect_port(core, 0xeeu, 0xffu);
    app_ob300_test_write_port(core, 0xeeu, 0u);
    app_ob300_test_expect_port(core, 0x92u, 0u);
    lib_test_assert(ibmpc_hardware_board_base_observe_a20(board, &enabled) == LIB_STATUS_OK && enabled);
    app_ob300_test_write_port(core, 0x64u, 0xd1u);
    app_ob300_test_write_port(core, 0x60u, 1u);
    lib_test_assert(ibmpc_hardware_board_base_observe_a20(board, &enabled) == LIB_STATUS_OK && !enabled);

    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x14u, 0x80u);
    lib_test_assert(x86_core_base_machine_bus_read(core, 0xeeu, &value) == LIB_STATUS_UNSUPPORTED);
    app_ob300_test_expect_port(core, 0x92u, 0u);
    app_ob300_test_write_port(core, 0x92u, 2u);
    lib_test_assert(x86_core_base_machine_bus_write(core, 0xeeu, 0u) == LIB_STATUS_UNSUPPORTED);
    app_ob300_test_expect_port(core, 0x92u, 2u);
    app_ob300_test_write_port(core, 0x92u, 0u);
    app_ob300_test_write_port(core, 0xedu, 0u);
}

static void app_ob300_test_refresh_and_ram(x86_core_base_machine_context *core)
{
    static const lib_u8 controller_replies[][2] = {{0xaau, 0x55u}, {0xc0u, 0x84u}};
    const lib_u8 idle[] = {0xebu, 0xfeu};
    const lib_u8 written = 0x74u;
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };
    x86_core_base_machine_run_result result;
    lib_bool refresh_low = LIB_FALSE;
    lib_bool refresh_high = LIB_FALSE;
    lib_u8 actual;
    lib_u32 kbc_status;

    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    app_ob300_test_write_port(core, 0x92u, 2u);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x1fffffu, &written, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x7fffffu, &written, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0x1fffffu, &actual, 1u) == LIB_STATUS_OK &&
        actual == written);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0x7fffffu, &actual, 1u) == LIB_STATUS_OK &&
        actual == 0xffu);

    lib_test_assert(x86_core_base_machine_memory_write(core, 0u, idle, sizeof(idle)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_debug_patch_registers(core, &entry) == LIB_STATUS_OK);
    for (lib_u32 step = 0u; step < 1000u && (!refresh_low || !refresh_high); ++step) {
        lib_u32 port;
        lib_test_assert(x86_core_base_machine_bus_read(core, 0x61u, &port) == LIB_STATUS_OK);
        if ((port & 0x10u) != 0u) refresh_high = LIB_TRUE;
        else refresh_low = LIB_TRUE;
        lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){1u, 0u},
            &result) == LIB_STATUS_OK);
    }
    lib_test_assert(refresh_low && refresh_high);
    for (lib_size i = 0u; i < sizeof(controller_replies) / sizeof(controller_replies[0]); ++i) {
        app_ob300_test_write_port(core, 0x64u, controller_replies[i][0]);
        lib_test_assert(x86_core_base_machine_bus_read(core, 0x64u, &kbc_status) == LIB_STATUS_OK &&
            (kbc_status & 1u) == 0u);
        for (lib_u32 step = 0u; step < 1000u && (kbc_status & 1u) == 0u; ++step) {
            lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){1u, 0u},
                &result) == LIB_STATUS_OK);
            lib_test_assert(x86_core_base_machine_bus_read(core, 0x64u, &kbc_status) == LIB_STATUS_OK);
        }
        lib_test_assert((kbc_status & 1u) != 0u);
        app_ob300_test_expect_port(core, 0x60u, controller_replies[i][1]);
    }
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
}

static void app_ob300_test_ab_shadow(x86_core_base_machine_context *core)
{
    const lib_u8 value = 0xa5u;
    lib_u8 actual;

    app_ob300_test_write_port(core, 0xfbu, 0u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x0eu, 1u);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xa0000u, &value, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xa0000u, &actual, 1u) == LIB_STATUS_OK &&
        actual != value);
    app_ob300_test_write_port(core, 0xedu, 3u);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xa0000u, &actual, 1u) == LIB_STATUS_OK &&
        actual == value);
    app_ob300_test_write_port(core, 0xedu, 0u);
}

static void app_ob300_test_expect_input(x86_core_base_machine_context *core, lib_u32 address, lib_u8 expected)
{
    x86_core_base_machine_run_result result;
    lib_u8 actual = 0u;

    for (lib_u32 step = 0u; step < 4000u; ++step) {
        lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){1u, 0u},
            &result) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_read(core, address, &actual, 1u) == LIB_STATUS_OK);
        if (actual == expected) return;
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_u8 advanced;
            lib_test_assert(x86_core_base_machine_advance_to_next_deadline(core, &advanced) ==
                LIB_STATUS_OK);
        }
    }
    lib_c_fprintf(lib_c_stderr, "input at %04x: expected %02x, received %02x, PC=%08x stop=%u\n",
        address, (lib_u32)expected, (lib_u32)actual, result.linear_pc, (lib_u32)result.reason);
    lib_test_assert(actual == expected);
}

static void app_ob300_test_input(x86_core_base_machine_context *core, ibmpc_hardware_board_base_state *board,
    app_ob300_board *profile)
{
    const lib_u8 keyboard_vector[] = {0x00u, 0x03u, 0u, 0u};
    const lib_u8 mouse_vector[] = {0x10u, 0x03u, 0u, 0u};
    const lib_u8 oem_mouse_vector[] = {0x20u, 0x03u, 0u, 0u};
    /* Match the BIOS order: poll SLP with IF clear, then service IRQ. */
    const lib_u8 idle[] = {
        0xe4u, 0xedu, 0xa8u, 0x80u, 0x75u, 0xfau, 0xfbu, 0xf4u, 0xebu, 0xfdu
    };
    const lib_u8 keyboard_irq[] = {
        0xe4u, 0x60u, 0xa2u, 0x00u, 0x05u, 0xb0u, 0x20u, 0xe6u, 0x20u, 0xcfu
    };
    const lib_u8 mouse_irq[] = {
        0xe4u, 0x60u, 0xa2u, 0x01u, 0x05u, 0xb0u, 0x20u,
        0xe6u, 0xa0u, 0xe6u, 0x20u, 0xcfu
    };
    const lib_u8 oem_mouse_irq[] = {
        0xbau, 0x38u, 0x02u, 0xecu, 0xa2u, 0x02u, 0x05u,
        0xb0u, 0x20u, 0xe6u, 0xa0u, 0xe6u, 0x20u, 0xcfu
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x200u, [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x800u}
    };

    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    app_ob300_test_configure_pic(core);
    app_ob300_test_write_port(core, 0x21u, 0xf9u);
    app_ob300_test_write_port(core, 0xa1u, 0xefu);
    app_ob300_test_write_port(core, 0x64u, 0x60u);
    app_ob300_test_write_port(core, 0x60u, 0x03u);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x24u,
        keyboard_vector, sizeof(keyboard_vector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x1d0u,
        mouse_vector, sizeof(mouse_vector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x200u, idle, sizeof(idle)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x300u,
        keyboard_irq, sizeof(keyboard_irq)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x310u,
        mouse_irq, sizeof(mouse_irq)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_debug_patch_registers(core, &entry) == LIB_STATUS_OK);
    app_ob300_test_write_port(core, 0xfbu, 0u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x13u, 0x81u);
    app_ob300_test_expect_port(core, 0xedu, 0x85u);
    lib_test_assert(ibmpc_hardware_board_base_keyboard_receive_native_byte(board, 0x1cu) == LIB_STATUS_OK);
    app_ob300_test_expect_input(core, 0x500u, 0x1cu);
    app_ob300_test_expect_port(core, 0xedu, 0x05u);

    /* Adjacent host make/break events still traverse the keyboard serial link. */
    const lib_u8 alt_tap[] = {0x11u, 0xf0u, 0x11u};
    lib_u64 alt_make_ticks, alt_break_ticks;
    app_ob300_test_write_port(core, 0x64u, 0x60u);
    app_ob300_test_write_port(core, 0x60u, 0x43u);
    lib_test_assert(ibmpc_hardware_board_base_keyboard_receive_native_bytes(board, alt_tap,
        sizeof(alt_tap)) == LIB_STATUS_OK);
    app_ob300_test_expect_input(core, 0x500u, 0x38u);
    lib_test_assert(x86_core_base_machine_get_elapsed_ticks(core, &alt_make_ticks) == LIB_STATUS_OK);
    app_ob300_test_expect_input(core, 0x500u, 0xb8u);
    lib_test_assert(x86_core_base_machine_get_elapsed_ticks(core, &alt_break_ticks) == LIB_STATUS_OK);
    lib_test_assert(alt_break_ticks - alt_make_ticks >= 17600u);

    app_ob300_test_write_port(core, 0x64u, 0xd4u);
    app_ob300_test_write_port(core, 0x60u, 0xf4u);
    app_ob300_test_expect_input(core, 0x501u, 0xfau);
    lib_test_assert(ibmpc_hardware_board_base_mouse_receive_relative(board, 5, 3, 1u) == LIB_STATUS_OK);
    app_ob300_test_expect_input(core, 0x501u, 0x09u);
    app_ob300_test_expect_input(core, 0x501u, 0x05u);
    app_ob300_test_expect_input(core, 0x501u, 0x03u);

    lib_test_assert(x86_core_base_machine_memory_write(core, 0x1d0u,
        oem_mouse_vector, sizeof(oem_mouse_vector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x320u,
        oem_mouse_irq, sizeof(oem_mouse_irq)) == LIB_STATUS_OK);
    app_ob300_test_write_port(core, 0x238u, 0x08u);
    app_ob300_test_write_port(core, 0x23bu, 0x30u);
    app_ob300_board_receive_mouse(profile, 5, 3, LIB_MOUSE_BUTTON_LEFT);
    app_ob300_test_expect_input(core, 0x502u, 0xecu);
    app_ob300_test_expect_port(core, 0x239u, 0x0fu);
    app_ob300_test_expect_port(core, 0x23au, 0x07u);
    app_ob300_test_expect_port(core, 0x23bu, 0x40u);
    app_ob300_board_receive_mouse(profile, 0, 0, 0u);
    app_ob300_test_expect_port(core, 0x23bu, 0xc0u);

    /* Vertical travel also changes arm extension. */
    app_ob300_board_receive_mouse(profile, -5, 57, 0u);
    app_ob300_test_expect_port(core, 0x238u, 0xfdu);
    app_ob300_test_expect_port(core, 0x23au, 144u);
    app_ob300_board_receive_mouse(profile, 0, -60, 0u);
    app_ob300_test_expect_port(core, 0x238u, 0u);
    app_ob300_test_expect_port(core, 0x23au, 0u);

    /* A merged 400-count stroke must finish without another host event. */
    app_ob300_board_receive_mouse(profile, 100, 0, 0u);
    app_ob300_test_expect_input(core, 0x502u, 0x38u);
    app_ob300_test_expect_port(core, 0x23bu, 0xc0u);
    app_ob300_test_expect_input(core, 0x502u, 0x70u);
    app_ob300_test_expect_port(core, 0x239u, 0x0eu);
    app_ob300_test_expect_port(core, 0x23bu, 0xc0u);
}


static void app_ob300_test_display(x86_core_base_machine_context *core, app_ob300_board_setup *setup)
{
    static ibmpc_hardware_chips_video_snapshot snapshot;
    app_ob300_board_setup unbound = {0};
    /* Exercise the firmware's word access to the extension index/data pair. */
    const lib_u8 program[] = {
        0xbau, 0xd6u, 0x03u, 0xb8u, 0x10u, 0x20u, 0xefu, 0xedu, 0xf4u
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };
    const lib_u8 pixel = 0x80u;
    const lib_u8 hidden_write = 0x40u;
    lib_u32 eax;
    x86_core_base_machine_run_result result;
    x86_core_base_machine_memory_route route;

    lib_test_assert(x86_core_base_machine_memory_write(core, 0u, program,
        sizeof(program)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_debug_patch_registers(core, &entry) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){16u, 0u},
        &result) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_debug_read_register(core, X86_CORE_BASE_CPU_DEBUG_EAX,
        &eax) == LIB_STATUS_OK && (eax & 0xffffu) == 0x2010u);

    app_ob300_test_write_indexed(core, 0x3b4u, 0x3b5u, 9u, 15u);
    app_ob300_test_expect_port(core, 0x3b4u, 9u);
    app_ob300_test_expect_port(core, 0x3d5u, 15u);

    app_ob300_test_write_port(core, 0x3d6u, 0u);
    app_ob300_test_expect_port(core, 0x3d7u, 0x90u);
    lib_test_assert(app_ob300_board_capture_display(&unbound, &snapshot) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(app_ob300_board_capture_display(setup, &snapshot) == LIB_STATUS_UNSUPPORTED);

    /* Enable 640x480 planar scanout and write a pixel via the guest aperture. */
    for (lib_size i = 0u; i < sizeof(app_ob300_test_planar_mode_writes) / sizeof(app_ob300_test_planar_mode_writes[0]); ++i)
        app_ob300_test_write_port(core, app_ob300_test_planar_mode_writes[i].port, app_ob300_test_planar_mode_writes[i].value);
    lib_test_assert(x86_core_base_machine_memory_query(core, 0xa0000u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route) == LIB_STATUS_OK &&
        route == X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xa0000u, &pixel,
        sizeof(pixel)) == LIB_STATUS_OK);
    lib_test_assert(app_ob300_board_capture_display(setup, &snapshot) == LIB_STATUS_OK &&
        snapshot.pixel_width == 640u && snapshot.pixel_height == 480u &&
        snapshot.pixels[0] == 1u && snapshot.pixels[1] == 0u);
    app_ob300_test_write_indexed(core, 0x3d6u, 0x3d7u, 0x0bu, 0x10u);
    lib_test_assert(x86_core_base_machine_memory_query(core, 0xa0000u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route) == LIB_STATUS_OK &&
        route == X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xa0000u, &hidden_write,
        sizeof(hidden_write)) == LIB_STATUS_OK);
    app_ob300_test_write_port(core, 0x3d7u, 0u);
    lib_test_assert(app_ob300_board_capture_display(setup, &snapshot) == LIB_STATUS_OK &&
        snapshot.pixels[0] == 1u && snapshot.pixels[1] == 0u);
}

static void app_ob300_test_expect_memory_pair(x86_core_base_machine_context *core, lib_u32 address,
    lib_u8 first, lib_u8 second)
{
    lib_u8 pair[2];

    lib_test_assert(x86_core_base_machine_memory_read(core, address, pair, sizeof(pair)) == LIB_STATUS_OK);
    lib_test_assert(pair[0] == first && pair[1] == second);
}

static void app_ob300_test_card(x86_core_base_machine_context *core)
{
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_CS] = 0xf000u, [X86_CORE_BASE_CPU_DEBUG_EIP] = 0x100u}
    };
    const lib_u8 write = 0xffu;
    x86_core_base_machine_run_result result;
    lib_u32 eax;

    app_ob300_test_expect_memory_pair(core, 0xf7ff0u, 0xa1u, 0x1au);
    app_ob300_test_expect_memory_pair(core, 0xe0000u, 0x55u, 0xaau);
    app_ob300_test_expect_memory_pair(core, 0xe8000u, 0x55u, 0xaau);
    app_ob300_test_expect_memory_pair(core, 0xe0002u, 0x40u, 0x00u);
    app_ob300_test_expect_memory_pair(core, 0xe8002u, 0x20u, 0x00u);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xe0000u, &write, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xe8000u, &write, 1u) == LIB_STATUS_OK);
    app_ob300_test_expect_memory_pair(core, 0xe0000u, 0x55u, 0xaau);
    app_ob300_test_expect_memory_pair(core, 0xe8000u, 0x55u, 0xaau);
    app_ob300_test_write_port(core, 0xfbu, 0u);
    /* ROM 1.0 ABA maps the System Card directory through its first window. */
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x26u, 0xf4u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x27u, 0x81u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x28u, 0xfdu);
    app_ob300_test_expect_memory_pair(core, 0xd3fd0u, 'O', 'B');
    app_ob300_test_expect_memory_pair(core, 0x00802070u, 0x36u, 0xc9u);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x00802070u, &write, 1u) ==
        LIB_STATUS_OK);
    app_ob300_test_expect_memory_pair(core, 0x00802070u, 0x36u, 0xc9u);
    app_ob300_test_expect_memory_pair(core, 0x00c2ce34u, 0x17u, 0xd4u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x2cu, 0xbcu);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x2du, 0xc2u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x2fu, 0xbdu);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x30u, 0xc2u);
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x31u, 1u);
    app_ob300_test_expect_port(core, 0xedu, 1u);
    app_ob300_test_expect_memory_pair(core, 0xf3fffu, 0x11u, 0x22u);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xf4000u, &write,
        sizeof(write)) == LIB_STATUS_OK);
    app_ob300_test_expect_memory_pair(core, 0xf3fffu, 0x11u, 0x22u);
    lib_test_assert(x86_core_base_machine_debug_patch_registers(core, &entry) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){1u, 0u},
        &result) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_debug_read_register(core, X86_CORE_BASE_CPU_DEBUG_EAX,
        &eax) == LIB_STATUS_OK && (eax & 0xffffu) == 0x1234u);

    /* Repoint the first window to the independent byte-wide attribute space. */
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x2du, 0x80u);
    app_ob300_test_expect_memory_pair(core, 0xf0000u, 0x61u, 0xffu);
    app_ob300_test_expect_memory_pair(core, 0xf0002u, 0x62u, 0xffu);
    app_ob300_test_expect_memory_pair(core, 0xf0004u, 0xffu, 0xffu);
    /* A disabled window reveals the immutable boot window again. */
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x2fu, 0x3du);
    app_ob300_test_expect_memory_pair(core, 0xf7ff0u, 0xa1u, 0x1au);
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    app_ob300_test_expect_memory_pair(core, 0xf0000u, 0u, 0u);
}

static lib_status app_ob300_test_unused_transfer(void *owner, lib_u32 address,
    lib_uptr data, lib_uptr bytes)
{
    (void)owner;
    (void)address;
    (void)data;
    (void)bytes;
    return LIB_STATUS_UNSUPPORTED;
}

static lib_status app_ob300_test_unused_read(void *owner, lib_u32 address,
    lib_uptr data, lib_uptr bytes, lib_bool observe_only)
{
    (void)observe_only;
    return app_ob300_test_unused_transfer(owner, address, data, bytes);
}

static lib_status app_ob300_test_unused_query(void *owner, lib_u32 address,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)access;
    return app_ob300_test_unused_transfer(owner, address, 0u, bytes);
}

static void app_ob300_test_card_install_rollback(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_AM386SXLV
    };
    lib_u8 owners[128] = {0};
    x86_core_base_machine_context *core = LIB_NULL;
    app_ob300_card card = {0};
    lib_size installed = 0u;
    lib_status status;

    lib_test_assert(x86_core_base_machine_neutral_create(&config, &core) == LIB_STATUS_OK);
    for (; installed < sizeof(owners); ++installed) {
        const x86_core_base_machine_memory_device_route route = {
            .physical_start = 0x01000000u + (lib_u32)installed,
            .bytes = 1u,
            .callbacks = {app_ob300_test_unused_read, app_ob300_test_unused_transfer, app_ob300_test_unused_query},
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD
        };
        status = x86_core_base_machine_install_memory_device_routes(core, &route, 1u,
            LIB_NULL, LIB_NULL, &owners[installed]);
        if (status != LIB_STATUS_OK) break;
    }
    lib_test_assert(installed < sizeof(owners) && status == LIB_STATUS_NO_MEMORY);
    const lib_size card_routes = APP_OB300_CARD_LEGACY_ROUTE_COUNT + 1u;
    lib_test_assert(installed >= card_routes);
    for (lib_size i = 0u; i < card_routes; ++i) {
        lib_test_assert(app_ob300_card_install(&card, core) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(x86_core_base_machine_remove_memory_device_routes(core,
            &owners[--installed]) == LIB_STATUS_OK);
    }
    lib_test_assert(app_ob300_card_install(&card, core) == LIB_STATUS_OK);
    x86_core_base_machine_destroy(core);
}

static void app_ob300_test_management_memory(x86_core_base_machine_context *core, app_ob300_board *profile,
    lib_u8 control)
{
    const lib_u8 ordinary = 0xa5u;
    x86_core_base_machine_run_result result = {0};
    lib_status status;
    lib_u8 value = 0u;

    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x60210u,
        &ordinary, sizeof(ordinary)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){32u, 0u},
        &result) == LIB_STATUS_OK && result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    app_ob300_test_expect_port(core, 0xecu, 0x18u);
    app_ob300_board_set_power_key(profile, LIB_TRUE);
    lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){1u, 0u},
        &result) == LIB_STATUS_OK && result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    app_ob300_board_set_power_key(profile, LIB_FALSE);
    if (control == 0xa7u) {
        app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x0eu, 0x03u);
        lib_test_assert(x86_core_base_machine_memory_write(core, 0xa0210u,
            &ordinary, sizeof(ordinary)) == LIB_STATUS_OK);
    }
    app_ob300_test_write_indexed(core, 0xecu, 0xedu, 0x18u, control);
    app_ob300_board_set_power_key(profile, LIB_TRUE);
    lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){1u, 0u},
        &result) == LIB_STATUS_OK && result.linear_pc == 0x00fffff0u);
    app_ob300_test_expect_port(core, 0xedu, (lib_u8)(control | 0x08u));
    app_ob300_board_set_power_key(profile, LIB_FALSE);
    app_ob300_board_set_power_key(profile, LIB_TRUE);
    status = x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){64u, 0u}, &result);
    if (status != LIB_STATUS_OK || result.linear_pc != 0x000f800fu)
        lib_c_fprintf(lib_c_stderr, "SMM: status=%u stop=%u pc=%08x detail=%08x\n",
            (lib_u32)status, (lib_u32)result.reason, result.linear_pc, result.detail);
    lib_test_assert(status == LIB_STATUS_OK && result.linear_pc == 0x000f800fu);
    /* The SMI handler executes RES3 only after the private read and ordinary write. */
    app_ob300_test_expect_port(core, 0xedu, control);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0x92345u,
        &value, sizeof(value)) == LIB_STATUS_OK && value == 0x7eu);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0x60210u,
        &value, sizeof(value)) == LIB_STATUS_OK && value == ordinary);
    if (control == 0xa7u)
        lib_test_assert(x86_core_base_machine_memory_read(core, 0xa0210u,
            &value, sizeof(value)) == LIB_STATUS_OK && value == 0x5au);
    app_ob300_board_set_power_key(profile, LIB_TRUE);
    lib_test_assert(x86_core_base_machine_run(core, (x86_core_base_machine_run_budget){1u, 0u},
        &result) == LIB_STATUS_OK && result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    app_ob300_board_set_power_key(profile, LIB_FALSE);
}

int main(void)
{
    static lib_u8 image[APP_OB300_SYSTEM_CARD_BYTES];
    static const lib_u8 attribute[] = {0x61u, 0x62u};
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_context *core = LIB_NULL;
    x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_DEFAULT;
    app_ob300_board_setup setup = {
        .common = {image, sizeof(image)},
        .attribute = {attribute, sizeof(attribute)}
    };
    lib_size memory = 0u;

    app_ob300_test_card_image(image);
    lib_test_assert(ibmpc_hardware_board_base_plan_create(&app_ob300_board_configuration, &plan) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_plan_set_topology(plan, &app_ob300_board_topology) == LIB_STATUS_OK);
    lib_test_assert(app_ob300_board_configure(&setup, plan) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_create_from_plan(plan, &core, &board) == LIB_STATUS_OK);
    ibmpc_hardware_board_base_plan_destroy(plan);
    lib_test_assert(x86_core_base_machine_get_cpu_profile(core, &profile) == LIB_STATUS_OK &&
        profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV);
    lib_test_assert(x86_core_base_machine_get_memory_bytes(core, &memory) == LIB_STATUS_OK &&
        memory == 2u * 1024u * 1024u);
    lib_test_assert(x86_core_base_machine_bind_firmware_provider(core, &app_ob300_board_firmware,
        &setup) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    app_ob300_test_chipset(core, setup.profile);
    app_ob300_test_support_devices(core, board);
    app_ob300_test_refresh_and_ram(core);
    app_ob300_test_ab_shadow(core);
    app_ob300_test_display(core, &setup);
    app_ob300_test_input(core, board, setup.profile);
    app_ob300_test_card(core);
    app_ob300_test_management_memory(core, setup.profile, 0xa0u);
    app_ob300_test_management_memory(core, setup.profile, 0xa7u);
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    app_ob300_test_expect_port(core, 0xecu, 0u);
    app_ob300_test_expect_port(core, 0x378u, 0u);
    app_ob300_board *profile_owner = setup.profile;
    x86_core_base_machine_lifecycle lifecycle;
    setup.profile = LIB_NULL;
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(x86_core_base_machine_get_lifecycle(core, &lifecycle) == LIB_STATUS_OK &&
        lifecycle == X86_CORE_BASE_MACHINE_INITIALIZED);
    setup.profile = profile_owner;
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    x86_core_base_machine_destroy(core);
    app_ob300_test_card_install_rollback();
    return 0;
}
