#ifndef EMULATOR_PRODUCT_MACHINE_INTERFACE_H
#define EMULATOR_PRODUCT_MACHINE_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "emulator/machine/machine_interface.h"
#include "emulator/session/session_interface.h"

/* An App composes this opaque machine lifetime before entering Emulator
 * Product. The neutral shell neither reads configuration nor constructs the
 * private machine; it only creates Emulator around the complete driver and
 * releases this owned value after Emulator has stopped. */
typedef struct emulator_product_machine {
    void *machine;
    emulator_machine_driver driver;
    lib_status (*bind)(void *machine, emulator_machine *emulator);
    lib_status (*destroy)(void *machine);
    /* Required for initial STOPPED and subsequent completions. The product
     * maps facts without dispatching lifecycle work. Context may be null. */
    emulator_session_machine_state (*map_state)(void *context,
        emulator_machine_state state);
    void *state_context;
} emulator_product_machine;

#endif
