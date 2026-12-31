if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_plan.c" core_plan_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board.c" core_board_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine_scheduler.c" core_scheduler_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/scheduler.c" shared_scheduler)
string(APPEND core_scheduler_source "\n${shared_scheduler}")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/board_advance.c" board_advance_source)
set(core_source "${core_plan_source}${core_board_source}${core_scheduler_source}${board_advance_source}")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board_interface.h" core_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine.c" machine_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/pc_at_profile.c"
    profile_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/at_assembly.c" assembly_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/lifecycle.c"
    lifecycle_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine_devices.c"
    devices_source)

foreach(required IN ITEMS "ibmpc_hardware_board_base_configure_dma"
    "ibmpc_hardware_board_base_configure_rtc_cmos" "ibmpc_hardware_board_base_rtc_cmos_port_read"
    "ibmpc_hardware_chips_rtc146818_advance" "ibmpc_hardware_board_base_dma_bind_channel")
    string(FIND "${core_source}" "${required}" source_position)
    string(FIND "${core_header}" "${required}" header_position)
    if(source_position EQUAL -1 AND header_position EQUAL -1)
        message(FATAL_ERROR "core DMA/RTC authority is incomplete: ${required}")
    endif()
endforeach()

string(FIND "${profile_source}" "ibmpc_hardware_board_base_at_topology_materialize" position)
if(position EQUAL -1)
    message(FATAL_ERROR "profile resolver bypasses shared AT materialization")
