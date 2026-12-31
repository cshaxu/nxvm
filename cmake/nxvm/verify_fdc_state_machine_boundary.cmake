if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

include("${PROJECT_SOURCE_DIR}/src/lib/verify_diagnostic.cmake")

file(GLOB_RECURSE app_sources "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-default/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.h")
function(nxvm_fdc_consumer input)
    if(${input} MATCHES "ibmpc-hardware/chips/fdc8272/fdc\\.[ch]" OR
        ${input} MATCHES "core_machine_fdc_PHASE_" OR
        ${input} MATCHES "fdc\\.data\\.(phase|seek_pending|pcn|cmd|ret|flagINTR)" OR
        ${input} MATCHES "fdc->data\\.(phase|seek_pending|pcn|cmd|ret|flagINTR)")
        lib_reject("NXVM crosses the opaque FDC boundary: ${${input}_path}")
    endif()
endfunction()

# Keep the original diagnostic order while reading each consumer once.
function(nxvm_fdc_read_consumer input relative)
    set(path "${PROJECT_SOURCE_DIR}/${relative}")
    file(READ "${path}" text)
    set(${input} "${text}" PARENT_SCOPE)
    set(${input}_path "${path}" PARENT_SCOPE)
    set(consumer_${path} "${input}" PARENT_SCOPE)
endfunction()

nxvm_fdc_read_consumer(fdc_source src/ibmpc-hardware/board-base/fdc.c)
nxvm_fdc_read_consumer(fdc_header src/ibmpc-hardware/board-base/fdc.h)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/chips/fdc8272/fdc.c" chip_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/chips/fdc8272/fdc.h" chip_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/chips/fdc8272/fdc8272_interface.h" chip_interface)
nxvm_fdc_read_consumer(board_deadline_source src/ibmpc-hardware/board-base/board_deadline.c)
nxvm_fdc_read_consumer(board_source src/ibmpc-hardware/board-base/machine_board.c)
nxvm_fdc_read_consumer(scheduler_source src/x86-core-soft/machine/machine_scheduler.c)
nxvm_fdc_read_consumer(shared_scheduler src/x86-core-base/machine/scheduler.c)
file(READ "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-base/board_fdc_smoke.c"
    core_fixture)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/media/fdd_interface.h" fdd_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/media/fdd.c" fdd_source)

function(nxvm_fdc_scheduler input)
    if(${input} MATCHES "board->fdc|core_machine_fdc_")
        lib_reject("Core scheduler directly owns board FDC")
    endif()
endfunction()
nxvm_fdc_scheduler(scheduler_source)
nxvm_fdc_scheduler(shared_scheduler)

