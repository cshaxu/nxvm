#ifndef DLL_RUNOS_NETWORK_LINK_INTERFACE_H
#define DLL_RUNOS_NETWORK_LINK_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef struct dll_runos_network_options {
    unsigned count;
    char source[2][16];
    int routed;
} dll_runos_network_options;

/* Host module ABI v1. All calls and callbacks run on the Machine thread.
 * Buffers are borrowed only until the call returns. */
typedef void (*dll_runos_network_receive)(void *owner, const lib_u8 *frame, lib_u32 bytes);
typedef struct dll_runos_network_link {
    void *context;
    void (*send)(void *context, const lib_u8 *frame, lib_u32 bytes);
    int (*service)(void *context);
    int (*reset)(void *context);
    void (*close)(void *context);
} dll_runos_network_link;

typedef int (*dll_runos_network_open)(dll_runos_network_link *link, unsigned index,
    const char *source, void *wake, dll_runos_network_receive receive, void *owner);

#endif
