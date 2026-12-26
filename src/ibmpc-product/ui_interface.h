#ifndef IBMPC_PRODUCT_UI_H
#define IBMPC_PRODUCT_UI_H

#include "kvm/session/session_interface.h"

/* App has already interpreted its configuration. Product sees only the
 * choices required to compose Emulator Session/UI; this is not an Emulator UI
 * instance and Product remains its sole creator. */
typedef struct ibmpc_product_ui_options {
    lib_bool console_control;
    /* Leave delivery and both hotkey registries zero. Presentation binds
     * delivery and Entry fills both registries from the standard hotkeys
     * and product extensions. */
    kvm_session_options kvm;
} ibmpc_product_ui_options;

#endif
