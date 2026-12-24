#include "lib/types/atomic_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "nxvm-machine/runtime/control.h"

int main(void)
{
    nxvm_machine_runtime_control_state control = {0};
    nxvm_machine_runtime_executor_state *state = &control.state;

    lib_atomic_i32_initialize(&state->active, LIB_FALSE);
    lib_atomic_i32_initialize(&state->reset_requested, LIB_FALSE);
    if (nxvm_machine_runtime_executor_state_is_active(state)) goto failed;
    nxvm_machine_runtime_executor_state_request_reset(state);
    if (!nxvm_machine_runtime_executor_state_take_reset(state) ||
        nxvm_machine_runtime_executor_state_take_reset(state) ||
        nxvm_machine_runtime_executor_state_is_active(state)) goto failed;
    nxvm_machine_runtime_executor_state_start(state);
    if (!nxvm_machine_runtime_executor_state_is_active(state)) goto failed;
    nxvm_machine_runtime_executor_state_request_reset(state);
    if (!nxvm_machine_runtime_executor_state_take_reset(state) ||
        nxvm_machine_runtime_executor_state_take_reset(state)) goto failed;
    nxvm_machine_runtime_executor_state_request_reset(state);
    nxvm_machine_runtime_executor_state_start(state);
    if (!nxvm_machine_runtime_executor_state_take_reset(state)) goto failed;
    nxvm_machine_runtime_executor_state_request_reset(state);
    nxvm_machine_runtime_executor_state_stop(state);
    if (nxvm_machine_runtime_executor_state_is_active(state) ||
        nxvm_machine_runtime_executor_state_take_reset(state)) goto failed;
    lib_c_printf("EXECUTOR-STATE:OK\n");
    return 0;

failed:
    return 1;
}
