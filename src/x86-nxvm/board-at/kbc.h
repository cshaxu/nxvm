/* Copyright 2012-2014 Neko. */

#ifndef X86_NXVM_BOARD_KBC_H
#define X86_NXVM_BOARD_KBC_H

#ifdef __cplusplus
extern "C" {
#endif
#include "x86-nxvm/board-at/kbc_interface.h"
#include "x86-nxvm/chips/ps2mouse/ps2mouse_interface.h"
#include "x86-nxvm/chips/keyboard/keyboard_interface.h"
#include "x86-nxvm/chips/kbc8042/kbc8042_interface.h"

#include "x86-core-base/machine/port_interface.h"

typedef struct t_kbc_connect {
    x86_ps2_mouse *aux_device;
    x86_keyboard *keyboard;
    x86_nxvm_board_kbc_irq_line irq;
    void *irq_context;
    void (*set_a20)(void *context, lib_bool enabled);
    void *a20_context;
    void (*request_reset)(void *context);
    void *reset_context;
    x86_nxvm_board_kbc_command_extension command_extension;
    void *command_extension_context;
} t_kbc_connect;

struct t_kbc {
    x86_kbc8042 *chip;
    t_kbc_connect connect;
};

lib_status x86_nxvm_board_kbc_initialize(t_kbc *controller, x86_core_machine *machine);
void x86_nxvm_board_kbc_finalize(t_kbc *controller);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
