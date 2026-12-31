cmake_minimum_required(VERSION 3.23)
if(NOT DEFINED PROJECT_SOURCE_DIR OR
        NOT DEFINED WORK)
    message(FATAL_ERROR "Project source and work roots are required.")
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/src/ibmpc-hardware/chips/probe"
    "${WORK}/src/app-probe/product")
file(WRITE "${WORK}/src/ibmpc-hardware/chips/probe/outer.c"
    "#include \"app-probe/product/binding_interface.h\"\n")
file(WRITE "${WORK}/src/ibmpc-hardware/chips/probe/reverse.c"
    "#include \"ibmpc-machine/runtime/machine_interface.h\"\n")
file(WRITE "${WORK}/src/app-probe/product/binding_interface.h" "\n")

set(cpu_probes app-probe/product x86-core-soft/fpu x86-core-base/machine
    x86-core-base/cpu x86-core-whp)
foreach(owner IN LISTS cpu_probes)
    file(MAKE_DIRECTORY "${WORK}/src/${owner}")
    file(WRITE "${WORK}/src/${owner}/bad.c" "#include \"x86-core-base/cpu/alu_interface.h\"\n")
endforeach()
file(WRITE "${WORK}/src/x86-core-base/cpu/bad.c" "#include \"x86-core-whp/store.h\"\n")
file(WRITE "${WORK}/src/x86-core-whp/store.h"
    "#include \"x86-core-base/cpu/alu_interface.h\"\n")
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DREPOSITORY_ROOT=${WORK}"
        -P "${PROJECT_SOURCE_DIR}/cmake/nxvm/verify_dependency_dag.cmake"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error)
file(REMOVE_RECURSE "${WORK}")
if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "Forbidden source" OR
        NOT "${output}${error}" MATCHES "src/ibmpc-hardware/chips/probe/outer.c" OR
        NOT "${output}${error}" MATCHES "src/ibmpc-hardware/chips/probe/reverse.c" OR
        NOT "${output}${error}" MATCHES "src/x86-core-whp/store[.]h")
    message(FATAL_ERROR
        "Dependency DAG probe did not reject outer and reverse edges: ${result}: ${output}${error}")
endif()
foreach(owner IN LISTS cpu_probes)
    if(NOT "${output}${error}" MATCHES "src/${owner}/bad.c")
        message(FATAL_ERROR "CPU edge escaped: ${owner}")
    endif()
endforeach()
