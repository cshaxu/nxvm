#ifndef DLL_PC110_PRODUCT_CONTEXT_H
#define DLL_PC110_PRODUCT_CONTEXT_H

#include "ibmpc-product/extensions_interface.h"
#include "ibmpc-machine/runtime/construction_interface.h"
#include "dll-pc110/product_card.h"

typedef struct dll_pc110_product_context {
    ibmpc_product_extensions standard;
    emulator_product_help_row help[8];
    dll_pc110_product_cards cards;
    void *plan;
} dll_pc110_product_context;

#endif
