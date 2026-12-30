#include "ibmpc-hardware/chips/xtkeyboard/xtkeyboard_interface.h"
#include "ibmpc-hardware/board-base/xt_binding_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "../board-xt/controller_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "x86-core-base/machine/debug_interface.h"

static lib_i32 ibmpc_hardware_test_board_base_xt_ppi_keyboard_path(void)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI,
        .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
        .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x0060u, 0x0061u, 0x0062u, 0x0063u, 1u,
            0x0du, 0x02u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_u32 value = 0u;
    lib_u8 scan_set = 0u;
    ibmpc_hardware_board_base_speaker_observation speaker;
    lib_u8 output;
    lib_u8 lines;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0064u, &value) !=
        LIB_STATUS_UNSUPPORTED;
    failed |= !failed && ibmpc_hardware_board_base_keyboard_get_native_scan_set(board,
        &scan_set) != LIB_STATUS_OK;
    failed |= !failed && scan_set != IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_SCAN_SET_1;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0062u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x0du;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x08u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0062u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x02u;
    failed |= !failed && (ibmpc_hardware_board_base_get_speaker_observation(board, &speaker) !=
        LIB_STATUS_OK || !speaker.configured || speaker.timer_gate ||
        speaker.data_enabled || speaker.output);
    failed |= !failed && (x86_core_base_machine_bus_write(machine, 0x0061u, 0x02u) !=
        LIB_STATUS_OK || ibmpc_hardware_board_base_get_speaker_observation(board, &speaker) !=
        LIB_STATUS_OK || speaker.timer_gate || !speaker.data_enabled ||
        speaker.output != speaker.timer_output);
    failed |= !failed && (x86_core_base_machine_bus_write(machine, 0x0061u, 0x03u) !=
        LIB_STATUS_OK || ibmpc_hardware_board_base_get_speaker_observation(board, &speaker) !=
        LIB_STATUS_OK || !speaker.timer_gate || !speaker.data_enabled);
    /* PB0 gates counting, not the AND input: low OUT2 stays low with PB0=0. */
    for (output = 0u; output < 2u && !failed; ++output) {
        failed |= x86_core_base_machine_bus_write(machine, 0x0043u, 0xb0u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_bus_write(machine, 0x0042u, 1u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_bus_write(machine, 0x0042u, 0u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_bus_write(machine, 0x0061u, 1u) != LIB_STATUS_OK;
        if (output != 0u) ibmpc_hardware_chips_pit825x_advance(board->shared_pit, 2u);
        failed |= ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 2u) != (output != 0u);
        for (lines = 0u; lines < 4u && !failed; ++lines) {
            failed |= x86_core_base_machine_bus_write(machine, 0x0061u, lines) != LIB_STATUS_OK;
            failed |= ibmpc_hardware_board_base_get_speaker_observation(board, &speaker) != LIB_STATUS_OK;
            failed |= speaker.timer_gate != ((lines & 1u) != 0u) ||
                speaker.data_enabled != ((lines & 2u) != 0u) ||
                speaker.timer_output != (output != 0u) ||
                speaker.output != (output != 0u && (lines & 2u) != 0u);
            failed |= x86_core_base_machine_bus_read(machine, 0x0062u, &value) != LIB_STATUS_OK;
            failed |= value != (0x0du | (output != 0u ? 0x20u : 0u));
        }
    }
    /* Mode-set clears driven PB; writes while PB is input drive no speaker. */
    failed |= !failed && (x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) !=
        LIB_STATUS_OK || ibmpc_hardware_board_base_get_speaker_observation(board, &speaker) !=
        LIB_STATUS_OK || speaker.timer_gate || speaker.data_enabled || speaker.output);
    failed |= !failed && (x86_core_base_machine_bus_write(machine, 0x0063u, 0x9bu) !=
        LIB_STATUS_OK || x86_core_base_machine_bus_write(machine, 0x0061u, 0x03u) !=
        LIB_STATUS_OK || ibmpc_hardware_board_base_get_speaker_observation(board, &speaker) !=
        LIB_STATUS_OK || speaker.timer_gate || speaker.data_enabled || speaker.output);
    failed |= !failed && (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_get_speaker_observation(board, &speaker) != LIB_STATUS_OK ||
        !speaker.configured || speaker.timer_gate || speaker.data_enabled ||
        speaker.output);
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0063u, &value) !=
        LIB_STATUS_UNSUPPORTED;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x98u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x01u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0062u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x01u;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_xt_ppi_keyboard_receive_device_byte(
        board->xt_ppi_keyboard, 0x1eu) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0060u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x1eu;
    /* IBM's IRQ handler clears the PPI shift register through PB7; reading
     * PA alone must not create a second consumption rule. */
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0060u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x1eu;
    /* An input PB latch cannot acknowledge the external shift register. */
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x9bu) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0xc0u) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) != LIB_STATUS_OK;
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x0060u, &value) != LIB_STATUS_OK || value != 0x1eu);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0xc0u) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_FALSE);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_FALSE);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_xt_ppi_keyboard_receive_device_byte(
        board->xt_ppi_keyboard, 0x9eu) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0060u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x9eu;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0xc0u) !=
        LIB_STATUS_OK;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_xt_ppi_does_not_change_at_8042(void)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u)
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_u32 value = 0u;
    lib_u8 scan_set = 0u;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0064u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_keyboard_get_native_scan_set(board,
        &scan_set) != LIB_STATUS_OK;
    failed |= !failed && scan_set != IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_SCAN_SET_2;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_xt_ppi_parity_nmi_path(void)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI,
        .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
        .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x0060u, 0x0061u, 0x0062u, 0x0063u, 1u, 0u, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_u32 value = 0u;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) !=
        LIB_STATUS_OK;
    /* PB4/PB5 are active-low parity/I/O-check enables. A live PC7 status line
     * remains observable while PB4 suppresses its NMI request. */
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x30u) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_set_xt_ppi_fault_input(board,
        IBMPC_HARDWARE_BOARD_XT_PPI_FAULT_RAM_PARITY, LIB_TRUE) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_machine_fixture_nmi_prepare(machine);
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0062u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x80u;
    failed |= !failed && ibmpc_hardware_test_board_base_machine_fixture_nmi_execute(machine, LIB_FALSE);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x20u) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_nmi(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && ibmpc_hardware_test_board_base_machine_fixture_nmi_execute(machine, LIB_TRUE);
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x30u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_set_nmi_mask(machine, LIB_TRUE) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_set_xt_ppi_fault_input(board,
        IBMPC_HARDWARE_BOARD_XT_PPI_FAULT_IO_CHECK, LIB_TRUE) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_machine_fixture_nmi_prepare(machine);
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0062u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x40u;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x10u) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_machine_fixture_nmi_execute(machine, LIB_FALSE);
    failed |= !failed && x86_core_base_machine_set_nmi_mask(machine, LIB_FALSE) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_machine_fixture_nmi_execute(machine, LIB_TRUE);
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0062u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

