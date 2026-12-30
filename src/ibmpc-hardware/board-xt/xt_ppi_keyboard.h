#ifndef IBMPC_HARDWARE_BOARD_XT_PPI_KEYBOARD_H
#define IBMPC_HARDWARE_BOARD_XT_PPI_KEYBOARD_H
#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/board-xt/xt_ppi_keyboard_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "ibmpc-hardware/chips/ppi8255/ppi8255_interface.h"

/* This owner models the selected IBM XT 8255A Mode-0 board attachment.  It is
 * intentionally not a generic 8255 abstraction: unselected Mode-1/2 board
 * wiring would otherwise become invented guest behavior. */
struct ibmpc_hardware_board_xt_ppi_keyboard {
    ibmpc_hardware_board_xt_ppi_keyboard_config config;
    ibmpc_hardware_board_xt_ppi_irq_line irq;
    void *irq_owner;
    ibmpc_hardware_chips_ppi8255_device *ppi;
    lib_u8 current_byte;
    lib_bool byte_ready;
    lib_bool irq1_asserted;
    lib_bool io_check_asserted;
    lib_bool ram_parity_asserted;
    lib_bool nmi_signaled;
    ibmpc_hardware_board_xt_ppi_nmi_request nmi_request;
    void *nmi_owner;
    ibmpc_hardware_board_xt_ppi_speaker_update speaker_update;
    void *speaker_owner;
    lib_bool (*timer_output)(void *owner);
    void *timer_output_owner;
    ibmpc_hardware_board_xt_ppi_line_observer line_observer;
    void *line_observer_owner;
    ibmpc_hardware_board_xt_ppi_byte_released byte_released;
    void *byte_released_owner;
};

lib_status ibmpc_hardware_board_xt_ppi_keyboard_initialize(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    const ibmpc_hardware_board_xt_ppi_keyboard_config *config, x86_core_base_machine_context *machine);
void ibmpc_hardware_board_xt_ppi_keyboard_finalize(ibmpc_hardware_board_xt_ppi_keyboard *keyboard);

#endif
