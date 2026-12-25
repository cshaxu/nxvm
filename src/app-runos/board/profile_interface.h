#ifndef APP_RUNOS_BOARD_PROFILE_INTERFACE_H
#define APP_RUNOS_BOARD_PROFILE_INTERFACE_H

#include "resources_interface.h"
#include "x86-core-base/machine/machine_interface.h"

static const x86_core_base_machine_executor_config app_runos_board_profile = {
    .memory_bytes = APP_RUNOS_BOARD_MEMORY_BYTES,
    .address_decode = {0u, LIB_UINT32_MAX, 0u},
    .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
    .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE,
    .service_reset = X86_CORE_BASE_MACHINE_SERVICE_RESET_32,
    .protected_data_reload_policy = X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT,
    .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, APP_RUNOS_BOARD_TICKS_PER_SECOND}
};

#endif
