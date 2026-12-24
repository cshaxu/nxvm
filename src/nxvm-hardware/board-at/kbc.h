/* Copyright 2012-2014 Neko. */

#ifndef NXVM_HARDWARE_BOARD_AT_KBC_H
#define NXVM_HARDWARE_BOARD_AT_KBC_H

#ifdef __cplusplus
extern "C" {
#endif
#include "nxvm-hardware/board-at/kbc_interface.h"
#include "nxvm-hardware/chips/ps2mouse/ps2mouse_interface.h"
#include "nxvm-hardware/chips/keyboard/keyboard_interface.h"
#include "nxvm-hardware/chips/kbc8042/kbc8042_interface.h"

#include "x86-core-base/machine/port_interface.h"

typedef struct nxvm_hardware_board_at_kbc_connect {
    nxvm_hardware_chips_ps2mouse_device *aux_device;
    nxvm_hardware_chips_keyboard_device *keyboard;
    nxvm_hardware_board_at_kbc_irq_line irq;
    void *irq_context;
    void (*set_a20)(void *context, lib_bool enabled);
    void *a20_context;
    void (*request_reset)(void *context);
    void *reset_context;
    nxvm_hardware_board_at_kbc_command_extension command_extension;
    void *command_extension_context;
} nxvm_hardware_board_at_kbc_connect;

struct nxvm_hardware_board_at_kbc {
    nxvm_hardware_chips_kbc8042_device *chip;
    nxvm_hardware_board_at_kbc_connect connect;
};

lib_status nxvm_hardware_board_at_kbc_initialize(nxvm_hardware_board_at_kbc *controller, x86_core_base_machine_context *machine);
void nxvm_hardware_board_at_kbc_finalize(nxvm_hardware_board_at_kbc *controller);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
