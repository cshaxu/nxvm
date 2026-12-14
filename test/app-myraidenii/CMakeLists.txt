cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(myraidenii-tests LANGUAGES C)
    enable_testing()
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/lib" lib)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/x86-core-soft" x86-core-soft)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../src/app-myraidenii" myraidenii)
endif()
find_program(MYRAIDENII_NODE NAMES node REQUIRED)
add_test(NAME myraidenii.unit.tools.rom-inventory
    COMMAND "${MYRAIDENII_NODE}" "${CMAKE_CURRENT_LIST_DIR}/unit/tools/rom_inventory_smoke.js"
        "${CMAKE_CURRENT_BINARY_DIR}/rom-inventory")
set_tests_properties(myraidenii.unit.tools.rom-inventory PROPERTIES
    LABELS "unit;myraidenii" TIMEOUT 60)
add_subdirectory(unit/core)
add_subdirectory(unit/machine)
add_subdirectory(unit/product)
add_subdirectory(integration)
