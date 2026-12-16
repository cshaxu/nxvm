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
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${GRAPH}" -N -V
    OUTPUT_VARIABLE commands COMMAND_ERROR_IS_FATAL ANY)
check_commands("CTest" "${commands}")
