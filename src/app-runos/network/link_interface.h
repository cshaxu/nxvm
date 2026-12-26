#ifndef APP_RUNOS_NETWORK_LINK_INTERFACE_H
#define APP_RUNOS_NETWORK_LINK_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef struct app_runos_network_options {
    unsigned count;
    char source[2][16];
    int routed;
} app_runos_network_options;

/* Host module ABI v1. All calls and callbacks run on the Machine thread.
 * Buffers are borrowed only until the call returns. */
typedef void (*app_runos_network_receive)(void *owner, const lib_u8 *frame, lib_u32 bytes);
typedef struct app_runos_network_link {
    void *context;
    void (*send)(void *context, const lib_u8 *frame, lib_u32 bytes);
    int (*service)(void *context);
    int (*reset)(void *context);
    void (*close)(void *context);
} app_runos_network_link;

typedef int (*app_runos_network_open)(app_runos_network_link *link, unsigned index,
    const char *source, void *wake, app_runos_network_receive receive, void *owner);

#endif
