#ifndef APP_MYRAIDENII_PRODUCT_COMPOSITION_INTERFACE_H
#define APP_MYRAIDENII_PRODUCT_COMPOSITION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "app-myraidenii/product/config_interface.h"

/* Product constructs the one Board/Machine aggregate, then transfers its
 * public driver to Emulator Product for the sole Session/UI/execution route. */
lib_i32 app_myraidenii_product_run(const app_myraidenii_product_config *config, const char *build_timestamp);

#endif