/* Exact BAT/repeat/serial boundaries drive the real keyboard input. The
 * separate deadline case below verifies Machine-to-Board clock delivery. */
static lib_i32 ibmpc_hardware_test_board_base_xt_keyboard_reset_bat_path(void)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI,
        .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
        .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x0060u, 0x0061u, 0x0062u, 0x0063u, 1u, 0u, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_time_observation time_observation;
    lib_u32 value = 0u;
    const lib_u8 full_fifo[16] = {
        0x10u, 0x11u, 0x12u, 0x13u, 0x14u, 0x15u, 0x16u, 0x17u,
        0x18u, 0x19u, 0x1au, 0x1bu, 0x1cu, 0x1du, 0x1eu, 0x1fu
    };
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) !=
        LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 12499u);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) !=
        LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 300300u);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_FALSE);
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) !=
        LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 12500u);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_capture_time_observation(machine,
        &time_observation) != LIB_STATUS_OK;
    failed |= !failed && !time_observation.next_deadline_valid;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 300000u);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_FALSE);
    failed |= !failed && x86_core_base_machine_capture_time_observation(machine,
        &time_observation) != LIB_STATUS_OK;
    failed |= !failed && (!time_observation.next_deadline_valid ||
        time_observation.next_deadline_tick != time_observation.elapsed_ticks + 60u);
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 300u);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0060u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0xaau;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0xc0u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_keyboard_receive_native_byte(board, 0x1eu) !=
        LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 300u);
    failed |= !failed && x86_core_base_machine_bus_read(machine, 0x0060u, &value) !=
        LIB_STATUS_OK;
    failed |= !failed && value != 0x1eu;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x00u) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_keyboard_receive_native_bytes(board, full_fifo,
        sizeof(full_fifo)) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_keyboard_receive_native_byte(board, 0x20u) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0xc0u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) != LIB_STATUS_OK;
    for (lib_size index = 0u; index < 16u && !failed; ++index) {
        if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 260u);
        failed |= x86_core_base_machine_bus_read(machine, 0x0060u, &value) != LIB_STATUS_OK;
        failed |= value != (index == 15u ? 0xffu : full_fifo[index]);
        failed |= x86_core_base_machine_bus_write(machine, 0x0061u, 0xc0u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) != LIB_STATUS_OK;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_xt_keyboard_repeat_path(void)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI,
        .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
        .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x60u, 0x61u, 0x62u, 0x63u, 1u, 0u, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_time_observation observation;
    lib_u32 value = 0u;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x63u, 0x99u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x61u, 0x40u) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_keyboard_receive_native_byte(board, 0x1eu) != LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 260u);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x60u, &value) != LIB_STATUS_OK || value != 0x1eu);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x61u, 0xc0u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x61u, 0x40u) != LIB_STATUS_OK;
    /* Nominal L2 repeat delay uses the same guest clock as the serial edges. */
    failed |= !failed && x86_core_base_machine_capture_time_observation(machine, &observation) != LIB_STATUS_OK;
    failed |= !failed && (!observation.next_deadline_valid ||
        observation.next_deadline_tick != observation.elapsed_ticks + 499740u);
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 499739u);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_FALSE);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_FALSE);
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 1u);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_FALSE);
    failed |= !failed && x86_core_base_machine_capture_time_observation(machine, &observation) != LIB_STATUS_OK;
    failed |= !failed && (!observation.next_deadline_valid ||
        observation.next_deadline_tick != observation.elapsed_ticks + 60u);
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 260u);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_TRUE);
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x60u, &value) != LIB_STATUS_OK || value != 0x1eu);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x61u, 0xc0u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x61u, 0x40u) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_keyboard_receive_native_byte(board, 0x9eu) != LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 260u);
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x60u, &value) != LIB_STATUS_OK || value != 0x9eu);
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x61u, 0xc0u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x61u, 0x40u) != LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 100000u);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_FALSE);
    failed |= !failed && ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_FALSE);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_xt_keyboard_refused_completion(lib_bool bat,
    lib_bool reset_pending, lib_bool mode_release)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI,
        .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
        .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x0060u, 0x0061u, 0x0062u, 0x0063u, 1u, 0u, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_u32 value = 0u;
    lib_u64 deadline = 0u;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) != LIB_STATUS_OK;
    if (bat) {
        if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 12500u);
    }
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) != LIB_STATUS_OK;
    /* Occupy the board latch independently of the frame under test. */
    failed |= !failed && ibmpc_hardware_board_xt_ppi_keyboard_receive_device_byte(
        board->xt_ppi_keyboard, 0x1eu) != LIB_STATUS_OK;
    if (bat) {
        if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 300000u);
    } else {
        failed |= !failed && ibmpc_hardware_board_base_keyboard_receive_native_byte(board, 0x9eu) != LIB_STATUS_OK;
    }
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 260u);
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x0060u, &value) != LIB_STATUS_OK || value != 0x1eu);
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 25u);
    /* A refused completed frame cannot acquire another 255 serial bits. */
    failed |= !failed && ibmpc_hardware_chips_xtkeyboard_ticks_until_event(
        board->xt_keyboard, &deadline) != LIB_STATUS_UNSUPPORTED;
    if (reset_pending) {
        failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) != LIB_STATUS_OK;
    }
    /* PB7 acknowledgement while PB6 holds the clock cannot deliver a byte. */
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x80u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x00u) != LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 1u);
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x0060u, &value) != LIB_STATUS_OK || value != 0u);
    if (mode_release) {
        failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x9bu) != LIB_STATUS_OK;
    }
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) != LIB_STATUS_OK;
    if (mode_release) {
        failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x0060u, &value) != LIB_STATUS_OK || value != 0u);
        failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0063u, 0x99u) != LIB_STATUS_OK;
        /* Mode-set clears PB, so the input-mode write cannot release clock. */
        failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x0060u, &value) != LIB_STATUS_OK || value != 0u);
        failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) != LIB_STATUS_OK;
    }
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x0060u, &value) != LIB_STATUS_OK ||
        value != (reset_pending ? 0u : bat ? 0xaau : 0x9eu));
    /* Once accepted, neither clock advance nor another clear duplicates it. */
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0xc0u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0061u, 0x40u) != LIB_STATUS_OK;
    if (!failed) ibmpc_hardware_chips_xtkeyboard_advance(board->xt_keyboard, 10000u);
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x0060u, &value) != LIB_STATUS_OK || value != 0u);
    if (failed) lib_c_printf("XT refused completion failed: BAT=%u reset=%u\n", bat, reset_pending);
    x86_core_base_machine_destroy(machine);
    return failed;
}

