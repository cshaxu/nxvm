#ifndef MYPC110_PRODUCT_CONTEXT_H
#define MYPC110_PRODUCT_CONTEXT_H

#include "nxvm-machine/runtime/construction_interface.h"
#include "app-mypc110/product_card.h"

typedef struct mypc110_product_context {
    ibmpc_product_extensions standard;
    emulator_product_help_row help[8];
    mypc110_product_cards cards;
    void *plan;
} mypc110_product_context;

#endif
