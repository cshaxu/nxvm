#ifndef IBMPC_MACHINE_RUNTIME_CONTROL_H
#define IBMPC_MACHINE_RUNTIME_CONTROL_H
#include "lib/types/atomic_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ibmpc_machine_runtime_executor_state {
    lib_atomic_i32 active;
    lib_atomic_i32 reset_requested;
} ibmpc_machine_runtime_executor_state;

void ibmpc_machine_runtime_executor_state_start(ibmpc_machine_runtime_executor_state *state);
void ibmpc_machine_runtime_executor_state_stop(ibmpc_machine_runtime_executor_state *state);
void ibmpc_machine_runtime_executor_state_request_reset(ibmpc_machine_runtime_executor_state *state);
lib_bool ibmpc_machine_runtime_executor_state_take_reset(ibmpc_machine_runtime_executor_state *state);
lib_bool ibmpc_machine_runtime_executor_state_is_active(const ibmpc_machine_runtime_executor_state *state);

void ibmpc_machine_runtime_control_start(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_control_reset(ibmpc_machine_runtime_instance *machine);
void ibmpc_machine_runtime_control_stop(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_control_reset_at_boundary(ibmpc_machine_runtime_instance *machine);
void ibmpc_machine_runtime_control_refresh_debug(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_control_initialize(ibmpc_machine_runtime_instance *machine);
void ibmpc_machine_runtime_control_finalize(ibmpc_machine_runtime_instance *machine);

#ifdef __cplusplus
}
#endif

#endif
