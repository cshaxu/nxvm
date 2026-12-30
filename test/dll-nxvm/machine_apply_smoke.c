#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "support/profile_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "../ibmpc-hardware/board-base/support/composition_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "../ibmpc-hardware/board-base/support/cmos_fixture_interface.h"
#include "support/rom/session_assets_interface.h"

static lib_i32 dll_nxvm_test_default_pc_at_fdd_format_is_valid(
    ibmpc_machine_runtime_floppy_format format, lib_u16 cylinders,
    lib_u16 sectors, lib_u8 cmos_type)
{
    ibmpc_machine_runtime_config config = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_u32 port_b;
    lib_u32 next_port_b;
    lib_u32 tick;
    lib_u64 first_tick = 0u;
    lib_u16 checksum = 0u;
    lib_u8 index;
    lib_u8 observed_type;
    lib_i32 valid = 0;

    config.floppy_format = format;
    if (dll_nxvm_test_support_rom_default_pc_at_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) goto done;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    observed_type = ibmpc_hardware_test_board_base_support_cmos_read_register(view.board,
        IBMPC_HARDWARE_BOARD_BASE_RTC_TYPE_DISK_FLOPPY);
    if (ibmpc_machine_test_runtime_support_session_floppy_info(session).geometry.cylinders != cylinders || ibmpc_machine_test_runtime_support_session_floppy_info(session).geometry.heads != 2u ||
        ibmpc_machine_test_runtime_support_session_floppy_info(session).geometry.sectors_per_track != sectors || ibmpc_machine_test_runtime_support_session_floppy_info(session).geometry.bytes_per_sector != 512u ||
        observed_type != cmos_type) {
        lib_c_printf("FDD setup format=%u cmos=%02x expected=%02x\n",
            (lib_u32)format, (lib_u32)observed_type, (lib_u32)cmos_type);
        goto done;
    }
    for (index = 0x10u; index < 0x2eu; ++index) {
        checksum = (lib_u16)(checksum +
            ibmpc_hardware_test_board_base_support_cmos_read_register(view.board, index));
    }
    if (ibmpc_hardware_test_board_base_support_cmos_read_register(view.board, 0x2eu) !=
            (lib_u8)(checksum >> 8u) ||
        ibmpc_hardware_test_board_base_support_cmos_read_register(view.board, 0x2fu) !=
            (lib_u8)checksum) {
        goto done;
    }
    if (x86_core_base_machine_get_elapsed_ticks(view.core, &first_tick) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(view.core, 0x0061u, &port_b) !=
        LIB_STATUS_OK) {
        goto done;
    }
    for (tick = 0u; tick < 200u; ++tick) {
        lib_u8 advanced = LIB_FALSE;
        lib_u64 elapsed = 0u;

        if (x86_core_base_machine_advance_to_next_deadline(view.core,
                &advanced) != LIB_STATUS_OK || !advanced ||
            x86_core_base_machine_get_elapsed_ticks(view.core, &elapsed) != LIB_STATUS_OK ||
            elapsed - first_tick > 200u ||
            x86_core_base_machine_bus_read(view.core, 0x0061u, &next_port_b) !=
                LIB_STATUS_OK) {
            goto done;
        }
        if ((port_b & 0x10u) != (next_port_b & 0x10u)) break;
    }
    if (tick == 200u) goto done;
    valid = 1;
done:
    return ibmpc_machine_runtime_destroy(session) == LIB_STATUS_OK && valid;
}

