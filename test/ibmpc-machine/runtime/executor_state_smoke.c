#include "lib/types/atomic_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-machine/runtime/control.h"

int main(void)
{
    ibmpc_machine_runtime_executor_state control = {0};
    ibmpc_machine_runtime_executor_state *state = &control;

    lib_atomic_i32_initialize(&state->active, LIB_FALSE);
    lib_atomic_i32_initialize(&state->reset_requested, LIB_FALSE);
    if (ibmpc_machine_runtime_executor_state_is_active(state)) goto failed;
    ibmpc_machine_runtime_executor_state_request_reset(state);
    if (!ibmpc_machine_runtime_executor_state_take_reset(state) ||
        ibmpc_machine_runtime_executor_state_take_reset(state) ||
        ibmpc_machine_runtime_executor_state_is_active(state)) goto failed;
    ibmpc_machine_runtime_executor_state_start(state);
    if (!ibmpc_machine_runtime_executor_state_is_active(state)) goto failed;
    ibmpc_machine_runtime_executor_state_request_reset(state);
    if (!ibmpc_machine_runtime_executor_state_take_reset(state) ||
        ibmpc_machine_runtime_executor_state_take_reset(state)) goto failed;
    ibmpc_machine_runtime_executor_state_request_reset(state);
    ibmpc_machine_runtime_executor_state_start(state);
    if (!ibmpc_machine_runtime_executor_state_take_reset(state)) goto failed;
    ibmpc_machine_runtime_executor_state_request_reset(state);
    ibmpc_machine_runtime_executor_state_stop(state);
    if (ibmpc_machine_runtime_executor_state_is_active(state) ||
        ibmpc_machine_runtime_executor_state_take_reset(state)) goto failed;
    lib_c_printf("EXECUTOR-STATE:OK\n");
    return 0;

failed:
    return 1;
}
