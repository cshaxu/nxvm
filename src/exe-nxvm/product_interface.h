#ifndef EXE_NXVM_PRODUCT_INTERFACE_H
#define EXE_NXVM_PRODUCT_INTERFACE_H

#include "exe-nxvm/config_interface.h"

#include "emulator/session/session_interface.h"

lib_bool exe_nxvm_pause(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out);
lib_i32 exe_nxvm_product_launch(const nxvm_backend_descriptor *backend,
    exe_nxvm_config *config, const char *build_timestamp);

#endif
