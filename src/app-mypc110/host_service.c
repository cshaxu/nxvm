#include "app-mypc110/pc110_cmos_interface.h"
#include "app-mypc110/pc110_clock_interface.h"
#include "nxvm-product/composition/factory_interface.h"

const nxvm_product_composition_execution nxvm_product_composition_execution_request = {
    .machine_name = "ibm-pc110",
    .cpu = X86_CORE_BASE_CPU_PROFILE_80486SX,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    .service_rate = APP_MYPC110_CPU_CLOCK_HZ,
    .service_poll_ticks = APP_MYPC110_REFRESH_SOURCE_TICKS,
    .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
        X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI | X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK |
        X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL,
    .strict_data_reload = LIB_TRUE
};

const char app_mypc110_cmos_name[] = "mypc110/mypc110-host-dstn.cmos";
