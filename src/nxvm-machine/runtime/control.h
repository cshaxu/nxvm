#ifndef NXVM_MACHINE_RUNTIME_CONTROL_H
#define NXVM_MACHINE_RUNTIME_CONTROL_H
#include "lib/types/atomic_interface.h"
#include "lib/types/scalar_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nxvm_machine_runtime_executor_state {
    lib_atomic_i32 active;
    lib_atomic_i32 reset_requested;
} nxvm_machine_runtime_executor_state;

void nxvm_machine_runtime_executor_state_start(nxvm_machine_runtime_executor_state *state);
void nxvm_machine_runtime_executor_state_stop(nxvm_machine_runtime_executor_state *state);
void nxvm_machine_runtime_executor_state_request_reset(nxvm_machine_runtime_executor_state *state);
lib_bool nxvm_machine_runtime_executor_state_take_reset(nxvm_machine_runtime_executor_state *state);
lib_bool nxvm_machine_runtime_executor_state_is_active(const nxvm_machine_runtime_executor_state *state);

void nxvm_machine_runtime_control_start(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_control_reset(nxvm_machine_runtime_instance *machine);
void nxvm_machine_runtime_control_stop(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_control_reset_at_boundary(nxvm_machine_runtime_instance *machine);
void nxvm_machine_runtime_control_refresh_debug(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_control_initialize(nxvm_machine_runtime_instance *machine);
void nxvm_machine_runtime_control_finalize(nxvm_machine_runtime_instance *machine);

#ifdef __cplusplus
}
#endif

#endif
