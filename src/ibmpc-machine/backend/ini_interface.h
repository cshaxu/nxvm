#ifndef IBMPC_MACHINE_BACKEND_INI_INTERFACE_H
#define IBMPC_MACHINE_BACKEND_INI_INTERFACE_H
#include "lib/types/scalar_interface.h"

#include "ibmpc-machine/backend/request_interface.h"

/* Join a directory and a literal file name. Inputs are terminated, distinct
 * from the output. Insufficient space leaves the destination unchanged. */
lib_bool ibmpc_machine_backend_ini_join(lib_u8 *destination, lib_size capacity,
    const lib_u8 *directory, const lib_u8 *value);

typedef struct ibmpc_machine_backend_settings {
    const char *section;
    const char *memory;
    const char *path[2u * IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT];
    const char *mode[2u * IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT];
} ibmpc_machine_backend_settings;

/* Values borrow the validated document until apply returns. */
lib_status ibmpc_machine_backend_ini_set(ibmpc_machine_backend_settings *settings,
    const char *key, const char *value);
lib_status ibmpc_machine_backend_ini_apply(const ibmpc_machine_backend_settings *settings,
    const char *name, const char *anchor, ibmpc_machine_backend_request *out_request);

#endif
