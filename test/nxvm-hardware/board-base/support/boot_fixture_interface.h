#ifndef TEST_BOARD_BOOT_FIXTURE_H
#define TEST_BOARD_BOOT_FIXTURE_H
#include "controller_fixture_interface.h"
#include "composition_fixture_interface.h"
#include "../../chips/video/support/register_fixture_interface.h"
#include "nxvm-hardware/board-base/vadp_interface.h"
#include "nxvm-hardware/chips/ppi8255/ppi8255_interface.h"

/* Diagnostic operations do not clock, reset or perform guest I/O. The
 * component owner reads its actual handles; callers receive copied values. */
lib_status test_board_boot_video(const nxvm_hardware_board_base_state *board,
    x86_video_bus_observation *observation);
lib_u8 test_board_boot_pit_output(const nxvm_hardware_board_base_state *board,
    lib_u8 channel);
lib_u8 test_board_boot_fdc_dor(const nxvm_hardware_board_base_state *board);
void test_board_boot_bind_fdc_observer(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_fdc_terminal_observation_provider *provider);
x86_dma_signals test_board_boot_dma_signals(const nxvm_hardware_board_base_state *board,
    lib_u8 controller);
lib_bool test_board_boot_bat_ready(const nxvm_hardware_board_base_state *board);
lib_bool test_board_boot_keyboard_irq(const nxvm_hardware_board_base_state *board);
lib_status test_board_boot_keyboard_repeat(const nxvm_hardware_board_base_state *board,
    lib_u64 *ticks);
lib_status test_board_boot_ppi_output(const nxvm_hardware_board_base_state *board,
    lib_u8 selector, x86_ppi8255_pins *pins);
lib_status test_board_boot_xt_keyboard_event(const nxvm_hardware_board_base_state *board,
    lib_u64 *ticks);
lib_bool test_board_boot_xt_byte_ready(const nxvm_hardware_board_base_state *board);
lib_u8 test_board_boot_pic_mask(const nxvm_hardware_board_base_state *board);
lib_bool test_board_boot_refresh_request(nxvm_hardware_board_base_state *board,
    lib_u8 *address);
nxvm_hardware_board_base_controller_timing_rule test_board_boot_pit_rule(
    const nxvm_hardware_board_base_state *board);

lib_u32 test_board_boot_raster_phase(const nxvm_hardware_board_base_state *board);
lib_bool test_board_boot_capture_registers(const nxvm_hardware_board_base_state *board,
    test_video_registers *registers);

#endif
