#include "../nxvm-machine/runtime/support/session_checks_interface.h"
#include "support/profile_interface.h"
#include "nxvm-hardware/board-base/pc_at_rom_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include <stdio.h>

#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "../nxvm-hardware/board-base/composition/bus_fixture_interface.h"
#include "../nxvm-hardware/board-base/support/cmos_fixture_interface.h"
#include "nxvm-hardware/chips/rtc146818/rtc146818_interface.h"
#include "support/rom/session_assets_interface.h"

static void app_nxvm_test_cmos_write(x86_core_base_machine_context *core, lib_u8 reg, lib_u8 value)
{
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0070u, reg);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0071u, value);
}

static lib_u8 app_nxvm_test_cmos_read(x86_core_base_machine_context *core, lib_u8 reg)
{
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0070u, reg);
    return (lib_u8)nxvm_hardware_test_board_base_composition_machine_fixture_read_bus(core, 0x0071u);
}

static void app_nxvm_test_initialize_pic(x86_core_base_machine_context *core)
{
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0020u, 0x11u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0021u, 0x08u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0021u, 0x04u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0021u, 0x01u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x00a0u, 0x11u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x00a1u, 0x70u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x00a1u, 0x02u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x00a1u, 0x01u);
}

static lib_i32 app_nxvm_test_default_at_cmos_seed_is_loaded(void)
{
    lib_u8 seed[NXVM_MACHINE_RUNTIME_CMOS_SEED_BYTES] = {0};
    nxvm_machine_runtime_config config = {0};
    nxvm_machine_runtime_assets assets;
    nxvm_machine_runtime_instance *session = LIB_NULL;
    lib_u16 checksum = 0u;
    lib_size index;
    lib_i32 failed = 0;

    for (index = 0x0eu; index < NXVM_MACHINE_RUNTIME_CMOS_SEED_BYTES; ++index) {
        seed[index] = (lib_u8)(0xa5u ^ index);
    }
    /* A session seed owns the whole board-NVRAM image, not just vendor bytes.
     * Supply a valid AT checksum exactly as an external .cmos asset would. */
    for (index = 0x10u; index < 0x2eu; ++index) {
        checksum = (lib_u16)(checksum + seed[index]);
    }
    seed[0x2eu] = ((lib_u8)(checksum >> 8u));
    seed[0x2fu] = ((lib_u8)(checksum));
    app_nxvm_test_support_rom_default_pc_at_assets(&assets,
        (lib_u8[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES]) {0});
    /* The helper's ROM array must outlive composition only; session copies it. */
    assets.cmos_seed = (nxvm_machine_runtime_asset_bytes) { seed, sizeof(seed) };
    config.bios_count = 1u;
    failed |= app_nxvm_test_support_machine_create_from_assets(&config, &assets, &session) != LIB_STATUS_OK ||
        session == LIB_NULL;
    if (!failed) {
        x86_core_base_machine_context *core = nxvm_machine_test_runtime_support_session_observe(session).core;

        for (index = 0x0eu; index < NXVM_MACHINE_RUNTIME_CMOS_SEED_BYTES; ++index) {
            failed |= app_nxvm_test_cmos_read(core, (lib_u8)index) != seed[index];
        }
    }
    failed |= nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

lib_i32 main(void)
{
    nxvm_machine_runtime_instance *session = LIB_NULL;
    x86_core_base_machine_context *core;
    lib_i32 failed = 0;

    if (app_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) return 1;
    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(session);
    core = view.core;
    if (!nxvm_machine_test_runtime_support_session_active(session)) failed = 1;
    app_nxvm_test_initialize_pic(core);

    if (app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_D) != NXVM_HARDWARE_CHIPS_RTC146818_REG_D_VRT) failed |= 0x0001;
    if (app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 0x00u) failed |= 0x0002;
    nxvm_hardware_test_board_base_support_cmos_advance(view.board, 50000u);
    if (app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 0x01u) failed |= 0x0004;

    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    nxvm_hardware_test_board_base_support_cmos_advance(view.board, 50000u);
    if (!nxvm_hardware_test_board_base_support_cmos_scan_interrupt(view.board)) failed |= 0x0008;
    if (nxvm_hardware_test_board_base_support_cmos_get_interrupt(view.board) != 0x70u) failed |= 0x0010;
    if ((app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) &
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF)) !=
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF)) failed |= 0x0020;
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x00a0u, 0x20u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0020u, 0x20u);
    if (nxvm_hardware_test_board_base_support_cmos_scan_interrupt(view.board)) failed |= 0x0040;

    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE);
    nxvm_hardware_test_board_base_support_cmos_advance(view.board, 50u);
    if (!nxvm_hardware_test_board_base_support_cmos_scan_interrupt(view.board) ||
        nxvm_hardware_test_board_base_support_cmos_get_interrupt(view.board) != 0x70u) failed |= 0x0080;
    if ((app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) &
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF)) !=
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF)) failed |= 0x0100;
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x00a0u, 0x20u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0020u, 0x20u);

    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, 0x11u);
    nxvm_hardware_test_board_base_support_cmos_advance(view.board, 100000u);
    if (app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 0x11u) failed |= 0x0200;
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H);

    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, 0x81u);
    if (app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) != 0x81u) failed |= 0x0400;

    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, 0x58u);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE, 0x00u);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, 0x00u);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 0x59u);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM, 0x00u);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM, 0x00u);
    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE);
    nxvm_hardware_test_board_base_support_cmos_advance(view.board, 50000u);
    if (!nxvm_hardware_test_board_base_support_cmos_scan_interrupt(view.board) ||
        nxvm_hardware_test_board_base_support_cmos_get_interrupt(view.board) != 0x70u) failed |= 0x0800;
    if ((app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) &
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF)) !=
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF)) failed |= 0x1000;
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x00a0u, 0x20u);
    nxvm_hardware_test_board_base_composition_machine_fixture_write_port(core, 0x0020u, 0x20u);

    app_nxvm_test_cmos_write(core, NXVM_HARDWARE_BOARD_BASE_RTC_EQUIPMENT, 0x5au);
    nxvm_hardware_test_board_base_support_cmos_reset(view.board);
    if (app_nxvm_test_cmos_read(core, NXVM_HARDWARE_BOARD_BASE_RTC_EQUIPMENT) != 0x5au) failed |= 0x2000;
    if (app_nxvm_test_cmos_read(core, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 0x59u) failed |= 0x4000;

    failed |= app_nxvm_test_default_at_cmos_seed_is_loaded();
    if (failed) {
        nxvm_hardware_test_board_base_support_cmos_report_failure(view.board, failed);
    }
    failed |= nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    puts("CMOS-RTC-PORT:OK");
    return 0;
}
