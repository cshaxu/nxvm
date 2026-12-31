#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/entry_plan_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "support/rom/session_assets_interface.h"

#define APP_DEFAULT_TEST_CGA_GRAPHICS_BOOT_BUDGET 500000u

static const lib_u8 app_default_test_cga_graphics_program[] = {
        0xb8u, 0x00u, 0xb8u,       /* mov ax, b800h */
        0x8eu, 0xc0u,              /* mov es, ax */
        0xbau, 0xd8u, 0x03u,       /* mov dx, 3d8h */
        0xb0u, 0x0au,              /* mov al, 0ah */
        0xeeu,                     /* out dx, al */
        0xbau, 0xd9u, 0x03u,       /* mov dx, 3d9h */
        0xb0u, 0x20u,              /* mov al, palette 1 */
        0xeeu,                     /* out dx, al */
        0x31u, 0xffu,              /* xor di, di */
        0xb0u, 0x1bu,              /* mov al, 00,01,10,11 */
        0xaau,                     /* stosb (even row) */
        0xbfu, 0x00u, 0x20u,       /* mov di, 2000h */
        0xb0u, 0xe4u,              /* mov al, 11,10,01,00 */
        0xaau,                     /* stosb (odd row) */
        0xebu, 0xfeu               /* jmp $ */
};

lib_i32 main(void)
{
    const ibmpc_machine_runtime_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .bios_count = 1u
    };
    const x86_core_base_machine_entry_plan_preload preload = {
        0x0200u, app_default_test_cga_graphics_program, sizeof(app_default_test_cga_graphics_program) };
    const x86_core_base_machine_entry_plan plan = {
        .state = {.ip = 0x0200u, .sp = 0x7000u, .eflags = 0u},
        .entry_physical = 0x0200u,
        .entry_route = X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM,
        .preloads = &preload,
        .preload_count = 1u};
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    ibmpc_hardware_chips_video_snapshot snapshot;
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    ibmpc_machine_runtime_construction construction;
    ibmpc_machine_runtime_assets assets;
    lib_u8 rom[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES];
    lib_u32 instruction;
    lib_i32 passed = 0;

    app_default_test_support_rom_default_pc_at_assets(&assets, rom);
    if (app_default_machine_plan_create_default(&config, &assets, &construction) != LIB_STATUS_OK) goto done;
    /* This instruction receiver needs a CGA board, not the default EGA card. */
    construction.topology.display.cga_memory = &ibmpc_hardware_chips_video_cga_aperture;
    construction.topology.display.ega_present = LIB_FALSE;
    construction.topology.display.vertical_irq = 0u;
    if (ibmpc_machine_runtime_create(&config, &construction, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || x86_core_base_machine_apply_entry_plan(ibmpc_machine_test_runtime_support_session_observe(session).core,
            &plan) != LIB_STATUS_OK) goto done;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    for (instruction = 0u; instruction < APP_DEFAULT_TEST_CGA_GRAPHICS_BOOT_BUDGET;
         ++instruction) {
        if (x86_core_base_machine_run(view.core, budget, &result) !=
                LIB_STATUS_OK || result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) {
            goto done;
        }
        if (ibmpc_hardware_board_base_capture_display_snapshot(view.board,
                &snapshot) != LIB_STATUS_OK) goto done;
        if (snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4) {
            continue;
        }
        if (snapshot.pixels[0] == 0u && snapshot.pixels[1] == 1u &&
            snapshot.pixels[2] == 2u && snapshot.pixels[3] == 3u &&
            snapshot.pixels[320u] == 3u && snapshot.pixels[321u] == 2u &&
            snapshot.pixels[322u] == 1u && snapshot.pixels[323u] == 0u &&
            snapshot.palette_rgb[1] == 0x00aaaau) {
            passed = 1;
            break;
        }
    }

done:
    passed = ibmpc_machine_runtime_destroy(session) == LIB_STATUS_OK && passed;
    if (!passed) return 1;
    printf("CGA:SYSTEM:OK\n");
    return 0;
}
