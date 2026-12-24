#ifndef NXVM_MACHINE_WAITING_H
#define NXVM_MACHINE_WAITING_H
#include "lib/types/scalar_interface.h"


#include "x86-core-base/machine/machine_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"

lib_status nxvm_machine_waiting_advance(nxvm_machine *session,
    const x86_core_machine_run_result *result, lib_bool *out_advanced);
lib_i32 nxvm_machine_pacing_ratio_compare(lib_u64 left_numerator,
    lib_u64 left_denominator, lib_u64 right_numerator,
    lib_u64 right_denominator);
lib_status nxvm_machine_pacing_wait(nxvm_machine *session);
void nxvm_machine_pacing_reset(nxvm_machine *session);

#endif