typedef struct ibmpc_hardware_test_board_base_xt_teardown_observation {
    lib_bool pit_stopped;
    lib_bool speaker_after_pit;
    lib_u32 speaker_calls;
} ibmpc_hardware_test_board_base_xt_teardown_observation;

static void ibmpc_hardware_test_board_base_xt_teardown_pit_output(void *owner, lib_u8 asserted)
{
    ibmpc_hardware_test_board_base_xt_teardown_observation *observation = owner;
    if (!asserted) observation->pit_stopped = LIB_TRUE;
}

static void ibmpc_hardware_test_board_base_xt_teardown_speaker(void *owner, lib_u8 gate, lib_u8 data)
{
    ibmpc_hardware_test_board_base_xt_teardown_observation *observation = owner;
    (void)gate;
    (void)data;
    ++observation->speaker_calls;
    if (observation->pit_stopped) observation->speaker_after_pit = LIB_TRUE;
}

static lib_i32 ibmpc_hardware_test_board_base_xt_teardown_order(void)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = (2u * 1024u * 1024u),
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI,
        .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
        .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x60u, 0x61u, 0x62u, 0x63u, 1u, 0u, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_test_board_base_xt_teardown_observation observation = {0};
    lib_u32 before;
    lib_i32 failed = ibmpc_hardware_board_base_create(&configuration, &machine, &board) != LIB_STATUS_OK;

    if (failed) return failed;
    /* Mode 2 starts high: PIT destruction must deliver the final low edge. */
    failed |= ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 3u, 0xb4u) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 2u, 2u) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_pit825x_write_register(board->shared_pit, 2u, 0u) != LIB_STATUS_OK;
    failed |= !ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, 2u);
    ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 2u, ibmpc_hardware_test_board_base_xt_teardown_pit_output, &observation);
    ibmpc_hardware_board_xt_ppi_keyboard_bind_speaker(board->xt_ppi_keyboard,
        ibmpc_hardware_test_board_base_xt_teardown_speaker, &observation);
    before = observation.speaker_calls;
    x86_core_base_machine_destroy(machine);
    failed |= observation.speaker_calls != before + 1u ||
        !observation.pit_stopped || observation.speaker_after_pit;
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_xt_keyboard_deadline_path(void)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI,
        .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
        .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x60u, 0x61u, 0x62u, 0x63u, 1u, 0u, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_time_observation time = {0};
    lib_u8 advanced = LIB_FALSE;
    lib_u32 value = 0u;
    lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x63u, 0x99u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x61u, 0x40u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_keyboard_receive_native_byte(board, 0x1eu) != LIB_STATUS_OK;

    /* Each advance is selected by the real serial source, not an arbitrary
     * test tick. The full byte must reach the PPI through the Board callback. */
    for (lib_u32 edge = 0u; edge < 16u && !failed && time.elapsed_ticks < 260u; ++edge) {
        failed = x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK ||
            !time.next_deadline_valid || time.next_deadline_tick <= time.elapsed_ticks ||
            time.next_deadline_tick > 260u ||
            ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_FALSE) ||
            x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK ||
            !advanced || x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK;
    }
    if (!failed) failed = time.elapsed_ticks != 260u ||
        ibmpc_hardware_test_board_xt_xt_ppi_expect_byte_ready(board->xt_ppi_keyboard, LIB_TRUE) ||
        ibmpc_hardware_test_board_xt_xt_ppi_expect_irq1(board->xt_ppi_keyboard, LIB_TRUE) ||
        x86_core_base_machine_bus_read(machine, 0x60u, &value) != LIB_STATUS_OK || value != 0x1eu;
    x86_core_base_machine_destroy(machine);
    return failed;
}

