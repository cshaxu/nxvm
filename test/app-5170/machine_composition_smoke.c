#include "ibmpc-hardware/board-base/pc_at_rom_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "../ibmpc-hardware/board-base/composition/composition_fixture_interface.h"
#include "../ibmpc-hardware/board-base/board_binding_fixture_interface.h"
#include "../ibmpc-hardware/board-base/support/composition_fixture_interface.h"
#include "../ibmpc-hardware/board-base/support/kbc_state_fixture_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "../ibmpc-hardware/board-base/composition/bus_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "app-5170/machine_config_interface.h"

#include "support/session_assets_interface.h"

static lib_status app_5170_test_create_5170(const ibmpc_machine_runtime_config *config,
    ibmpc_machine_runtime_instance **out_session)
{
    lib_u8 even[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES];
    lib_u8 odd[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES];
    lib_u8 font[IBMPC_MACHINE_RUNTIME_TEXT_CHARACTER_GENERATOR_BYTES] = {0};
    ibmpc_machine_runtime_assets assets;

    app_5170_test_support_ibm_5170_assets(&assets, even, odd);
    font['A' * 8u] = 0x81u;
    font[2048u + 'A' * 8u] = 0x42u;
    assets.font = (ibmpc_machine_runtime_asset_bytes) { font, sizeof(font) };
    return app_5170_test_support_create_5170_from_assets(config, &assets, out_session);
}

