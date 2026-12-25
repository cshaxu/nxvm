#ifndef APP_MYPC110_PRODUCT_CONTEXT_H
#define APP_MYPC110_PRODUCT_CONTEXT_H

#include "ibmpc-product/extensions_interface.h"
#include "nxvm-machine/runtime/construction_interface.h"
#include "app-mypc110/product_card.h"

typedef struct app_mypc110_product_context {
    ibmpc_product_extensions standard;
    emulator_product_help_row help[8];
    app_mypc110_product_cards cards;
    void *plan;
} app_mypc110_product_context;

#endif
