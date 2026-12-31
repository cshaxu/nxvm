cmake_minimum_required(VERSION 3.23)
include("${PROJECT_SOURCE_DIR}/test/lib/support/verify_diagnostic.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../verify_fdc_state_machine_boundary.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../verify_dma_fdc_boundary.cmake")

# Append to the real input in a function scope. C semicolons never cross
# lib_test_verify's variadic argument list.
function(nxvm_fdc_negative expected check input injection)
    string(APPEND ${input} "\n${injection}\n")
    set(${input}_path "${input}")
    lib_test_verify("${expected}" ${check} ${input})
endfunction()

nxvm_fdc_negative("Shared FDC retains board ownership" nxvm_fdc_chip chip_source
    "#include \"x86-core-base/machine/port_map.h\"")
nxvm_fdc_negative("Shared FDC public layout is not opaque" nxvm_fdc_chip chip_interface
    "struct ibmpc_hardware_chips_fdc8272_device { lib_u8 phase; };")
nxvm_fdc_negative("NXVM crosses the opaque FDC boundary" nxvm_fdc_consumer fdc_source
    "void obsolete(void) { core_machine_fdc_PHASE_COMMAND; }")
nxvm_fdc_negative("NXVM crosses the opaque FDC boundary" nxvm_fdc_consumer scheduler_source
    "#include \"ibmpc-hardware/chips/fdc8272/fdc.h\"")
nxvm_fdc_negative("FDC retains forbidden raw DMA or RAM access" nxvm_fdc_dma fdc_source
    "void bypass(void) { ibmpc_hardware_board_base_dma_set_drq(); }")
nxvm_fdc_negative("FDD retains a controller-owned transfer cursor" nxvm_fdc_media fdd_header
    "lib_u32 transCount;")
nxvm_fdc_negative("Core scheduler directly owns board FDC" nxvm_fdc_scheduler scheduler_source
    "void bypass(void) { machine->board->fdc.data.phase; }")
message(STATUS "FDC chip/board boundaries: baseline and seven negative controls pass")
