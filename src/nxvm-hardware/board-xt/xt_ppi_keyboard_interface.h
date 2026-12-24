#ifndef NXVM_HARDWARE_BOARD_XT_PPI_KEYBOARD_INTERFACE_H
#define NXVM_HARDWARE_BOARD_XT_PPI_KEYBOARD_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct nxvm_hardware_board_xt_ppi_keyboard nxvm_hardware_board_xt_ppi_keyboard;
typedef enum nxvm_hardware_board_xt_ppi_fault_input {
    NXVM_HARDWARE_BOARD_XT_PPI_FAULT_IO_CHECK = 0,
    NXVM_HARDWARE_BOARD_XT_PPI_FAULT_RAM_PARITY = 1
} nxvm_hardware_board_xt_ppi_fault_input;

typedef struct nxvm_hardware_board_xt_ppi_keyboard_config {
    lib_u16 port_a;
    lib_u16 port_b;
    lib_u16 port_c;
    lib_u16 control_port;
    lib_u8 irq;
    /* PB3 selects the low/high system-board DIP electrical nibble. */
    lib_u8 switches_low;
    lib_u8 switches_high;
} nxvm_hardware_board_xt_ppi_keyboard_config;

typedef lib_u8 (*nxvm_hardware_board_xt_ppi_nmi_request)(void *owner);
typedef void (*nxvm_hardware_board_xt_ppi_irq_line)(void *owner, lib_bool asserted);
typedef void (*nxvm_hardware_board_xt_ppi_speaker_update)(void *owner,
    lib_u8 timer_gate, lib_u8 data_enabled);
typedef void (*nxvm_hardware_board_xt_ppi_line_observer)(void *owner,
    lib_u8 clock_held, lib_u8 clear_asserted);
typedef void (*nxvm_hardware_board_xt_ppi_byte_released)(void *owner);

/* Serialized Mode-0 board attachment, not a generic 8255 chip. Creation
 * publishes all four Core port routes atomically. Composition owns the IRQ
 * lease and supplies its line sink. All sink contexts outlive this handle;
 * destroy only after dispatch has stopped, including construction rollback. */
lib_i32 nxvm_hardware_board_xt_ppi_keyboard_config_is_valid(
    const nxvm_hardware_board_xt_ppi_keyboard_config *config);
lib_status nxvm_hardware_board_xt_ppi_keyboard_create(
    const nxvm_hardware_board_xt_ppi_keyboard_config *config, x86_core_base_machine_context *machine,
    nxvm_hardware_board_xt_ppi_keyboard **out_keyboard);
void nxvm_hardware_board_xt_ppi_keyboard_destroy(nxvm_hardware_board_xt_ppi_keyboard *keyboard);
void nxvm_hardware_board_xt_ppi_keyboard_bind_irq(nxvm_hardware_board_xt_ppi_keyboard *keyboard,
    nxvm_hardware_board_xt_ppi_irq_line irq, void *owner);
void nxvm_hardware_board_xt_ppi_keyboard_bind_nmi(nxvm_hardware_board_xt_ppi_keyboard *keyboard,
    nxvm_hardware_board_xt_ppi_nmi_request request, void *owner);
void nxvm_hardware_board_xt_ppi_keyboard_bind_speaker(nxvm_hardware_board_xt_ppi_keyboard *keyboard,
    nxvm_hardware_board_xt_ppi_speaker_update update, void *owner);
/* Borrowed PIT channel-2 OUT input for PC5; the context outlives this handle.
 * Sampled during serialized port reads, never a second timer state. */
void nxvm_hardware_board_xt_ppi_keyboard_bind_timer_output(nxvm_hardware_board_xt_ppi_keyboard *keyboard,
    lib_bool (*output)(void *owner), void *owner);
void nxvm_hardware_board_xt_ppi_keyboard_bind_keyboard_observer(
    nxvm_hardware_board_xt_ppi_keyboard *keyboard, nxvm_hardware_board_xt_ppi_line_observer observer,
    void *owner, nxvm_hardware_board_xt_ppi_byte_released released);
void nxvm_hardware_board_xt_ppi_keyboard_reset(nxvm_hardware_board_xt_ppi_keyboard *keyboard);
lib_status nxvm_hardware_board_xt_ppi_keyboard_set_fault_input(
    nxvm_hardware_board_xt_ppi_keyboard *keyboard, nxvm_hardware_board_xt_ppi_fault_input input,
    lib_i32 asserted);
void nxvm_hardware_board_xt_ppi_keyboard_refresh_nmi(nxvm_hardware_board_xt_ppi_keyboard *keyboard);
lib_status nxvm_hardware_board_xt_ppi_keyboard_receive_device_byte(
    nxvm_hardware_board_xt_ppi_keyboard *keyboard, lib_u8 native_byte);
#endif
