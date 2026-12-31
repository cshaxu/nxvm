#ifndef X86_CORE_WHP_OBSERVATION_INTERFACE_H
#define X86_CORE_WHP_OBSERVATION_INTERFACE_H

#include "x86-core-base/executor_interface.h"

struct x86_core_base_machine_context;
typedef lib_u32 (*x86_core_whp_interval)(const struct x86_core_base_machine_context *, lib_u64);

/* Stopped observation only. */
lib_bool x86_core_whp_take_clean(x86_core_base_executor *executor,
    lib_u32 address, lib_uptr backing, lib_size bytes);

#endif
