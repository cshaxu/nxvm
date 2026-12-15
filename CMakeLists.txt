cmake_minimum_required(VERSION 3.23)

include(cmake/BuildEnvironment.cmake)
include(cmake/PublishProducts.cmake)

# The root owns only the toolchain contract and neutral shared corpora.
# Products select their own CMake graph below; no product cache setting is a
# prerequisite for another product's configure path.
project(nxvm LANGUAGES C)

enable_testing()
include(test/register.cmake)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_C_COMPILER_ID MATCHES "^(GNU|MSVC|Clang)$")
    message(FATAL_ERROR "This repository requires GCC, MSVC, or Clang C11 support.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "This repository requires a 32-bit or 64-bit C toolchain.")
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(project_artifact_architecture "x64")
else()
    set(project_artifact_architecture "x86")
endif()
if(DEFINED PROJECT_ARTIFACT_ARCHITECTURE AND
   NOT PROJECT_ARTIFACT_ARCHITECTURE STREQUAL "${project_artifact_architecture}")
    message(FATAL_ERROR
        "PROJECT_ARTIFACT_ARCHITECTURE does not match the selected C toolchain.")
endif()
set(PROJECT_ARTIFACT_ARCHITECTURE "${project_artifact_architecture}")

add_subdirectory(test/tools)
if(NOT WIN32)
    # Match the empty feature macro in the xasm32 bounds fixture.
    add_compile_definitions(_POSIX_C_SOURCE=200809L _DEFAULT_SOURCE=)
endif()

option(REPOSITORY_BUILD_NXVM "Configure NXVM product targets" ON)
option(REPOSITORY_BUILD_MYNES "Configure MyNES product targets" ON)
option(REPOSITORY_BUILD_MYRAIDENII "Configure MyRaidenII product targets" ON)

add_subdirectory(src/lib)
add_subdirectory(src/emulator)
add_subdirectory(src/x86-debug)
add_subdirectory(src/x86-ibmpc)
add_subdirectory(src/x86-core-base)
option(REPOSITORY_BUILD_WHP "Build the Windows x64 hardware executor and native tests" OFF)
if(REPOSITORY_BUILD_WHP)
    if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "WHP requires a Windows x64 target")
    endif()
    add_subdirectory(src/x86-core-whp)
