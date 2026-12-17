#ifndef MYPC110_PLAN_INTERFACE_H
#define MYPC110_PLAN_INTERFACE_H

#include "x86-nxvm/machine/input_interface.h"
#include "x86-nxvm/machine/construction_interface.h"

typedef struct mypc110_product_context mypc110_product_context;

/* PC110 consumes the generic immutable asset views, but its 256 KiB BIOS and
 * 1 MiB Kanji font retain their App-local layout and mapping semantics. */
lib_status mypc110_machine_construction_create(const x86_nxvm_machine_config *config,
    const x86_nxvm_machine_assets *assets,
    x86_nxvm_machine_construction *out_construction);
lib_status mypc110_machine_attach_product(void *context,
    x86_nxvm_machine_construction *construction);
lib_status mypc110_machine_release_cards(mypc110_product_context *context);
/* Called after executor shutdown; failure retains the stream for retry. */
lib_status mypc110_machine_close_audio(mypc110_product_context *context);

#endif
