if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.c" machine_lifecycle_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine_scheduler.c" machine_scheduler_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/scheduler.c" shared_scheduler)
string(APPEND machine_scheduler_source "\n${shared_scheduler}")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/board_advance.c" board_advance_source)
set(machine_source "${machine_lifecycle_source}${machine_scheduler_source}${board_advance_source}")
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/clock.c" clock_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/execution_provider_interface.h"
    provider_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/lifecycle.c"
    lifecycle_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine_devices.c"
    devices_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/pc_at_profile_interface.h"
    profile_header)

foreach(required IN ITEMS "dma_clock" "pit_clock" "vadp_clock" "kbc_clock"
    "provider_clock" "x86_core_base_machine_clock_domain_advance" "advance_time")
    string(FIND "${machine_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "core scheduler lacks required clock-domain path: ${required}")
    endif()
endforeach()

foreach(forbidden IN ITEMS "pit_elapsed_tick_remainder"
    "pit_elapsed_ticks_per_input_tick" "GetTickCount" "QueryPerformanceCounter"
    "clock_gettime" "double" "float")
    string(FIND "${machine_source}" "${forbidden}" machine_position)
    string(FIND "${clock_source}" "${forbidden}" clock_position)
    if(NOT machine_position EQUAL -1 OR NOT clock_position EQUAL -1)
        message(FATAL_ERROR "clock implementation retains forbidden path: ${forbidden}")
    endif()
endforeach()

string(FIND "${provider_header}" "advance_time" provider_position)
string(FIND "${lifecycle_source}" "vm_machine_execution_provider_advance_time"
    lifecycle_position)
string(FIND "${devices_source}" "ibmpc_hardware_chips_rtc146818_advance" cmos_position)
string(FIND "${machine_source}" "ibmpc_hardware_chips_rtc146818_advance" rtc_position)
string(FIND "${machine_source}" "rtc_cmos_configured" rtc_configured_position)
string(FIND "${profile_header}" "ibmpc_hardware_board_base_clock_plan" profile_position)
if(provider_position EQUAL -1 OR NOT lifecycle_position EQUAL -1 OR
    NOT cmos_position EQUAL -1 OR
    rtc_position EQUAL -1 OR rtc_configured_position EQUAL -1 OR
    profile_position EQUAL -1)
    message(FATAL_ERROR "core-owned RTC scheduler route is incomplete")
endif()

message("RATIONAL-CLOCK-BOUNDARY:OK")
