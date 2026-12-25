#ifndef APP_MYRAIDENII_CORE_COP_H
#define APP_MYRAIDENII_CORE_COP_H

#include "app-myraidenii/core/cop_observation_interface.h"

typedef struct app_myraidenii_core_cop app_myraidenii_core_cop;
typedef struct app_myraidenii_core_video app_myraidenii_core_video;

lib_status app_myraidenii_core_cop_create(app_myraidenii_core_video *video,
    app_myraidenii_core_cop **out_cop);
void app_myraidenii_core_cop_destroy(app_myraidenii_core_cop *cop);
void app_myraidenii_core_cop_reset(app_myraidenii_core_cop *cop);
lib_status app_myraidenii_core_cop_advance(app_myraidenii_core_cop *cop);
lib_status app_myraidenii_core_cop_failure_get(const app_myraidenii_core_cop *cop,
    app_myraidenii_core_cop_failure_observation *out_observation);
lib_status app_myraidenii_core_cop_provider_failure_get(const app_myraidenii_core_cop *cop,
    app_myraidenii_core_cop_provider_failure_observation *out_observation);
lib_status app_myraidenii_core_cop_install(app_myraidenii_core_cop *cop,
    x86_core_base_machine_context *machine);

#endif
