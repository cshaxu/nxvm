#ifndef X86_CORE_MACHINE_PORT_INTERFACE_H
#define X86_CORE_MACHINE_PORT_INTERFACE_H
#include "lib/types/types_interface.h"



#ifdef __cplusplus
extern "C" {
#endif

typedef struct x86_core_machine x86_core_machine;

typedef lib_status (*x86_core_machine_port_read_provider)(
    void *owner,
    lib_u16 port,
    lib_u64 tick,
    lib_u32 *out_value);

typedef lib_status (*x86_core_machine_port_write_provider)(
    void *owner,
    lib_u16 port,
    lib_u8 access_bytes,
    lib_u32 value);

typedef struct x86_core_machine_port_provider {
    x86_core_machine_port_read_provider read;
    x86_core_machine_port_write_provider write;
} x86_core_machine_port_provider;

/* Read tick is the Core guest time at dispatch, copied unchanged to each
 * byte lane and wired-OR contributor. A provider must not derive another
 * clock. Write access_bytes is 1, 2 or 4 for an unsplit access, or 1 for
 * each split eight-bit lane. Values and provider errors are not transformed.
 * Writes consume their settled device state.
 * The Core owns route storage. The caller retains each callback context until
 * its routes are removed or the machine is destroyed. */
typedef struct x86_core_machine_port_route {
    lib_u16 address;
    x86_core_machine_port_read_provider read;
    x86_core_machine_port_write_provider write;
    void *owner;
    lib_bool wired_or_read;
    /* Exclusive end of a bank of eight-bit latches. A wide access wholly
     * inside this bank calls the same provider once per consecutive lane. */
    lib_u16 byte_lane_end;
} x86_core_machine_port_route;

/* Optional equivalent of count consecutive 16-bit reads into plain RAM.
 * The route owner must decline without side effects or complete all words
 * in order. No intermediate callbacks or changes to memory routing. */
typedef lib_bool (*x86_core_machine_read_words)(void *owner, lib_u8 *destination,
    lib_u32 count);

lib_status x86_core_machine_bind_port_words(x86_core_machine *machine, lib_u16 port,
    void *owner, x86_core_machine_read_words read);

/* All routes are installed or none are. Route order is observable only for
 * explicit wired-OR contributors to an already installed read route. */
lib_status x86_core_machine_install_port_routes(
    x86_core_machine *machine,
    const x86_core_machine_port_route *routes,
    lib_size count);

/* Construction rollback or teardown only, with execution stopped. Removes
 * only routes published with this owner token. */
lib_status x86_core_machine_remove_port_routes(x86_core_machine *machine,
    const void *owner);

lib_status x86_core_machine_install_port_provider(
    x86_core_machine *machine,
    lib_u16 first,
    lib_u16 last,
    const x86_core_machine_port_provider *provider,
    void *owner);

lib_status x86_core_machine_bus_read(
    x86_core_machine *machine,
    lib_u16 port,
    lib_u32 *out_value);

lib_status x86_core_machine_bus_write(
    x86_core_machine *machine,
    lib_u16 port,
    lib_u32 value);

#ifdef __cplusplus
}
#endif

#endif
