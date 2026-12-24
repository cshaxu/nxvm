cmake_minimum_required(VERSION 3.23)

# A fresh tree prevents a previous import from satisfying missing dependencies.
get_filename_component(src "${CMAKE_CURRENT_LIST_DIR}/../../../src" ABSOLUTE)
string(RANDOM LENGTH 12 id)
set(root "${CMAKE_CURRENT_BINARY_DIR}/kvm-${id}")
set(lib_dirs types base window console console-broker)
foreach(dir IN LISTS lib_dirs)
    file(COPY "${src}/lib/${dir}" DESTINATION "${root}/lib")
endforeach()
foreach(script IN ITEMS CMakeLists.txt base_sources.cmake verify_diagnostic.cmake verify_system_links.cmake
        verify_types_pairs.cmake verify_fixed_scalars.cmake)
    file(COPY "${src}/lib/${script}" DESTINATION "${root}/lib")
endforeach()
file(COPY "${src}/kvm" DESTINATION "${root}")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/frontend_smoke.c" DESTINATION "${root}/test/kvm/integration")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/../../lib/window" DESTINATION "${root}/test/lib")
file(WRITE "${root}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.23)
project(frontend LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS OFF)
set(LIB_CONSOLE_ONLY ON)
add_subdirectory(lib)
add_subdirectory(kvm)
add_executable(frontend test/kvm/integration/frontend_smoke.c)
include(test/lib/window/support.cmake)
lib_window_test_fixture(frontend desktop)
target_link_libraries(frontend PRIVATE kvm-session lib-console-broker)
target_compile_options(frontend PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
target_link_options(frontend PRIVATE -Wl,-Map=frontend.map)

# Validate both direct and exported edges, including private static dependencies.
include(lib/verify_system_links.cmake)
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/program.txt" CONTENT "$<TARGET_FILE:frontend>")
list(TRANSFORM LIB_DIRS PREPEND "lib-")
set(owners ${LIB_DIRS} kvm-types kvm-base kvm-console kvm-window kvm-session frontend)
foreach(owner IN LISTS owners)
    foreach(property IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_property(edges TARGET ${owner} PROPERTY ${property})
        foreach(edge IN LISTS edges)
            string(REGEX REPLACE "^[$]<LINK_ONLY:([^>]+)>$" "\\1" dep "${edge}")
            if(NOT dep IN_LIST owners)
                string(REGEX REPLACE "^lib-" "" component "${owner}")
                lib_check_native_link("${component}" "${dep}")
            endif()
        endforeach()
    endforeach()
endforeach()
]=])

# Normalize this unique scratch path for compiler caching without reusing a tree.
set(ENV{CCACHE_BASEDIR} "${root}")
set(bin "${root}/out")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${root}" -B "${bin}" -G Ninja
    "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
    "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
    "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
    "-DLIB_DIRS=${lib_dirs}" -DCMAKE_BUILD_TYPE=Release
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${bin}" --target frontend --parallel 2
    COMMAND_ERROR_IS_FATAL ANY)
file(READ "${bin}/frontend.map" link_map)
foreach(archive IN ITEMS lib-base lib-window lib-console lib-console-broker kvm-base kvm-console kvm-window kvm-session)
    if(NOT link_map MATCHES "lib${archive}[.]a[(]")
        message(FATAL_ERROR "Standalone consumer did not link ${archive}")
    endif()
endforeach()
file(READ "${bin}/program.txt" program)
execute_process(COMMAND "${program}" WORKING_DIRECTORY "${bin}"
    COMMAND_ERROR_IS_FATAL ANY)
file(REMOVE_RECURSE "${root}")