endif()
add_subdirectory(src/x86-core-soft)
# The neutral Core benefits from cross-unit optimization in GCC Release.
# Keep the policy here so independently built packages retain their defaults.
if(WIN32 AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    include(CheckIPOSupported)
    check_ipo_supported(RESULT repository_core_ipo LANGUAGES C)
    if(repository_core_ipo)
        foreach(core_target IN ITEMS x86-core-base x86-core-soft-cpu x86-core-soft-fpu x86-core-machine)
            set_property(TARGET ${core_target} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
            target_compile_options(${core_target} PRIVATE
                "$<$<CONFIG:Release>:-ffat-lto-objects;-ffunction-sections;-fdata-sections>")
        endforeach()
    endif()
endif()
include(cmake/CorePgo.cmake)
add_subdirectory(src/x86-nxvm)
add_subdirectory(test/lib)
add_subdirectory(test/emulator)
add_subdirectory(test/x86-debug)
add_subdirectory(test/x86-ibmpc)
add_subdirectory(test/x86-nxvm)
add_subdirectory(test/x86-core-base)
if(REPOSITORY_BUILD_WHP)
    add_subdirectory(test/x86-core-whp)
endif()
add_subdirectory(test/x86-core-soft)

# The native capture fixture needs its existing larger stack.
if(WIN32 AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_link_options(lib-test-kvm-window-win32-kvm_window_capture_contract PRIVATE
        -Wl,--stack,8388608)
elseif(MSVC)
    target_link_options(lib-test-kvm-window-win32-kvm_window_capture_contract PRIVATE /STACK:8388608)
endif()

if(REPOSITORY_BUILD_NXVM)
    include(cmake/nxvm/NxvmProduct.cmake)
    get_property(base_tests DIRECTORY test/x86-core-base PROPERTY BUILDSYSTEM_TARGETS)
    add_dependencies(build-unit-tests ${base_tests})
    if(REPOSITORY_BUILD_WHP)
        add_dependencies(build-unit-tests x86-core-whp-machine-contract)
        add_dependencies(build-integration-tests x86-core-whp-test-integration-executor
            x86-core-whp-test-integration-machine)
        if(TARGET x86-core-whp-test-integration-cleanup)
            add_dependencies(build-integration-tests x86-core-whp-test-integration-cleanup)
        endif()
        # Reuse the exact Board archive and consumer object. Only replace
        # the link-selected Machine. App targets retain their existing links.
        get_target_property(session_links x86-nxvm-machine INTERFACE_LINK_LIBRARIES)
        list(REMOVE_ITEM session_links x86-nxvm-board-base x86-core-machine)
        get_target_property(board_links x86-nxvm-board-base INTERFACE_LINK_LIBRARIES)
        list(REMOVE_ITEM board_links x86-core-machine)
        add_executable(x86-nxvm-board-contract-whp $<TARGET_OBJECTS:x86-nxvm-board-contract-object>)
        target_link_libraries(x86-nxvm-board-contract-whp PRIVATE
            $<TARGET_FILE:x86-nxvm-machine> ${session_links}
            $<TARGET_FILE:x86-nxvm-board-base> ${board_links} x86-core-whp)
        add_dependencies(x86-nxvm-board-contract-whp x86-nxvm-machine)
        add_test(NAME integration.x86-nxvm-board-contract-whp COMMAND x86-nxvm-board-contract-whp)
        set_tests_properties(integration.x86-nxvm-board-contract-whp PROPERTIES
            LABELS "integration;x86-nxvm" TIMEOUT 30)
        add_dependencies(build-integration-tests x86-nxvm-board-contract-whp)
        add_dependencies(build-unit-tests x86-nxvm-board-contract x86-nxvm-board-contract-whp)
        shared_register_machine_link_check(x86-core-soft x86-nxvm-board-contract)
        shared_register_machine_link_check(x86-core-whp x86-nxvm-board-contract-whp)
    endif()
    add_subdirectory(src/app-mypc110)
    add_subdirectory(test/app-mypc110)
    include(cmake/nxvm/verify_mypc110_boundary.cmake)
    add_subdirectory(src/app-myob300)
    add_subdirectory(test/app-myob300)
endif()

if(REPOSITORY_BUILD_MYNES)
    include(cmake/mynes/MyNesProduct.cmake)
endif()

if(REPOSITORY_BUILD_MYRAIDENII)
    add_subdirectory(src/app-myraidenii)
    add_subdirectory(test/app-myraidenii)
endif()

# The unit graph can link the native code already present in the Core
# archive. Product targets still let GCC link the same archive's LTO IR.
if(repository_core_ipo)
    get_property(core_tests DIRECTORY test/x86-core-soft PROPERTY BUILDSYSTEM_TARGETS)
    get_property(nxvm_tests DIRECTORY test/x86-nxvm PROPERTY BUILDSYSTEM_TARGETS)
    if(TARGET build-unit-tests)
        get_property(native_test_targets TARGET build-unit-tests
            PROPERTY MANUALLY_ADDED_DEPENDENCIES)
        list(REMOVE_ITEM native_test_targets nxvm-firmware-build)
    endif()
    list(APPEND native_test_targets ${core_tests} ${nxvm_tests})
    list(REMOVE_DUPLICATES native_test_targets)
    foreach(test_target IN LISTS native_test_targets)
        get_target_property(test_type ${test_target} TYPE)
        if(test_type STREQUAL "EXECUTABLE")
            target_link_options(${test_target} PRIVATE
                "$<$<CONFIG:Release>:-fno-lto;-Wl,--gc-sections>")
        endif()
    endforeach()
endif()

if(REPOSITORY_BUILD_NXVM)
    get_filename_component(pc_filename "${PROJECT_CURRENT_VM_RUNTIME_PATH}" NAME)
    repository_publish_product(${NXVM_PRODUCT_ARTIFACT_NAME}
        ${PROJECT_CURRENT_VM_ARTIFACT_TARGET} "${pc_filename}")
    if(TARGET mypc110)
        get_target_property(pc110_filename mypc110 MYPC110_ARTIFACT_NAME)
        repository_publish_product(mypc110 mypc110 "${pc110_filename}")
    endif()
    string(REPLACE "." "_" ob300_artifact_version "${NXVM_PC_PRODUCT_VERSION}")
    repository_publish_product(myob300 myob300
        "myob300_${ob300_artifact_version}_${PROJECT_ARTIFACT_ARCHITECTURE}.exe")
endif()