endif()
foreach(required IN ITEMS "result.dma = (ibmpc_hardware_board_base_dma_wiring)"
    "result.dma_present = LIB_TRUE" "result.rtc_cmos_present = LIB_TRUE")
    string(FIND "${assembly_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "shared AT materialization is incomplete: ${required}")
    endif()
endforeach()
string(FIND "${profile_source}" "topology.rtc_cmos = (ibmpc_hardware_board_base_rtc_cmos_config)" position)
if(position EQUAL -1)
    message(FATAL_ERROR "profile resolver does not publish RTC/CMOS wiring in the Core plan")
endif()
foreach(required IN ITEMS "topology->dma_present && (status = ibmpc_hardware_board_base_configure_dma("
    "topology->rtc_cmos_present && (status = ibmpc_hardware_board_base_configure_rtc_cmos(")
    string(FIND "${core_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Core plan materialization is incomplete: ${required}")
    endif()
endforeach()

foreach(vm_source IN ITEMS "${machine_source}" "${lifecycle_source}")
    foreach(forbidden IN ITEMS "core_machine_configuration_shared_dma_"
        "ibmpc_hardware_board_base_dma_bind_channel" "ibmpc_hardware_chips_rtc146818_create"
        "ibmpc_hardware_chips_rtc146818_reset" "ibmpc_hardware_chips_rtc146818_advance"
        "ibmpc_hardware_chips_rtc146818_destroy" "ibmpc_hardware_chips_rtc146818_read_register" "ibmpc_hardware_chips_rtc146818_write_register"
        "x86_core_base_machine_set_nmi_mask" "x86_core_base_machine_install_port_provider")
        string(FIND "${vm_source}" "${forbidden}" position)
        if(NOT position EQUAL -1)
            message(FATAL_ERROR "VM source retains DMA/RTC authority: ${forbidden}")
        endif()
    endforeach()
endforeach()

foreach(forbidden IN ITEMS "core_machine_configuration_shared_dma_"
    "ibmpc_hardware_board_base_dma_bind_channel" "ibmpc_hardware_chips_rtc146818_create"
    "ibmpc_hardware_chips_rtc146818_reset" "ibmpc_hardware_chips_rtc146818_advance"
    "ibmpc_hardware_chips_rtc146818_destroy" "ibmpc_hardware_chips_rtc146818_read_register" "ibmpc_hardware_chips_rtc146818_write_register"
    "x86_core_base_machine_set_nmi_mask" "x86_core_base_machine_install_port_provider")
    string(FIND "${devices_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "device composition retains DMA/RTC authority: ${forbidden}")
    endif()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board_state.h" board_header)
foreach(operation IN ITEMS configure_dma get_fdc_dma_request_binding
    configure_rtc_cmos configure_fdc configure_hdc)
    if(NOT core_board_source MATCHES
            "ibmpc_hardware_board_base_${operation}\\(const ibmpc_hardware_board_base_state \\*board,|ibmpc_hardware_board_base_${operation}\\(ibmpc_hardware_board_base_state \\*board," OR
       NOT "${core_header}${board_header}" MATCHES
            "ibmpc_hardware_board_base_${operation}\\(const ibmpc_hardware_board_base_state \\*board,|ibmpc_hardware_board_base_${operation}\\(ibmpc_hardware_board_base_state \\*board,")
        message(FATAL_ERROR "Controller operation must receive the actual board: ${operation}")
    endif()
endforeach()
foreach(operation IN ITEMS rtc_cmos_port_read rtc_cmos_port_write
    fdc_dma_request_assert fdc_dma_request_deassert
    hdc_dma_request_assert hdc_dma_request_deassert refresh_pit_output
    configure_dma get_fdc_dma_request_binding configure_rtc_cmos configure_fdc configure_hdc)
    string(REGEX MATCH "(static )?(lib_status|void) ibmpc_hardware_board_base_${operation}\\([^;]*\\)[ \t\r\n]*\\{" declaration "${core_board_source}")
    if(declaration STREQUAL "")
        message(FATAL_ERROR "Controller definition is missing: ${operation}")
    endif()
    string(FIND "${core_board_source}" "${declaration}" first)
    string(SUBSTRING "${core_board_source}" ${first} -1 tail)
    string(FIND "${tail}" "\n}\n" last)
    if(last LESS 0)
        message(FATAL_ERROR "Controller definition is unterminated: ${operation}")
    endif()
    string(SUBSTRING "${tail}" 0 ${last} body)
    if(body MATCHES "->board|x86_core_base_machine_context \\*machine")
        message(FATAL_ERROR "Controller callback/operation recovers private Core state: ${operation}")
    endif()
    if(operation MATCHES "^configure_" AND
       NOT body MATCHES "board == LIB_NULL \\|\\| !x86_core_base_machine_configuration_is_open\\(board->core\\)")
        message(FATAL_ERROR "Controller configuration bypasses the sole Core guard: ${operation}")
    endif()
endforeach()
foreach(required IN ITEMS
    "ibmpc_hardware_board_base_refresh_pit_output, board);"
    "ibmpc_hardware_board_base_fdc_dma_request_deassert, board,"
    "board->core, &board->fdc_topology.config,"
    "ibmpc_hardware_board_base_hdc_dma_request_assert, ibmpc_hardware_board_base_hdc_dma_request_deassert,\n            board);"
    ".write = ibmpc_hardware_board_base_rtc_cmos_port_write, .owner = board")
    string(FIND "${core_board_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Controller registration has the wrong owner: ${required}")
    endif()
endforeach()
string(REGEX MATCHALL "ibmpc_hardware_board_base_refresh_pit_output, board\\)" refresh_bindings
    "${core_board_source}")
list(LENGTH refresh_bindings refresh_binding_count)
if(NOT refresh_binding_count EQUAL 2)
    message(FATAL_ERROR "Construction and cold reset must both bind board refresh")
endif()
file(GLOB_RECURSE controller_callers "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.c" "${PROJECT_SOURCE_DIR}/test/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/test/x86-core-base/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.c" "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.c" "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.c" "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-xt/*.c")
foreach(caller IN LISTS controller_callers)
    file(READ "${caller}" caller_source)
    if(caller_source MATCHES
        "core_machine_(configure_dma|get_fdc_dma_request_binding|configure_rtc_cmos|configure_fdc|configure_hdc)\\([ \t\r\n]*(machine->x86_core_base_machine_context|machine|first|second|\\*out_machine)[ \t\r\n]*,")
        message(FATAL_ERROR "Controller caller retains a Core receiver: ${caller}")
    endif()
endforeach()
message(STATUS "core DMA/RTC/CMOS/NMI authority: OK")
