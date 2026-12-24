#ifndef X86_CORE_BASE_MACHINE_PORT_WORDS_INTERFACE_H
#define X86_CORE_BASE_MACHINE_PORT_WORDS_INTERFACE_H

#include "x86-core-base/machine/port_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Optional equivalent of count consecutive 16-bit reads into plain RAM.
 * The route owner must decline without side effects or complete all words
 * in order. No intermediate callbacks or changes to memory routing. */
typedef lib_bool (*x86_core_base_machine_read_words)(void *owner, lib_u8 *destination,
    lib_u32 count);

lib_status x86_core_base_machine_bind_port_words(x86_core_base_machine_context *machine, lib_u16 port,
    void *owner, x86_core_base_machine_read_words read);

#ifdef __cplusplus
}
#endif
#endif
