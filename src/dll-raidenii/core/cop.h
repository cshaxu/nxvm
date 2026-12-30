#ifndef DLL_RAIDENII_CORE_COP_H
#define DLL_RAIDENII_CORE_COP_H

#include "dll-raidenii/core/cop_observation_interface.h"

typedef struct dll_raidenii_core_cop dll_raidenii_core_cop;
typedef struct dll_raidenii_core_video dll_raidenii_core_video;

lib_status dll_raidenii_core_cop_create(dll_raidenii_core_video *video,
    dll_raidenii_core_cop **out_cop);
void dll_raidenii_core_cop_destroy(dll_raidenii_core_cop *cop);
void dll_raidenii_core_cop_reset(dll_raidenii_core_cop *cop);
lib_status dll_raidenii_core_cop_advance(dll_raidenii_core_cop *cop);
lib_status dll_raidenii_core_cop_failure_get(const dll_raidenii_core_cop *cop,
    dll_raidenii_core_cop_failure_observation *out_observation);
lib_status dll_raidenii_core_cop_provider_failure_get(const dll_raidenii_core_cop *cop,
    dll_raidenii_core_cop_provider_failure_observation *out_observation);
lib_status dll_raidenii_core_cop_install(dll_raidenii_core_cop *cop,
    x86_core_base_machine_context *machine);

#endif
