#ifndef RUNOS_MACHINE_DRIVER_H
#define RUNOS_MACHINE_DRIVER_H

#include "lib/types/atomic.h"
#include "lib/base/sync_interface.h"
#include "emulator/machine/machine_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct runos_heartbeat {
    lib_u64 frequency;
    lib_u64 anchor;
    lib_u64 active_counts;
    lib_u64 target_ticks;
    lib_u64 beats;
    lib_bool enabled;
    lib_status status;
} runos_heartbeat;

/* Private driver state. Only stop, boot status and the wake event cross executor ownership. */
typedef struct runos_engine {
    x86_core_machine *core;
    base_sync_event *wake;
    lib_atomic_i32 stop;
    lib_atomic_i32 boot_halted;
    emulator_machine_executor_callback callback;
    void *callback_context;
    lib_bool halted;
    runos_heartbeat clock;
} runos_engine;

void runos_heartbeat_set(runos_heartbeat *clock, lib_bool enabled);
lib_u32 runos_wait_ms(const runos_heartbeat *clock);
lib_status runos_settle(runos_heartbeat *clock, x86_core_machine *core);
void runos_deadline(void *context, lib_u64 now,
    x86_core_machine_attachment_deadline_observation *out);
void runos_advance(void *context, lib_u64 ticks, lib_u64 due);
emulator_machine_driver runos_driver(runos_engine *engine);

#endif
