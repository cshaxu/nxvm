cmake_minimum_required(VERSION 3.23)
if(NOT DEFINED PROJECT_SOURCE_DIR OR NOT DEFINED WORK)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR and WORK are required")
endif()

# This Core gate checks controller ownership and machine-media/assembly
# boundaries through an owned build-tree fixture, not source-tree edits.
file(REMOVE_RECURSE "${WORK}")
set(paths
    src/ibmpc-hardware/board-base/fdc.c
    src/ibmpc-hardware/board-base/fdc.h
    src/x86-core-soft/machine/machine_scheduler.c
    src/x86-core-base/machine/scheduler.c
    src/ibmpc-hardware/board-base/board_deadline.c
    src/ibmpc-hardware/board-base/machine_board.c
    src/ibmpc-hardware/board-base/dma_bus.c
    src/x86-core-base/machine/machine_routes.c
    src/ibmpc-machine/runtime/machine_devices.c
    src/ibmpc-machine/media/fdd.c
    src/ibmpc-machine/media/fdd_interface.h
    src/ibmpc-hardware/chips/fdc8272/fdc.c
    src/ibmpc-hardware/chips/fdc8272/fdc.h
    src/ibmpc-hardware/chips/fdc8272/fdc8272_interface.h
    test/ibmpc-hardware/board-base/board_fdc_smoke.c)
foreach(path IN LISTS paths)
    get_filename_component(directory "${WORK}/${path}" DIRECTORY)
    file(MAKE_DIRECTORY "${directory}")
    configure_file("${PROJECT_SOURCE_DIR}/${path}" "${WORK}/${path}" COPYONLY)
endforeach()
set(fdc_gate "${PROJECT_SOURCE_DIR}/cmake/nxvm/verify_fdc_state_machine_boundary.cmake")
set(dma_gate "${PROJECT_SOURCE_DIR}/cmake/nxvm/verify_dma_fdc_boundary.cmake")
foreach(gate IN ITEMS "${fdc_gate}" "${dma_gate}")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${WORK}"
        -P "${gate}" RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "Unmodified FDC fixture rejected: ${output}${error}")
    endif()
endforeach()

foreach(case RANGE 0 6)
    set(gate "${fdc_gate}")
    if(case EQUAL 0)
        set(path src/ibmpc-hardware/chips/fdc8272/fdc.c)
        set(injection "#include \"x86-core-base/machine/port_map.h\"")
        set(expected "Shared FDC retains board ownership")
    elseif(case EQUAL 1)
        set(path src/ibmpc-hardware/chips/fdc8272/fdc8272_interface.h)
        set(injection "struct ibmpc_hardware_chips_fdc8272_device { lib_u8 phase; };")
        set(expected "Shared FDC public layout is not opaque")
    elseif(case EQUAL 2)
        set(path src/ibmpc-hardware/board-base/fdc.c)
        set(injection "void obsolete(void) { core_machine_fdc_PHASE_COMMAND; }")
        set(expected "NXVM crosses the opaque FDC boundary")
    elseif(case EQUAL 3)
        set(path src/x86-core-soft/machine/machine_scheduler.c)
        set(injection "#include \"ibmpc-hardware/chips/fdc8272/fdc.h\"")
        set(expected "NXVM crosses the opaque FDC boundary")
    elseif(case EQUAL 4)
        set(path src/ibmpc-hardware/board-base/fdc.c)
        set(injection "void bypass(void) { ibmpc_hardware_board_base_dma_set_drq(); }")
        set(gate "${dma_gate}")
        set(expected "FDC retains forbidden raw DMA or RAM access")
    elseif(case EQUAL 5)
        set(path src/ibmpc-machine/media/fdd_interface.h)
        set(injection "lib_u32 transCount;")
        set(expected "FDD retains a controller-owned transfer cursor")
    else()
        set(path src/x86-core-soft/machine/machine_scheduler.c)
        set(injection "void bypass(void) { machine->board->fdc.data.phase; }")
        set(expected "Core scheduler directly owns board FDC")
    endif()
    file(READ "${WORK}/${path}" original)
    file(APPEND "${WORK}/${path}" "\n${injection}\n")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${WORK}"
        -P "${gate}" RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    file(WRITE "${WORK}/${path}" "${original}")
    string(FIND "${output}${error}" "${expected}" match)
    if(status EQUAL 0 OR match EQUAL -1)
        message(FATAL_ERROR "FDC negative ${case} not specifically rejected: ${output}${error}")
    endif()
endforeach()
message(STATUS "FDC chip/board boundaries: baseline and seven negative controls pass")
