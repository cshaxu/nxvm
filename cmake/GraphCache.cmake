# Reuse only the exact configure invocation and intact generated graph.
# Ninja still checks build inputs, globs, depfiles and regeneration edges.
file(GLOB_RECURSE scripts LIST_DIRECTORIES FALSE
    "${root}/cmake/*.cmake" "${root}/src/*.cmake" "${root}/test/*.cmake"
    "${root}/src/CMakeLists.txt" "${root}/test/CMakeLists.txt"
    "${root}/src/*.in" "${root}/test/*.in" "${root}/src/*version*.h")
# CTest reads this script at execution time. Its registration stays in the key.
list(REMOVE_ITEM scripts "${root}/test/tools/verify_automation.cmake")
set(identity "${CMAKE_VERSION}|${CMAKE_COMMAND}|${ninja}|${ccache}|$ENV{PATH}|$ENV{CFLAGS}|$ENV{LDFLAGS}|$ENV{CMAKE_TOOLCHAIN_FILE}")
foreach(file IN ITEMS "${root}/CMakeLists.txt" "${CMAKE_COMMAND}" "${ninja}" "${ccache}" ${scripts})
    file(SHA256 "${file}" digest)
    string(APPEND identity "|${file}:${digest}")
endforeach()
foreach(width IN ITEMS x86 x64)
    if(compiler_${width})
        file(SHA256 "${compiler_${width}}" compiler_id_${width})
    endif()
endforeach()

function(graph_key out tree key)
    set(data "${identity}|${compiler_${arch}}|${compiler_id_${arch}}|${key}")
    foreach(name IN ITEMS CMakeCache.txt build.ninja CMakeFiles/rules.ninja)
        if(NOT EXISTS "${tree}/${name}")
            set(${out} "" PARENT_SCOPE)
            return()
        endif()
        file(SHA256 "${tree}/${name}" digest)
        string(APPEND data "|${digest}")
    endforeach()
    string(SHA256 result "${data}")
    set(${out} "${result}" PARENT_SCOPE)
endfunction()

function(configure_graph arch tree source)
    set(key "${source}|${ARGN}")
    set(marker "${tree}/.configured.sha256")
    if(EXISTS "${marker}")
        file(READ "${marker}" prior)
        graph_key(current "${tree}" "${key}")
        if(current AND current STREQUAL prior)
            message(STATUS "Reusing configuration ${tree}")
            return()
        endif()
        file(REMOVE "${marker}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${source}" -B "${tree}" -G Ninja
        "-DCMAKE_MAKE_PROGRAM=${ninja}" "-DCMAKE_C_COMPILER=${compiler_${arch}}"
        -DCMAKE_BUILD_TYPE=Release -DREPOSITORY_USE_CCACHE=ON
        ${ARGN} COMMAND_ERROR_IS_FATAL ANY)
    graph_key(current "${tree}" "${key}")
    file(WRITE "${marker}" "${current}")
endfunction()
