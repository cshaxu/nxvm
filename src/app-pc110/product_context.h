#ifndef APP_PC110_PRODUCT_CONTEXT_H
#define APP_PC110_PRODUCT_CONTEXT_H

#include "ibmpc-product/extensions_interface.h"
#include "ibmpc-machine/runtime/construction_interface.h"
#include "app-pc110/product_card.h"

typedef struct app_pc110_product_context {
    ibmpc_product_extensions standard;
    emulator_product_help_row help[8];
    app_pc110_product_cards cards;
    void *plan;
} app_pc110_product_context;

#endif
