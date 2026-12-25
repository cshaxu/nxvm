#ifndef IBMPC_PRODUCT_COMMAND_H
#define IBMPC_PRODUCT_COMMAND_H

#include "ibmpc-product/command_extensions_interface.h"
#include "x86-debug/product/debug_interface.h"

struct emulator_session_command_provider;

typedef struct ibmpc_product_command_context {
    emulator_machine *machine;
    x86_debug *debug;
    lib_bool debug_active;
    char debug_prompt[X86_DEBUG_PROMPT_CAPACITY];
    ibmpc_product_command_extensions extensions;
} ibmpc_product_command_context;

lib_status ibmpc_product_command_initialize(ibmpc_product_command_context *command,
    emulator_product_monitor_provider *monitor, struct emulator_session_command_provider *provider);
void ibmpc_product_command_dispose(ibmpc_product_command_context *command);

#endif
