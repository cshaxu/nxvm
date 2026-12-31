if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

include("${PROJECT_SOURCE_DIR}/src/lib/verify_diagnostic.cmake")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/fdc.h" fdc_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/fdc.c" fdc_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine_devices.c" devices_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/dma_bus.c" dma_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/machine_routes.c" core_memory_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board.c" board_source)

function(nxvm_fdc_dma)
    foreach(forbidden IN ITEMS "dma_primary" "dma_secondary" "dma_latch"
        "ibmpc_hardware_board_base_dma_set_drq" "core_machine_memory_")
        string(FIND "${fdc_header}" "${forbidden}" header_position)
        string(FIND "${fdc_source}" "${forbidden}" source_position)
        if(NOT header_position EQUAL -1 OR NOT source_position EQUAL -1)
            lib_reject("FDC retains forbidden raw DMA or RAM access: ${forbidden}")
        endif()
    endforeach()
endfunction()
nxvm_fdc_dma()

string(FIND "${fdc_header}" "ibmpc_hardware_board_base_dma_request_binding" binding_position)
string(FIND "${fdc_source}" "fdc->connect.dma_request_assert" assert_position)
string(FIND "${board_source}" "ibmpc_hardware_board_base_configure_dma" composition_position)
string(FIND "${board_source}" "ibmpc_hardware_board_base_dma_bind_channel" binding_owner_position)
string(FIND "${devices_source}" "ibmpc_hardware_board_base_dma_bind_channel" vm_binding_position)
string(FIND "${dma_source}" "x86_core_base_machine_dma_memory_cycle" cycle_position)
string(FIND "${core_memory_source}" "x86_core_base_machine_memory_write_physical" write_position)
string(FIND "${core_memory_source}" "x86_core_base_machine_memory_read_physical" read_position)
if(binding_position EQUAL -1 OR assert_position EQUAL -1 OR
    composition_position EQUAL -1 OR binding_owner_position EQUAL -1 OR
    NOT vm_binding_position EQUAL -1 OR cycle_position EQUAL -1 OR
    write_position EQUAL -1 OR
    read_position EQUAL -1)
    message(FATAL_ERROR "DMA/FDC ownership route is incomplete")
endif()

message("DMA-FDC-BOUNDARY:OK")
