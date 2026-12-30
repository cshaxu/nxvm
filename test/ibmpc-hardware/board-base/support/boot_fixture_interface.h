#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_BOOT_FIXTURE_INTERFACE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_BOOT_FIXTURE_INTERFACE_H
#include "controller_fixture_interface.h"
#include "composition_fixture_interface.h"
#include "../../chips/video/support/register_fixture_interface.h"
#include "ibmpc-hardware/board-base/vadp_interface.h"
#include "ibmpc-hardware/chips/ppi8255/ppi8255_interface.h"

/* Diagnostic operations do not clock, reset or perform guest I/O. The
 * component owner reads its actual handles; callers receive copied values. */
lib_status ibmpc_hardware_test_board_base_support_boot_video(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_chips_video_bus_observation *observation);
lib_u8 ibmpc_hardware_test_board_base_support_boot_pit_output(const ibmpc_hardware_board_base_state *board,
    lib_u8 channel);
lib_u8 ibmpc_hardware_test_board_base_support_boot_fdc_dor(const ibmpc_hardware_board_base_state *board);
void ibmpc_hardware_test_board_base_support_boot_bind_fdc_observer(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_fdc_terminal_observation_provider *provider);
ibmpc_hardware_chips_dma8237_signals ibmpc_hardware_test_board_base_support_boot_dma_signals(const ibmpc_hardware_board_base_state *board,
    lib_u8 controller);
lib_bool ibmpc_hardware_test_board_base_support_boot_bat_ready(const ibmpc_hardware_board_base_state *board);
lib_bool ibmpc_hardware_test_board_base_support_boot_keyboard_irq(const ibmpc_hardware_board_base_state *board);
lib_status ibmpc_hardware_test_board_base_support_boot_keyboard_repeat(const ibmpc_hardware_board_base_state *board,
    lib_u64 *ticks);
lib_status ibmpc_hardware_test_board_base_support_boot_ppi_output(const ibmpc_hardware_board_base_state *board,
    lib_u8 selector, ibmpc_hardware_chips_ppi8255_pins *pins);
lib_status ibmpc_hardware_test_board_base_support_boot_xt_keyboard_event(const ibmpc_hardware_board_base_state *board,
    lib_u64 *ticks);
lib_bool ibmpc_hardware_test_board_base_support_boot_xt_byte_ready(const ibmpc_hardware_board_base_state *board);
lib_u8 ibmpc_hardware_test_board_base_support_boot_pic_mask(const ibmpc_hardware_board_base_state *board);
lib_bool ibmpc_hardware_test_board_base_support_boot_refresh_request(ibmpc_hardware_board_base_state *board,
    lib_u8 *address);
ibmpc_hardware_board_base_controller_timing_rule ibmpc_hardware_test_board_base_support_boot_pit_rule(
    const ibmpc_hardware_board_base_state *board);

lib_u32 ibmpc_hardware_test_board_base_support_boot_raster_phase(const ibmpc_hardware_board_base_state *board);
lib_bool ibmpc_hardware_test_board_base_support_boot_capture_registers(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_test_chips_video_support_registers *registers);

#endif
