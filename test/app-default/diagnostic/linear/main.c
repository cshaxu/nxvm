#include "kvm/base/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "probe.h"

static void app_default_test_diagnostic_linear_run_to_halt(x86_core_base_machine_context *machine)
{
    x86_core_base_machine_run_result result;
    for (lib_u32 i = 0u; i < 4u; ++i) {
        lib_test_assert(x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){.ticks = 1000000u}, &result) == LIB_STATUS_OK);
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) return;
        lib_c_printf("budget %u pc %x executed %llu\n", i, result.linear_pc, result.executed);
        lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET);
    }
    lib_test_assert(LIB_FALSE);
}

static void app_default_test_diagnostic_linear_exercise(lib_bool direct)
{
    app_default_test_diagnostic_linear_linear_surface s = {0};
    x86_core_base_machine_context *machine;
    x86_core_base_machine_executor_config config = app_default_test_diagnostic_linear_probe_config();
    config.memory_bytes = 16u * 1024u * 1024u;
    config.address_decode = (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u};
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &machine) == LIB_STATUS_OK);
    lib_test_assert(app_default_test_diagnostic_linear_linear_bind(&s, machine, direct) == LIB_STATUS_OK);
    lib_test_assert(app_default_test_diagnostic_linear_linear_mode(&s, 640u, 480u, 32u) == LIB_STATUS_OK);
    lib_memory_set(s.pixels, 0, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES);
    lib_memory_set(s.dirty, 0, sizeof(s.dirty));

    /* CLI, CLD, ES=FFFFh, DI=0010h. Store 4096 XRGB pixels in a
     * non-REP loop so every routed access is independently observable. */
    lib_u8 code[] = {0xfa,0xfc,0xbc,0,0x70,0xb8,0xff,0xff,0x8e,0xc0,0xbf,16,0,0xb9,0,16,
        0x66,0xb8,0x30,0x90,0xe0,0,0x66,0xab,0xe2,0xfc,0xf4};
    const lib_u8 jump[] = {0xea,0,1,0,0};
    lib_u8 rom[4096] = {0};
    lib_memory_copy(rom + 0xff0u, jump, sizeof(jump));
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, rom, sizeof(rom)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
        0xf0000u, 0xfffff000u, sizeof(rom)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, code, sizeof(code)) == LIB_STATUS_OK);
    app_default_test_diagnostic_linear_run_to_halt(machine);
    app_default_test_diagnostic_linear_probe_collect(&s, direct);
    kvm_types_window_frame_storage previous = {0};
    lib_u32 changed;
    lib_test_assert(app_default_test_diagnostic_linear_linear_copy(&s, &previous, LIB_FALSE, &changed) == LIB_STATUS_OK);
    lib_test_assert(changed == 640u * 480u && previous.frame.graphics->pixels[0] == 0xe09030u);

    /* After bitmap consumption, NMI re-enters the same loop with a new
     * colour. No intervening reset or GPA remap can force a full refresh. */
    s.transfers = 0u;
    code[20] = 0xf0u;
    const lib_u8 vector[4] = {0,2,0,0};
    lib_test_assert(x86_core_base_machine_memory_write(machine, 8u, vector, 4u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x200u, code, sizeof(code)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_signal_nmi(machine));
    app_default_test_diagnostic_linear_run_to_halt(machine);
    app_default_test_diagnostic_linear_probe_collect(&s, direct);
    for (lib_u32 i = 0u; i < 4096u; ++i) {
        lib_u32 pixel;
        lib_memory_copy(&pixel, s.pixels + 4u * i, 4u);
        lib_test_assert(pixel == 0xf09030u);
    }
    lib_test_assert(s.dirty[0] == 15u && s.pixels[16384] == 0u);
    lib_u16 value = 0xabcd;
    lib_test_assert(x86_core_base_machine_memory_write(machine, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE + 24575u,
        &value, 2u) == LIB_STATUS_OK);
    lib_test_assert(s.pixels[24575] == 0xcdu && s.pixels[24576] == 0xabu);
    lib_test_assert(x86_core_base_machine_dma_memory_cycle(machine, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE + 32768u,
        2u, 2u, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &value,
        LIB_NULL, LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(s.pixels[32768] == 0xcdu && s.dirty[0] == 0x16fu);
    lib_test_assert(app_default_test_diagnostic_linear_linear_copy(&s, &previous, LIB_FALSE, &changed) == LIB_STATUS_OK);
    lib_test_assert(changed == 7u * 1024u);
    for (lib_u32 i = 0u; i < 640u * 480u; ++i) {
        lib_u32 expected;
        lib_memory_copy(&expected, s.pixels + i * 4u, 4u);
        lib_test_assert(previous.frame.graphics->pixels[i] == (expected & 0xffffffu));
    }
    kvm_base_window_frame_release(&previous);
    lib_test_assert(app_default_test_diagnostic_linear_linear_mode(&s, 640u, 480u, 32u) == LIB_STATUS_OK);
    if (direct) {
        app_default_test_diagnostic_linear_probe_window(&s);
        app_default_test_diagnostic_linear_probe_matrix(&s);
    }
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    /* The device owns its cold reset. Discard all old slot associations. */
    lib_memory_set(s.pixels, 0, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES);
    lib_test_assert(app_default_test_diagnostic_linear_linear_mode(&s, 640u, 480u, 32u) == LIB_STATUS_OK);
    lib_test_assert(app_default_test_diagnostic_linear_linear_copy(&s, &previous, LIB_FALSE, &changed) == LIB_STATUS_OK);
    lib_test_assert(changed == 640u * 480u);
    for (lib_u32 i = 0u; i < changed; ++i) lib_test_assert(!previous.frame.graphics->pixels[i]);
    kvm_base_window_frame_release(&previous);
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
    app_default_test_diagnostic_linear_linear_release(&s);
}

int main(void)
{
    app_default_test_diagnostic_linear_exercise(LIB_FALSE);
    app_default_test_diagnostic_linear_exercise(LIB_TRUE);
    return 0;
}
