#include "boot_fixture_interface.h"
#include "ibmpc-hardware/board-xt/xt_ppi_keyboard.h"

lib_status ibmpc_hardware_test_board_xt_support_xt_boot_ppi_output(const ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    lib_u8 selector, ibmpc_hardware_chips_ppi8255_pins *pins)
{
    return ibmpc_hardware_chips_ppi8255_output(keyboard->ppi, selector, pins);
}

lib_bool ibmpc_hardware_test_board_xt_support_xt_boot_byte_ready(const ibmpc_hardware_board_xt_ppi_keyboard *keyboard)
{
    return keyboard->byte_ready;
}
