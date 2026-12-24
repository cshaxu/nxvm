#ifndef NXVM_HARDWARE_TEST_BOARD_XT_SUPPORT_BOOT_FIXTURE_INTERFACE_H
#define NXVM_HARDWARE_TEST_BOARD_XT_SUPPORT_BOOT_FIXTURE_INTERFACE_H
#include "nxvm-hardware/board-xt/xt_ppi_keyboard_interface.h"
#include "nxvm-hardware/chips/ppi8255/ppi8255_interface.h"

lib_status nxvm_hardware_test_board_xt_support_xt_boot_ppi_output(const nxvm_hardware_board_xt_ppi_keyboard *keyboard,
    lib_u8 selector, x86_ppi8255_pins *pins);
lib_bool nxvm_hardware_test_board_xt_support_xt_boot_byte_ready(const nxvm_hardware_board_xt_ppi_keyboard *keyboard);
#endif