int main(void)
{
    if (ibmpc_hardware_test_board_base_xt_teardown_order() || ibmpc_hardware_test_board_base_xt_ppi_keyboard_path() ||
        ibmpc_hardware_test_board_base_xt_ppi_does_not_change_at_8042() ||
        ibmpc_hardware_test_board_base_xt_ppi_parity_nmi_path() ||
        ibmpc_hardware_test_board_base_xt_keyboard_deadline_path() ||
        ibmpc_hardware_test_board_base_xt_keyboard_reset_bat_path() ||
        ibmpc_hardware_test_board_base_xt_keyboard_repeat_path() ||
        ibmpc_hardware_test_board_base_xt_keyboard_refused_completion(LIB_FALSE, LIB_FALSE, LIB_FALSE) ||
        ibmpc_hardware_test_board_base_xt_keyboard_refused_completion(LIB_TRUE, LIB_FALSE, LIB_FALSE) ||
        ibmpc_hardware_test_board_base_xt_keyboard_refused_completion(LIB_FALSE, LIB_TRUE, LIB_FALSE) ||
        ibmpc_hardware_test_board_base_xt_keyboard_refused_completion(LIB_TRUE, LIB_TRUE, LIB_FALSE) ||
        ibmpc_hardware_test_board_base_xt_keyboard_refused_completion(LIB_FALSE, LIB_FALSE, LIB_TRUE) ||
        ibmpc_hardware_test_board_base_xt_keyboard_refused_completion(LIB_TRUE, LIB_FALSE, LIB_TRUE)) return 1;
    lib_c_printf("XT-PPI-KEYBOARD:OK\n");
    lib_c_printf("XT-IRQ1-RESET:OK\n");
    lib_c_printf("NO-8042-ALIAS:OK\n");
    lib_c_printf("XT-PPI-PARITY:OK\n");
    lib_c_printf("XT-KEYBOARD-BAT:OK\n");
    return 0;
}
