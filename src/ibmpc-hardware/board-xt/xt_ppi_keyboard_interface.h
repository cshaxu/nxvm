#ifndef IBMPC_HARDWARE_BOARD_XT_PPI_KEYBOARD_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_XT_PPI_KEYBOARD_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct ibmpc_hardware_board_xt_ppi_keyboard ibmpc_hardware_board_xt_ppi_keyboard;
typedef enum ibmpc_hardware_board_xt_ppi_fault_input {
    IBMPC_HARDWARE_BOARD_XT_PPI_FAULT_IO_CHECK = 0,
    IBMPC_HARDWARE_BOARD_XT_PPI_FAULT_RAM_PARITY = 1
} ibmpc_hardware_board_xt_ppi_fault_input;

typedef struct ibmpc_hardware_board_xt_ppi_keyboard_config {
    lib_u16 port_a;
    lib_u16 port_b;
    lib_u16 port_c;
    lib_u16 control_port;
    lib_u8 irq;
    /* PB3 selects the low/high system-board DIP electrical nibble. */
    lib_u8 switches_low;
    lib_u8 switches_high;
} ibmpc_hardware_board_xt_ppi_keyboard_config;

typedef lib_u8 (*ibmpc_hardware_board_xt_ppi_nmi_request)(void *owner);
typedef void (*ibmpc_hardware_board_xt_ppi_irq_line)(void *owner, lib_bool asserted);
typedef void (*ibmpc_hardware_board_xt_ppi_speaker_update)(void *owner,
    lib_u8 timer_gate, lib_u8 data_enabled);
typedef void (*ibmpc_hardware_board_xt_ppi_line_observer)(void *owner,
    lib_u8 clock_held, lib_u8 clear_asserted);
typedef void (*ibmpc_hardware_board_xt_ppi_byte_released)(void *owner);

/* Serialized Mode-0 board attachment, not a generic 8255 chip. Creation
 * publishes all four Core port routes atomically. Composition owns the IRQ
 * lease and supplies its line sink. All sink contexts outlive this handle;
 * destroy only after dispatch has stopped, including construction rollback. */
lib_i32 ibmpc_hardware_board_xt_ppi_keyboard_config_is_valid(
    const ibmpc_hardware_board_xt_ppi_keyboard_config *config);
lib_status ibmpc_hardware_board_xt_ppi_keyboard_create(
    const ibmpc_hardware_board_xt_ppi_keyboard_config *config, x86_core_base_machine_context *machine,
    ibmpc_hardware_board_xt_ppi_keyboard **out_keyboard);
void ibmpc_hardware_board_xt_ppi_keyboard_destroy(ibmpc_hardware_board_xt_ppi_keyboard *keyboard);
void ibmpc_hardware_board_xt_ppi_keyboard_bind_irq(ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    ibmpc_hardware_board_xt_ppi_irq_line irq, void *owner);
void ibmpc_hardware_board_xt_ppi_keyboard_bind_nmi(ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    ibmpc_hardware_board_xt_ppi_nmi_request request, void *owner);
void ibmpc_hardware_board_xt_ppi_keyboard_bind_speaker(ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    ibmpc_hardware_board_xt_ppi_speaker_update update, void *owner);
/* Borrowed PIT channel-2 OUT input for PC5; the context outlives this handle.
 * Sampled during serialized port reads, never a second timer state. */
void ibmpc_hardware_board_xt_ppi_keyboard_bind_timer_output(ibmpc_hardware_board_xt_ppi_keyboard *keyboard,
    lib_bool (*output)(void *owner), void *owner);
void ibmpc_hardware_board_xt_ppi_keyboard_bind_keyboard_observer(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard, ibmpc_hardware_board_xt_ppi_line_observer observer,
    void *owner, ibmpc_hardware_board_xt_ppi_byte_released released);
void ibmpc_hardware_board_xt_ppi_keyboard_reset(ibmpc_hardware_board_xt_ppi_keyboard *keyboard);
lib_status ibmpc_hardware_board_xt_ppi_keyboard_set_fault_input(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard, ibmpc_hardware_board_xt_ppi_fault_input input,
    lib_i32 asserted);
void ibmpc_hardware_board_xt_ppi_keyboard_refresh_nmi(ibmpc_hardware_board_xt_ppi_keyboard *keyboard);
lib_status ibmpc_hardware_board_xt_ppi_keyboard_receive_device_byte(
    ibmpc_hardware_board_xt_ppi_keyboard *keyboard, lib_u8 native_byte);
#endif
