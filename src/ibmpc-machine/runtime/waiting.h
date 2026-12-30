#ifndef IBMPC_MACHINE_RUNTIME_WAITING_H
#define IBMPC_MACHINE_RUNTIME_WAITING_H
#include "lib/types/scalar_interface.h"


#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

lib_status ibmpc_machine_runtime_waiting_advance(ibmpc_machine_runtime_instance *session,
    const x86_core_base_machine_run_result *result, lib_bool *out_advanced);
lib_i32 ibmpc_machine_runtime_pacing_ratio_compare(lib_u64 left_numerator,
    lib_u64 left_denominator, lib_u64 right_numerator,
    lib_u64 right_denominator);
lib_status ibmpc_machine_runtime_pacing_wait(ibmpc_machine_runtime_instance *session);
void ibmpc_machine_runtime_pacing_reset(ibmpc_machine_runtime_instance *session);

#endif
