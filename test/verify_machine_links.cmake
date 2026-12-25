cmake_minimum_required(VERSION 3.23)
# Inspect the final executable. A static archive alone cannot prove that
# a transitive dependency did not pull in the other execution engine.
execute_process(COMMAND "${NM}" --defined-only --extern-only "${BINARY}"
    OUTPUT_VARIABLE symbols COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${OBJDUMP}" -p "${BINARY}"
    OUTPUT_VARIABLE imports COMMAND_ERROR_IS_FATAL ANY)
string(TOLOWER "${imports}" imports)
if(NOT symbols MATCHES " T _?x86_core_base_machine_run[\r\n]")
    message(FATAL_ERROR "Machine entry missing from ${BINARY}")
endif()
if(OWNER STREQUAL "x86-core-whp")
    if(NOT symbols MATCHES " T x86_core_base_executor_run[\r\n]" OR
       symbols MATCHES " T (x86_core_soft_cpu_create|x86_core_soft_fpu_create)[\r\n]" OR
       NOT imports MATCHES "dll name: winhvplatform[.]dll" OR
       NOT imports MATCHES "dll name: winhvemulation[.]dll")
        message(FATAL_ERROR "Invalid WHP dependencies in ${BINARY}")
    endif()
elseif(OWNER STREQUAL "x86-core-soft")
    if(NOT symbols MATCHES " T _?x86_core_soft_cpu_create[\r\n]" OR
       NOT symbols MATCHES " T _?x86_core_soft_fpu_create[\r\n]" OR
       symbols MATCHES " T _?x86_core_base_executor_run[\r\n]" OR
       imports MATCHES "dll name: winhv")
        message(FATAL_ERROR "Invalid software dependencies in ${BINARY}")
    endif()
else()
    message(FATAL_ERROR "Unknown Machine owner ${OWNER}")
endif()
if(DEFINED CONTRACT)
    file(STRINGS "${CONTRACT}" references REGEX "if [(]!check_x86_core_")
    if(NOT references)
        message(FATAL_ERROR "No Machine symbol inventory in ${CONTRACT}")
    endif()
    string(REGEX MATCHALL " T _?x86_core_[a-zA-Z0-9_]+" definitions "${symbols}")
    list(TRANSFORM definitions REPLACE "^ T _?" "")
    foreach(reference IN LISTS references)
        string(REGEX MATCH "x86_core_[a-zA-Z0-9_]+" name "${reference}")
        if(NOT name IN_LIST definitions)
            message(FATAL_ERROR "Missing ${name} in ${BINARY}")
        endif()
    endforeach()
endif()
message(STATUS "Checked ${OWNER} Machine linkage in ${BINARY}")
