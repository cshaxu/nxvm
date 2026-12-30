#include "dll-pc110/pc110_cmos_interface.h"
#include "dll-pc110/pc110_clock_interface.h"
#include "ibmpc-machine/backend/factory_interface.h"

const ibmpc_machine_backend_execution ibmpc_machine_backend_execution_request = {
    .machine_name = "ibm-pc110",
    .cpu = X86_CORE_BASE_CPU_PROFILE_80486SX,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    .service_rate = DLL_PC110_CPU_CLOCK_HZ,
    .service_poll_ticks = DLL_PC110_REFRESH_SOURCE_TICKS,
    .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
        X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI | X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK |
        X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL,
    .strict_data_reload = LIB_TRUE
};

const char dll_pc110_cmos_name[] = "mypc110/mypc110-host-dstn.cmos";
