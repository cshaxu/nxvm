#ifndef APP_PC110_PLAN_INTERFACE_H
#define APP_PC110_PLAN_INTERFACE_H

#include "ibmpc-machine/runtime/input_interface.h"
#include "ibmpc-machine/runtime/construction_interface.h"

typedef struct app_pc110_product_context app_pc110_product_context;

/* PC110 consumes the generic immutable asset views, but its 256 KiB BIOS and
 * 1 MiB Kanji font retain their App-local layout and mapping semantics. */
lib_status app_pc110_machine_construction_create(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets,
    ibmpc_machine_runtime_construction *out_construction);
lib_status app_pc110_machine_attach_product(void *context,
    ibmpc_machine_runtime_construction *construction);
lib_status app_pc110_machine_release_cards(app_pc110_product_context *context);
/* Called after executor shutdown; failure retains the stream for retry. */
lib_status app_pc110_machine_close_audio(app_pc110_product_context *context);

#endif
