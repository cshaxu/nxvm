cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-nxvm-product LANGUAGES C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
if(NOT TARGET types)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../lib" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()

get_filename_component(NXVM_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

if(NOT TARGET nxvm-machine)
    add_subdirectory("${NXVM_SOURCE_ROOT}/nxvm-machine" "${CMAKE_CURRENT_BINARY_DIR}/nxvm-machine")
endif()
if(NOT TARGET app-utils-ini)
    add_subdirectory("${NXVM_SOURCE_ROOT}/app-utils" "${CMAKE_CURRENT_BINARY_DIR}/app-utils")
endif()
if(NOT TARGET ibmpc-product)
    add_subdirectory("${NXVM_SOURCE_ROOT}/ibmpc-product" "${CMAKE_CURRENT_BINARY_DIR}/ibmpc-product")
endif()

add_library(nxvm-product-exact STATIC composition/exact.c)
target_link_libraries(nxvm-product-exact PRIVATE types)

add_library(nxvm-product STATIC composition/extensions.c composition/factory.c composition/ini.c composition/startup.c)
target_include_directories(nxvm-product PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-product PUBLIC nxvm-machine ibmpc-product emulator-product types storage base PRIVATE ibmpc-product-floppy app-utils-ini)

add_custom_target(nxvm-product-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