static lib_i32 app_5170_test_model_339_selected_contract(void)
{
    const ibmpc_hardware_board_base_pc_at_descriptor *profile =
        app_5170_model_339_descriptor_get();
    const ibmpc_machine_runtime_config config = {
        .bios_count = 2u
    };
    ibmpc_hardware_test_board_base_support_composition_observation board;
    x86_core_base_cpu_profile cpu_profile;
    ibmpc_hardware_board_at_planar_parity_observation parity;
    ibmpc_hardware_board_base_speaker_observation speaker;
    x86_core_base_machine_memory_route memory_route;
    ibmpc_hardware_chips_video_snapshot snapshot;
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_size memory_bytes = 0u;
    lib_u8 before = 0u;
    lib_u8 after = 0u;
    lib_u8 option_rom_probe = 0u;
    lib_i32 failed = 0;
    x86_core_base_machine_executor_config executor = {0};
    lib_size constructor_count = 0u;

    ibmpc_hardware_test_board_base_observe_constructor(&executor, &constructor_count);
    if (profile == LIB_NULL || !ibmpc_hardware_board_base_pc_at_descriptor_is_valid(profile) ||
        !profile->hdc_present || !profile->planar_parity_present ||
        !profile->monochrome_aperture_absent || profile->diskette_drive_a_field_upgrade ||
        profile->clock_plan.pit.numerator != 596591u ||
        profile->clock_plan.pit.denominator != 4000000u ||
        profile->pic_irq_timing.unmask_delivery_ticks[1u] != 120u ||
        profile->cmos.floppy_type != 0x20u || profile->cmos.fixed_disk_type != 0x30u ||
        ibmpc_hardware_board_at_port_leaf_find(profile->port_leaves, profile->port_leaf_count,
        ibmpc_hardware_board_base_pc_at_enabled_devices(profile),
            IBMPC_HARDWARE_BOARD_AT_DEVICE_HDC, 0x01f0u) == LIB_NULL ||
        app_5170_test_create_5170(&config, &session) != LIB_STATUS_OK || session == LIB_NULL) {
        ibmpc_hardware_test_board_base_observe_constructor(LIB_NULL, LIB_NULL);
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    ibmpc_hardware_test_board_base_observe_constructor(LIB_NULL, LIB_NULL);
    failed |= constructor_count != 1u;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    board = ibmpc_hardware_test_board_base_support_capture_composition(view.board);
    failed |= (ibmpc_hardware_board_base_capture_display_snapshot(view.board,
        &snapshot) != LIB_STATUS_OK || !snapshot.text_glyphs_present ||
        snapshot.text_glyphs['A' *
        IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_ROWS] != 0x81u ||
        snapshot.text_glyphs['A' *
        IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_ROWS + 8u] != 0x42u) ? 0x2000 : 0;
    const x86_core_base_machine_transaction_contract *transaction = &executor.transaction_contract;
    failed |= (transaction->cpu_cycle_bus_ready_gate_enabled ||
        transaction->cpu_prefetch_reservation_enabled ||
        transaction->external_cycle_timing.page_bytes != 0u ||
        transaction->external_cycle_timing.page_miss_ticks != 0u ||
        transaction->external_cycle_timing.page_hit_ticks != 0u ||
        transaction->external_cycle_timing.overlap_policy !=
            X86_CORE_BASE_MACHINE_EXTERNAL_CYCLE_OVERLAP_DISABLED ||
        transaction->external_access_wait_windows[0].wait_ticks != 0u) ? 0x0002 : 0;
    failed |= (x86_core_base_machine_bus_write(view.core, IBMPC_HARDWARE_BOARD_BASE_PC_AT_PORT_B,
        0x02u) != LIB_STATUS_OK || ibmpc_hardware_board_base_get_speaker_observation(
        view.board, &speaker) != LIB_STATUS_OK || !speaker.configured ||
        speaker.timer_gate || !speaker.data_enabled || speaker.output != speaker.timer_output) ? 0x0004 : 0;
    failed |= (x86_core_base_machine_get_cpu_profile(view.core, &cpu_profile) !=
        LIB_STATUS_OK || cpu_profile != X86_CORE_BASE_CPU_PROFILE_80286) ? 0x0008 : 0;
    failed |= (ibmpc_hardware_test_board_base_support_kbc_aux_enabled(view.board) ||
        !ibmpc_hardware_test_board_base_support_kbc_command_matches(view.board,
            view.core, 0x20u,
            0x20u, 0u)) ? 0x0010 : 0;
    failed |= (!ibmpc_hardware_test_board_base_support_kbc_command_matches(view.board,
            view.core, 0xd0u, 0xffu, 0x03u) ||
        !ibmpc_hardware_test_board_base_composition_a20_is_enabled(view.core)) ? 0x0011 : 0;
    failed |= (x86_core_base_machine_get_memory_bytes(view.core, &memory_bytes) !=
        LIB_STATUS_OK || memory_bytes != 512u * 1024u) ? 0x0020 : 0;
    failed |= (ibmpc_hardware_board_base_get_planar_parity_observation(view.board,
        &parity) != LIB_STATUS_OK || !parity.configured) ? 0x0040 : 0;
    failed |= x86_core_base_machine_set_address_clear_mask(view.core, 0u) != LIB_STATUS_OK ? 0x0080 : 0;
    failed |= (x86_core_base_machine_memory_query(view.core, 0x00100003u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &memory_route) != LIB_STATUS_OK ||
        memory_route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER) ? 0x0100 : 0;
    failed |= (x86_core_base_machine_memory_read(view.core, 0x00100003u, &before,
        sizeof(before)) != LIB_STATUS_OK || before != 0xffu) ? 0x0200 : 0;
    failed |= (x86_core_base_machine_memory_write(view.core, 0x00100003u,
        &(lib_u8){0x5au}, sizeof(lib_u8)) != LIB_STATUS_OK) ? 0x0400 : 0;
    failed |= (x86_core_base_machine_memory_read(view.core, 0x00100003u, &after,
        sizeof(after)) != LIB_STATUS_OK || after != 0xffu) ? 0x0800 : 0;
    failed |= (x86_core_base_machine_memory_read(view.core, 0x000c0000u,
        &option_rom_probe, sizeof(option_rom_probe)) != LIB_STATUS_OK ||
        option_rom_probe != 0xffu) ? 0x0900 : 0;
    failed |= (!ibmpc_hardware_test_board_base_composition_port_accepts_read(view.core, 0x01f0u) ||
        !ibmpc_hardware_test_board_base_composition_port_accepts_write(view.core, 0x01f0u) ||
        ibmpc_hardware_test_board_base_composition_machine_fixture_read_bus(view.core, 0x03f1u) != 0x50u ||
        board.hdc.service.command_ticks != 16000u ||
        board.hdc.service.next_sector_ticks != 7840u) ? 0x1000 : 0;
    failed |= ibmpc_hardware_test_board_base_support_pic_unmask_delay_matches(view.board, 120u);
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

static lib_i32 app_5170_test_model_339_floppy_contract(void)
{
    const ibmpc_machine_runtime_config native = {
        .bios_count = 2u
    };
    const ibmpc_machine_runtime_config compatible = {
        .bios_count = 2u,
        .floppy_format = IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_360K
    };
    const ibmpc_machine_runtime_config rejected = {
        .bios_count = 2u,
        .floppy_format = IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_720K
    };
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed = app_5170_test_create_5170(&native, &session) != LIB_STATUS_OK ||
        session == LIB_NULL ||
        ibmpc_machine_test_runtime_support_session_observe(session).construction->floppy_kind !=
            IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K ||
        !ibmpc_machine_test_runtime_support_session_fdd_matches(session, 80u, 2u, 15u);

    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    session = LIB_NULL;
    if (app_5170_test_create_5170(&compatible, &session) != LIB_STATUS_OK || session == LIB_NULL) {
        failed = 1;
    } else {
        const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);

        failed |= view.construction->floppy_kind != IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K ||
            view.construction->media_kind != IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K ||
            !ibmpc_machine_test_runtime_support_session_fdd_matches(session, 40u, 2u, 9u) ||
            ibmpc_hardware_test_board_base_support_capture_composition(view.board).drive_cylinders != 80u;
    }
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    session = LIB_NULL;
    failed |= app_5170_test_create_5170(&rejected, &session) == LIB_STATUS_OK || session != LIB_NULL;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

/* The 5170 BIOS POST polls Port B bit 4 while it waits for the system PIT
 * refresh counter.  Keep that board-level edge observable through the same
 * CPU retirement path which real firmware uses; a direct advance is not
 * permitted on this profile's physical Core axis. */
static lib_status app_5170_test_model_339_prepare_refresh(x86_core_base_machine_context *machine)
{
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP),
        .values = { [X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0500u,
            [X86_CORE_BASE_CPU_DEBUG_ESP] = 0xfffeu }
    };
    return x86_core_base_machine_debug_patch_registers(machine, &entry);
}

static lib_i32 app_5170_test_model_339_refresh_polling_is_live(void)
{
    static const lib_u8 program[] = {
        0xb4u, 0x10u, 0xe4u, 0x61u, 0x24u, 0x10u,
        0x3au, 0xc4u, 0x74u, 0xf8u, 0xf4u
    };
    const ibmpc_machine_runtime_config config = {
        .bios_count = 2u
    };
    x86_core_base_machine_run_result result = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed = 0;

    if (app_5170_test_create_5170(&config, &session) != LIB_STATUS_OK) return 1;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    failed = x86_core_base_machine_memory_write(view.core, 0x0500u, program,
        sizeof(program)) != LIB_STATUS_OK ||
        app_5170_test_model_339_prepare_refresh(view.core) != LIB_STATUS_OK ||
        x86_core_base_machine_run(view.core, (x86_core_base_machine_run_budget) {1000u, 0u},
        &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

/* The IBM Rev-3 POST measures the same port-61h refresh waveform rather than
 * merely waiting for one low sample.  Keep the public 80286 execution path
 * and the copied 5170 board clock together: a direct PIT advance would evade
 * the CPU/PIT ratio that this firmware test actually exercises. */
static lib_i32 app_5170_test_model_339_refresh_post_loop_is_calibrated(void)
{
    static const lib_u8 program[] = {
        0x32u, 0xdbu, 0x33u, 0xc9u, 0x90u,
        0xe4u, 0x61u, 0xa8u, 0x10u, 0xe1u, 0xfau,
        0xe4u, 0x61u, 0xa8u, 0x10u, 0xe0u, 0xfau,
        0xfeu, 0xcbu, 0x75u, 0xf0u, 0xf4u
    };
    const ibmpc_machine_runtime_config config = {
        .bios_count = 2u
    };
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed = 0;

    if (app_5170_test_create_5170(&config, &session) != LIB_STATUS_OK) return 1;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    failed = x86_core_base_machine_memory_write(view.core, 0x0500u, program,
        sizeof(program)) != LIB_STATUS_OK ||
        app_5170_test_model_339_prepare_refresh(view.core) != LIB_STATUS_OK ||
        x86_core_base_machine_run(view.core,
        (x86_core_base_machine_run_budget) {200000u, 0u}, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        x86_core_base_machine_debug_capture_cpu_snapshot(view.core,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK ||
        (cpu.ecx & 0xffffu) < 0xf600u;
    if (failed) lib_c_printf("MODEL339-REFRESH:CX=%04X:EIP=%04X:reason=%u\n",
        (unsigned int)(cpu.ecx & 0xffffu), (unsigned int)cpu.eip, result.reason);
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

/* The IBM 5170 POST's 106 check writes AA55h to the adjacent byte-wide DMA
 * page latches at 82h/83h, then reads them back as individual bytes.  This
 * is a CPU-to-Core board path check, not a firmware shortcut. */
static lib_i32 app_5170_test_model_339_dma_page_word_io_is_converted(void)
{
    static const lib_u8 program[] = {
        0xb8u, 0x55u, 0xaau, 0xe7u, 0x82u,
        0xe4u, 0x82u, 0x86u, 0xc4u, 0xe4u, 0x83u, 0xf4u
    };
    const ibmpc_machine_runtime_config config = {
        .bios_count = 2u
    };
    x86_core_base_machine_run_result result = {0};
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = { [X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0500u }
    };
    lib_u32 eax = 0u;
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed = 0;

    if (app_5170_test_create_5170(&config, &session) != LIB_STATUS_OK) return 1;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    failed = x86_core_base_machine_memory_write(view.core, 0x0500u, program,
        sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(view.core, &entry) !=
        LIB_STATUS_OK || x86_core_base_machine_run(view.core, (x86_core_base_machine_run_budget) {64u, 0u},
        &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        x86_core_base_machine_debug_read_register(view.core,
            X86_CORE_BASE_CPU_DEBUG_EAX, &eax) != LIB_STATUS_OK || (eax & 0xffffu) != 0x55aau;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

static lib_i32 app_5170_test_model_339_external_rom_route(void)
{
    lib_u8 even[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES];
    lib_u8 odd[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES];
    lib_u8 video[512] = {0x55u, 0xaau, 1u};
    ibmpc_machine_runtime_assets assets;
    const ibmpc_machine_runtime_config config = {
        .bios_count = 2u
    };
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_u8 observed[2] = {0};
    lib_i32 failed;

    app_5170_test_support_ibm_5170_assets(&assets, even, odd);
    even[0u] = 0x12u;
    odd[0u] = 0x34u;
    assets.video = (ibmpc_machine_runtime_asset_bytes) { video, sizeof(video) };
    if (app_5170_test_support_create_5170_from_assets(&config, &assets, &session) != LIB_STATUS_OK) return 1;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    failed = view.construction->firmware_provider == LIB_NULL ||
        x86_core_base_machine_memory_read(view.core, 0x000f0000u, observed,
            sizeof(observed)) != LIB_STATUS_OK || observed[0u] != 0x12u ||
            observed[1u] != 0x34u ||
        x86_core_base_machine_memory_read(view.core, 0x000c0000u, observed,
            sizeof(observed)) != LIB_STATUS_OK || observed[0u] != 0x55u ||
            observed[1u] != 0xaau;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

lib_i32 main(void)
{
    const lib_i32 selected = app_5170_test_model_339_selected_contract();
    const lib_i32 floppy = app_5170_test_model_339_floppy_contract();
    const lib_i32 refresh = app_5170_test_model_339_refresh_polling_is_live();
    const lib_i32 refresh_post = app_5170_test_model_339_refresh_post_loop_is_calibrated();
    const lib_i32 dma_word_io = app_5170_test_model_339_dma_page_word_io_is_converted();
    const lib_i32 rom = app_5170_test_model_339_external_rom_route();
    lib_i32 failed = selected || floppy || refresh || refresh_post || dma_word_io || rom;

    if (failed) return 1;
    lib_c_printf("MY5170:COMPOSITION:OK\n");
    return 0;
}
