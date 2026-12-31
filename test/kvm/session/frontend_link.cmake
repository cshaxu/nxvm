cmake_minimum_required(VERSION 3.23)

set(root "${CMAKE_CURRENT_BINARY_DIR}/frontend-project")
include("${CMAKE_CURRENT_LIST_DIR}/../../lib/support/consumer.cmake")
set(lib_dirs types base window console console-broker)
list(TRANSFORM lib_dirs PREPEND "lib/" OUTPUT_VARIABLE providers)
lib_test_consumer_inputs(kvm ${providers} lib/CMakeLists.txt lib/base_sources.cmake
    lib/verify_diagnostic.cmake lib/verify_system_links.cmake lib/verify_types_pairs.cmake lib/verify_fixed_scalars.cmake)
# Independent consumer for the linker only. Never start a native session.
set(consumer_source [=[
#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"

int main(void)
{
    return kvm_session_destroy(LIB_NULL) != lib_console_broker_destroy(LIB_NULL);
}
]=])
lib_test_consumer_file("${root}" "frontend.c" "${consumer_source}")
lib_test_consumer_file("${root}" CMakeLists.txt [=[
cmake_minimum_required(VERSION 3.23)
project(frontend LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS OFF)
set(LIB_CONSOLE_ONLY ON)
add_subdirectory("@shared_src@/lib" lib)
add_subdirectory("@shared_src@/kvm" kvm)
add_executable(frontend frontend.c)
target_link_libraries(frontend PRIVATE kvm-session lib-console-broker)
target_compile_options(frontend PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
target_link_options(frontend PRIVATE -Wl,-Map=frontend.map)

# Validate both direct and exported edges, including private static dependencies.
include("@shared_src@/lib/verify_system_links.cmake")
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

set(ENV{CCACHE_BASEDIR} "${root}")
lib_test_consumer_build("${root}" "${CMAKE_C_COMPILER}")
if(configure_consumer)
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${root}" -B "${bin}" -G Ninja
        "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
        "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
        "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
        "-DLIB_DIRS=${lib_dirs}" -DCMAKE_BUILD_TYPE=Release
        COMMAND_ERROR_IS_FATAL ANY)
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${bin}" --target frontend --parallel 2
    COMMAND_ERROR_IS_FATAL ANY)
lib_test_consumer_dependencies()
file(READ "${bin}/frontend.map" link_map)
foreach(archive IN ITEMS lib-base lib-window lib-console lib-console-broker kvm-base kvm-console kvm-window kvm-session)
    if(NOT link_map MATCHES "lib${archive}[.]a[(]")
        message(FATAL_ERROR "Standalone consumer did not link ${archive}")
    endif()
endforeach()
