if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.c" machine_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine_scheduler.c"
    scheduler_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/scheduler.c" shared_scheduler)
string(APPEND scheduler_source "\n${shared_scheduler}")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/board_deadline.c"
    board_deadline_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/board_advance.c"
    board_advance_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/execution_provider_interface.h"
    execution_provider_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/machine_interface.h"
    machine_interface_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/kbc.c" kbc_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/lifecycle.c"
    lifecycle_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine_devices.c"
    machine_devices_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/media/fdd.c" fdd_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/media/hdd.c" hdd_source)
set(core_source "${machine_source}${scheduler_source}${board_deadline_source}${board_advance_source}${kbc_source}")

foreach(forbidden IN ITEMS "core_machine_arbitration_tick"
    "core_machine_readiness_tick" "core_machine_peripheral_tick"
    "core_machine_kbc_refresh(ibmpc_hardware_board_at_kbc" "x86_core_machine_timeline_")
    string(FIND "${core_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "retains periodic scheduler route: ${forbidden}")
    endif()
endforeach()

string(FIND "${machine_interface_source}" "x86_core_machine_advance_time("
    public_advance_time_position)
if(NOT public_advance_time_position EQUAL -1)
    message(FATAL_ERROR "exposes arbitrary source-tick advancement outside Core")
endif()

foreach(forbidden IN ITEMS "(*refresh)(void *context)" "provider->refresh")
    string(FIND "${execution_provider_source}${machine_source}" "${forbidden}"
        position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "retains dead execution-provider refresh path: ${forbidden}")
    endif()
endforeach()

foreach(required IN ITEMS "if (deadline.l1_compatibility || deadline.fast_advance_blocked)"
    "due_tick = machine->elapsed_ticks + 1u")
    string(FIND "${scheduler_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "lacks its explicit active-L1 blocker route: ${required}")
    endif()
endforeach()

foreach(required IN ITEMS "x86_core_base_machine_publish_elapsed_ticks"
    "x86_core_base_machine_capture_time_observation_private" "x86_core_base_machine_select_deadline"
    "ibmpc_hardware_board_base_fdc_next_due_tick" "ibmpc_hardware_board_at_kbc_ticks_until_event")
    string(FIND "${core_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "lacks Core deadline scheduler seam: ${required}")
    endif()
endforeach()

# Every migrated controller is advanced only by the one Core settlement owner.
# The individual calls remain deliberately visible: this is a bounded
# ownership check, not a generic scheduler framework.
foreach(required IN ITEMS "ibmpc_hardware_board_base_dma_advance_transaction"
    "ibmpc_hardware_chips_pit825x_advance" "ibmpc_hardware_board_base_pic_refresh_pending"
    "ibmpc_hardware_board_base_fdc_advance_at" "ibmpc_hardware_board_base_hdc_advance_at"
    "ibmpc_hardware_chips_rtc146818_advance" "ibmpc_hardware_board_at_kbc_advance"
    "board->keyboard_binding->advance" "ibmpc_hardware_board_base_vadp_advance")
    string(FIND "${scheduler_source}${board_advance_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "lacks scheduler-owned controller migration: ${required}")
    endif()
endforeach()

string(FIND "${lifecycle_source}" "advance_time" vm_provider_position)
if(NOT vm_provider_position EQUAL -1)
    message(FATAL_ERROR "VM execution provider must not write guest time")
endif()

set(vm_refresh_source "${lifecycle_source}${machine_devices_source}${fdd_source}${hdd_source}")
foreach(forbidden IN ITEMS "vm_machine_execution_provider_refresh"
    "vm_machine_provider_lifecycle_refresh" "vm_machine_devices_refresh"
    "vm_machine_fdd_refresh" "vm_machine_hdd_refresh")
    string(FIND "${vm_refresh_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "retains VM/media refresh maintenance path: ${forbidden}")
    endif()
endforeach()

message("CORE-EVENT-DEADLINE-SCHEDULER:OK")