static lib_i32 dll_nxvm_test_default_pc_at_80186_refresh_polling_is_live(void)
{
    static const lib_u8 program[] = {
        0xb4u, 0x10u, 0xe4u, 0x61u, 0x24u, 0x10u,
        0x3au, 0xc4u, 0x74u, 0xf8u, 0xf4u
    };
    ibmpc_machine_runtime_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80186
    };
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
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
    lib_u32 port_b;
    lib_u32 tick;
    lib_u64 first_tick = 0u;
    lib_i32 failed = 0;

    if (dll_nxvm_test_support_rom_default_pc_at_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) {
        ibmpc_machine_runtime_destroy(session);
        return 0;
    }
    if (x86_core_base_machine_get_elapsed_ticks(ibmpc_machine_test_runtime_support_session_observe(session).core, &first_tick) != LIB_STATUS_OK) {
        ibmpc_machine_runtime_destroy(session);
        return 0;
    }
    for (tick = 0u; tick < 200u; ++tick) {
        lib_u8 advanced = LIB_FALSE;
        lib_u64 elapsed = 0u;
        if (x86_core_base_machine_bus_read(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x0061u, &port_b) !=
                LIB_STATUS_OK) {
            failed = 1;
            break;
        }
        if ((port_b & 0x10u) == 0u) break;
        if (x86_core_base_machine_advance_to_next_deadline(ibmpc_machine_test_runtime_support_session_observe(session).core,
                &advanced) != LIB_STATUS_OK || !advanced ||
            x86_core_base_machine_get_elapsed_ticks(ibmpc_machine_test_runtime_support_session_observe(session).core, &elapsed) != LIB_STATUS_OK ||
            elapsed - first_tick > 200u) {
            failed = 1;
            break;
        }
    }
    if (!failed && (tick == 200u || x86_core_base_machine_memory_write(ibmpc_machine_test_runtime_support_session_observe(session).core,
            0x0500u, program, sizeof(program)) != LIB_STATUS_OK)) {
        failed = 1;
    }
    if (!failed) {
        failed = x86_core_base_machine_debug_patch_registers(ibmpc_machine_test_runtime_support_session_observe(session).core,
            &entry) != LIB_STATUS_OK || x86_core_base_machine_run(ibmpc_machine_test_runtime_support_session_observe(session).core,
            (x86_core_base_machine_run_budget) {1000u, 0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
    }
    return ibmpc_machine_runtime_destroy(session) == LIB_STATUS_OK && !failed;
}

lib_i32 main(void)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    ibmpc_hardware_test_board_base_support_composition_observation board;
    if (dll_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    board = ibmpc_hardware_test_board_base_support_capture_composition(view.board);
    if (!ibmpc_machine_test_runtime_support_session_active(session) || view.construction->profile.context == LIB_NULL ||
        board.fdc.dor_port != 0x03f2u ||
        board.fdc.status_port != 0x03f4u ||
        board.fdc.data_port != 0x03f5u ||
        board.fdc.direction_port != 0x03f7u ||
        board.fdc.irq != 6u ||
        board.fdc.dma_channel != 2u ||
        board.fdc.ready_mask != 0x0fu) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    if (ibmpc_hardware_test_board_base_support_cmos_read_register(ibmpc_machine_test_runtime_support_session_observe(session).board, IBMPC_HARDWARE_BOARD_BASE_RTC_EQUIPMENT) !=
            0x21u || ibmpc_hardware_test_board_base_support_cmos_read_register(ibmpc_machine_test_runtime_support_session_observe(session).board, IBMPC_HARDWARE_BOARD_BASE_RTC_BASEMEM_LSB) != 0x7fu ||
        ibmpc_hardware_test_board_base_support_cmos_read_register(ibmpc_machine_test_runtime_support_session_observe(session).board, IBMPC_HARDWARE_BOARD_BASE_RTC_BASEMEM_MSB) != 0x02u) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    if (ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK) return 1;
    if (!dll_nxvm_test_default_pc_at_fdd_format_is_valid(IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_360K,
            40u, 9u, 0x10u) ||
        !dll_nxvm_test_default_pc_at_fdd_format_is_valid(IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_720K,
            80u, 9u, 0x30u) ||
        !dll_nxvm_test_default_pc_at_fdd_format_is_valid(IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1200K,
            80u, 15u, 0x20u) ||
        !dll_nxvm_test_default_pc_at_fdd_format_is_valid(IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K,
            80u, 18u, 0x40u)) {
        return 1;
    }
    if (!dll_nxvm_test_default_pc_at_80186_refresh_polling_is_live()) return 1;
    lib_c_printf("DEFAULT-PC-AT-APPLY:OK\n");
    return 0;
}
