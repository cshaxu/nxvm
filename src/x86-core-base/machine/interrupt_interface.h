#ifndef X86_CORE_BASE_MACHINE_INTERRUPT_INTERFACE_H
#define X86_CORE_BASE_MACHINE_INTERRUPT_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"

typedef struct x86_core_base_machine_interrupt_message {
    lib_u8 vector;
    lib_u8 destination;
    lib_bool logical;
    lib_bool lowest_priority;
    lib_bool level;
} x86_core_base_machine_interrupt_message;

/* Optional single local controller input. The owner lives until device
 * finalization. Take one committed request before VP entry. A failed
 * delivery faults the run, never replay a consumed edge. EOI refers
 * only to a level request. Both calls run on the executor thread. */
typedef struct x86_core_base_machine_interrupt_source {
    void *owner;
    lib_bool (*take)(void *owner, x86_core_base_machine_interrupt_message *message);
    void (*eoi)(void *owner, lib_u8 vector);
} x86_core_base_machine_interrupt_source;

/* Bind once during configuration. A backend without a local
 * controller reports UNSUPPORTED. Reset retains the binding. */
lib_status x86_core_base_machine_bind_interrupt_source(x86_core_base_machine_context *machine,
    const x86_core_base_machine_interrupt_source *source);

#endif
