#ifndef MYRAIDENII_CORE_COP_H
#define MYRAIDENII_CORE_COP_H

#include "app-myraidenii/core/cop_observation_interface.h"

typedef struct myraidenii_core_cop myraidenii_core_cop;
typedef struct myraidenii_core_video myraidenii_core_video;

lib_status myraidenii_core_cop_create(myraidenii_core_video *video,
    myraidenii_core_cop **out_cop);
void myraidenii_core_cop_destroy(myraidenii_core_cop *cop);
void myraidenii_core_cop_reset(myraidenii_core_cop *cop);
lib_status myraidenii_core_cop_advance(myraidenii_core_cop *cop);
lib_status myraidenii_core_cop_failure_get(const myraidenii_core_cop *cop,
    myraidenii_core_cop_failure_observation *out_observation);
lib_status myraidenii_core_cop_provider_failure_get(const myraidenii_core_cop *cop,
    myraidenii_core_cop_provider_failure_observation *out_observation);
lib_status myraidenii_core_cop_install(myraidenii_core_cop *cop,
    x86_core_base_machine_context *machine);

#endif