foreach(forbidden IN ITEMS "pImgBase" "pCurrByte" "transCount"
    "core_machine_memory_" "core_machine_pic_set_irq" "t_fdd" "ibmpc_machine_media_fdd"
    "connect.fdd" "vm_machine_fdd_")
    string(FIND "${fdc_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "FDC crosses its controller/backend boundary: ${forbidden}")
    endif()
endforeach()

foreach(source_text IN ITEMS "${fdc_source}" "${fdc_header}" "${core_fixture}")
    if(source_text MATCHES "#include[ \t]+\"vm/")
        message(FATAL_ERROR "Core FDC migration retains a VM include")
    endif()
endforeach()

foreach(required IN ITEMS "ibmpc_hardware_board_base_configure_fdc"
    "ibmpc_hardware_board_base_configure_dma" "CORE-FDC-MEDIA:OK")
    string(FIND "${core_fixture}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Core FDC fixture is incomplete: ${required}")
    endif()
endforeach()

foreach(required IN ITEMS "ibmpc_hardware_chips_fdc8272_create" "ibmpc_hardware_chips_fdc8272_destroy" "ibmpc_hardware_board_base_media_query"
    "ibmpc_hardware_board_base_media_read_bytes" "ibmpc_hardware_board_base_media_write_bytes"
    "ibmpc_hardware_board_base_media_format_sectors" "fdc->connect.dma_request_assert"
    "ibmpc_hardware_board_base_pic_irq_source_assert")
    string(FIND "${fdc_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "FDC state-machine contract is incomplete: ${required}")
    endif()
endforeach()

foreach(forbidden IN ITEMS "t_port" "connect.port" "core_machine_port_add_"
    "core_machine_port_registration_" "x86_core_machine_port_rollback_registration")
    string(FIND "${fdc_source}${fdc_header}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "FDC retains a raw port-table path: ${forbidden}")
    endif()
endforeach()
string(FIND "${fdc_source}" "x86_core_base_machine_install_port_routes" position)
if(position EQUAL -1)
    message(FATAL_ERROR "FDC must publish one Core-owned port route batch")
endif()
string(FIND "${board_source}" "lib_status ibmpc_hardware_board_base_configure_fdc(" fdc_start)
string(FIND "${board_source}" "lib_status ibmpc_hardware_board_base_configure_hdc(" fdc_end)
if(fdc_start LESS 0 OR fdc_end LESS fdc_start)
    message(FATAL_ERROR "FDC board construction range is missing")
endif()
math(EXPR fdc_length "${fdc_end} - ${fdc_start}")
string(SUBSTRING "${board_source}" ${fdc_start} ${fdc_length} fdc_board)
if(fdc_board MATCHES "executor_port|port_checkpoint|core_machine_port_registration_|x86_core_machine_port_rollback_registration")
    message(FATAL_ERROR "FDC board construction bypasses the Core route batch")
endif()

foreach(required IN ITEMS "IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_COMMAND" "IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_RESULT"
    "ibmpc_hardware_chips_fdc8272_next_due_tick" "ibmpc_hardware_chips_fdc8272_poll_ready" "ibmpc_hardware_chips_fdc8272_transfer_byte")
    string(FIND "${chip_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Shared FDC mechanism missing: ${required}")
    endif()
endforeach()
function(nxvm_fdc_chip)
    set(chip "${chip_source}${chip_header}${chip_interface}")
    foreach(forbidden IN ITEMS "app-default" "x86-core-soft/machine/" "x86-core-base/machine/" "core_machine_" "t_port" "media_registry"
        "VFDC_DOR" "VFDC_CCR" "drive_cylinder")
        string(FIND "${chip}" "${forbidden}" position)
        if(NOT position EQUAL -1)
            lib_reject("Shared FDC retains board ownership: ${forbidden}")
        endif()
    endforeach()
    if(chip_interface MATCHES "struct[ \t\r\n]+ibmpc_hardware_chips_fdc8272_device[ \t\r\n]*\\{")
        lib_reject("Shared FDC public layout is not opaque")
    endif()
endfunction()
nxvm_fdc_chip()

foreach(source_path IN LISTS app_sources)
    if(DEFINED consumer_${source_path})
        nxvm_fdc_consumer(${consumer_${source_path}})
    else()
        file(READ "${source_path}" source)
        nxvm_fdc_consumer(source)
    endif()
endforeach()
string(FIND "${board_deadline_source}" "ibmpc_hardware_board_base_fdc_next_due_tick" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Board deadline observation must consume the FDC chip contract")
endif()

function(nxvm_fdc_media)
    foreach(forbidden IN ITEMS "pCurrByte" "transCount" "transfer_read" "transfer_write")
        string(FIND "${fdd_header}" "${forbidden}" header_position)
        string(FIND "${fdd_source}" "${forbidden}" source_position)
        if(NOT header_position EQUAL -1 OR NOT source_position EQUAL -1)
            lib_reject("FDD retains a controller-owned transfer cursor: ${forbidden}")
        endif()
    endforeach()
endfunction()
nxvm_fdc_media()

message("FDC-STATE-MACHINE-BOUNDARY:OK")
