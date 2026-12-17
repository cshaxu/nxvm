#ifndef TEST_MYDESKPRO386_MODEL40_H
#define TEST_MYDESKPRO386_MODEL40_H

#include "profile_interface.h"
#include "app-mydeskpro386/machine_observation_interface.h"

static inline lib_status vm_test_model40_d4_observe(const x86_nxvm_machine *machine,
    mydeskpro386_d4_platform_observation *out_observation)
{
    mydeskpro386_observation observation;
    lib_status status;

    if (machine == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = mydeskpro386_observe(vm_test_profile_construction(machine), &observation);
    if (status == LIB_STATUS_OK) *out_observation = observation.d4;
    return status;
}

#endif
