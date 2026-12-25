#ifndef IBMPC_PRODUCT_FLOPPY_INTERFACE_H
#define IBMPC_PRODUCT_FLOPPY_INTERFACE_H

#include "ibmpc-product/command_extensions_interface.h"

enum { IBMPC_PRODUCT_FLOPPY_HELP_COUNT = 2 };

/* Copy into the product's command extensions only for machines with drive A. */
extern const ibmpc_product_command_extensions ibmpc_product_floppy;

#endif
