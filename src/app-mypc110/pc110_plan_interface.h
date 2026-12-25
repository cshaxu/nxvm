#ifndef APP_MYPC110_PLAN_INTERFACE_H
#define APP_MYPC110_PLAN_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"
#include "nxvm-machine/runtime/construction_interface.h"

typedef struct app_mypc110_product_context app_mypc110_product_context;

/* PC110 consumes the generic immutable asset views, but its 256 KiB BIOS and
 * 1 MiB Kanji font retain their App-local layout and mapping semantics. */
lib_status app_mypc110_machine_construction_create(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets,
    nxvm_machine_runtime_construction *out_construction);
lib_status app_mypc110_machine_attach_product(void *context,
    nxvm_machine_runtime_construction *construction);
lib_status app_mypc110_machine_release_cards(app_mypc110_product_context *context);
/* Called after executor shutdown; failure retains the stream for retry. */
lib_status app_mypc110_machine_close_audio(app_mypc110_product_context *context);

#endif
