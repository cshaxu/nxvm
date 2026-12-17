#ifndef TEST_MYDESKPRO386_PROFILE_H
#define TEST_MYDESKPRO386_PROFILE_H

#include "app-mydeskpro386/machine_plan_interface.h"
#include "app-mydeskpro386/machine_config_interface.h"
#include "x86-nxvm/machine/machine_interface.h"
#include "../../x86-nxvm/machine/support/session_checks_interface.h"

static inline const x86_nxvm_machine_construction *vm_test_profile_construction(
    const x86_nxvm_machine *machine)
{
    return machine == LIB_NULL ? LIB_NULL : test_x86_nxvm_session_observe(machine).construction;
}

static inline lib_bool vm_test_profile_is_model40(const x86_nxvm_machine_construction *construction)
{
    return construction != LIB_NULL &&
        construction->firmware_provider == mydeskpro386_firmware_provider();
}

static inline const mydeskpro386_external_rom *vm_test_profile_model40_rom(
    const x86_nxvm_machine_construction *construction)
{
    return !vm_test_profile_is_model40(construction) ? LIB_NULL : construction->firmware_context;
}

#endif
