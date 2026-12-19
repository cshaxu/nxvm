cmake_minimum_required(VERSION 3.23)

# Inspect source launchers and effective commands. Historical evidence is not executable input.
set(script "[.]([p]y[wz]?|ps1|psm1|psd1|ps1xml)$")
set(host "([p]ythonw?([0-9]+([.][0-9]+)*)?|[p]yw?|[p]wsh|[p]owershell(_ise)?)([.]exe)?")
set(forbidden "(^|[ \n&|<>/\\\\\t\"'=;(])${host}([^a-z0-9_.-]|$)|[.]([p]y[wz]?|ps1|psm1)([^a-z0-9_.-]|$)")

function(check_commands owner commands)
    string(TOLOWER "${commands}" normalized)
    if(normalized MATCHES "${forbidden}")
        message(FATAL_ERROR "Prohibited automation in ${owner}: ${CMAKE_MATCH_0}")
    endif()
endfunction()

execute_process(COMMAND git -c core.quotePath=false ls-files --cached --others --exclude-standard
    WORKING_DIRECTORY "${REPOSITORY_ROOT}" OUTPUT_VARIABLE paths COMMAND_ERROR_IS_FATAL ANY)
string(REPLACE "\n" ";" paths "${paths}")
# Include the working tree delta before the owner stages it for review.
execute_process(COMMAND git -c core.quotePath=false ls-files --deleted
    WORKING_DIRECTORY "${REPOSITORY_ROOT}" OUTPUT_VARIABLE removed COMMAND_ERROR_IS_FATAL ANY)
string(REPLACE "\n" ";" removed "${removed}")
if(removed)
    list(REMOVE_ITEM paths ${removed})
endif()
foreach(path IN LISTS paths)
    string(TOLOWER "${path}" name)
    if(name MATCHES "${script}")
        message(FATAL_ERROR "Prohibited script: ${path}")
    elseif(name MATCHES "([.](cmd|bat|cmake|[cm]?js)|cmakelists[.]txt|cmake(user)?presets[.]json)$")
        file(READ "${REPOSITORY_ROOT}/${path}" source)
        check_commands("${path}" "${source}")
    endif()
endforeach()

if(GENERATOR MATCHES "^Ninja")
    execute_process(COMMAND "${NINJA}" -C "${GRAPH}" -t commands
        OUTPUT_VARIABLE commands COMMAND_ERROR_IS_FATAL ANY)
    check_commands("Ninja" "${commands}")
endif()
# Qualification already resolved every test command. Only the current
# graph in the active run can supply that decoded argument list.
set(owner "${REPOSITORY_ROOT}/build/.qualification-lock/owner.json")
if(DEFINED ENV{NXVM_AUTOMATION_COMMANDS} AND EXISTS "${owner}")
    file(READ "${owner}" session)
    string(JSON output GET "${session}" dir)
    file(TO_CMAKE_PATH "${output}" output)
    file(TO_CMAKE_PATH "$ENV{NXVM_AUTOMATION_COMMANDS}" snapshot)
    cmake_path(GET snapshot PARENT_PATH directory)
    if(directory STREQUAL output)
        file(READ "${snapshot}" arguments)
        string(FIND "${arguments}" "${GRAPH}\n" prefix)
        if(NOT prefix EQUAL 0)
            message(FATAL_ERROR "CTest inventory graph mismatch: ${snapshot}")
        endif()
        check_commands("CTest" "${arguments}")
        message(STATUS "Verified CTest commands from ${snapshot}")
        return()
    endif()
endif()

execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${GRAPH}" -N -V
    OUTPUT_VARIABLE commands COMMAND_ERROR_IS_FATAL ANY)
check_commands("CTest" "${commands}")
