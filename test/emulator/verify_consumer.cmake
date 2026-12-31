cmake_minimum_required(VERSION 3.23)
if(NOT PROBE_ROOT OR NOT compiler)
    message(FATAL_ERROR "Explicit consumer directory and compiler required")
endif()
file(MAKE_DIRECTORY "${PROBE_ROOT}")
find_program(CMAKE_MAKE_PROGRAM ninja REQUIRED)

# No KVM, Machine, Control or Session implementation in this consumer.
set(leaf "${PROBE_ROOT}/monitor-project")
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/consumer.cmake")
lib_test_consumer_inputs(lib/types emulator/CMakeLists.txt
    emulator/product/CMakeLists.txt emulator/product/monitor.c emulator/product/monitor_interface.h
    emulator/session/result_interface.h)
lib_test_consumer_file("${leaf}" CMakeLists.txt [=[
cmake_minimum_required(VERSION 3.23)
project(monitor-only C)
set(EMULATOR_BUILD_RUNTIME OFF)
add_subdirectory("@shared_src@/emulator" emulator)
add_executable(monitor "${driver}")
target_link_libraries(monitor PRIVATE emulator-product-monitor)
]=])
set(ENV{CCACHE_BASEDIR} "${leaf}")
lib_test_consumer_build("${leaf}" "${compiler}"
    "${CMAKE_CURRENT_LIST_DIR}/product/monitor_smoke.c")
if(configure_consumer)
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${leaf}" -B "${bin}" -G Ninja
        "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
        "-DCMAKE_C_COMPILER=${compiler}" "-Ddriver=${CMAKE_CURRENT_LIST_DIR}/product/monitor_smoke.c"
        COMMAND_ERROR_IS_FATAL ANY)
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${bin}" --parallel 1 COMMAND_ERROR_IS_FATAL ANY)
lib_test_consumer_dependencies()
