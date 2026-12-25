#ifndef IBMPC_PRODUCT_EXTENSIONS_H
#define IBMPC_PRODUCT_EXTENSIONS_H

#include "ibmpc-product/command_extensions_interface.h"
#include "ibmpc-product/hotkey_policy_interface.h"

typedef struct ibmpc_product_extensions {
    ibmpc_product_command_extensions command;
    ibmpc_product_hotkey_extensions hotkey;
} ibmpc_product_extensions;

#endif
