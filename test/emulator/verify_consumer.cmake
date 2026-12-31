cmake_minimum_required(VERSION 3.23)
if(NOT PROBE_ROOT OR NOT compiler)
    message(FATAL_ERROR "Explicit consumer directory and compiler required")
endif()
file(MAKE_DIRECTORY "${PROBE_ROOT}")
find_program(CMAKE_MAKE_PROGRAM ninja REQUIRED)

# No KVM, Machine, Control or Session implementation in this consumer.
set(leaf "${PROBE_ROOT}/monitor-only")
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/consumer.cmake")
file(REMOVE_RECURSE "${leaf}")
file(COPY "${EMULATOR_ROOT}/../lib/types" DESTINATION "${leaf}/lib")
foreach(path IN ITEMS CMakeLists.txt product/CMakeLists.txt product/monitor.c
        product/monitor_interface.h session/result_interface.h)
    get_filename_component(parent "${path}" DIRECTORY)
    file(COPY "${EMULATOR_ROOT}/${path}" DESTINATION "${leaf}/emulator/${parent}")
endforeach()
lib_test_consumer_file("${leaf}" CMakeLists.txt [=[
cmake_minimum_required(VERSION 3.23)
project(monitor-only C)
set(EMULATOR_BUILD_RUNTIME OFF)
add_subdirectory(emulator)
add_executable(monitor "${driver}")
target_link_libraries(monitor PRIVATE emulator-product-monitor)
]=])
set(ENV{CCACHE_BASEDIR} "${leaf}")
lib_test_consumer_build("${leaf}" "${compiler}" "${CMAKE_MAKE_PROGRAM}"
    "${CMAKE_CURRENT_LIST_DIR}/product/monitor_smoke.c")
if(configure_consumer)
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${leaf}" -B "${bin}" -G Ninja
        "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
        "-DCMAKE_C_COMPILER=${compiler}" "-Ddriver=${CMAKE_CURRENT_LIST_DIR}/product/monitor_smoke.c"
        COMMAND_ERROR_IS_FATAL ANY)
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${bin}" --parallel 1 COMMAND_ERROR_IS_FATAL ANY)
