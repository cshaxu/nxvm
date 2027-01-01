cmake_minimum_required(VERSION 3.23)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-kvm LANGUAGES C)
    set(KVM_LIB_ROOT "${CMAKE_CURRENT_LIST_DIR}/../lib" CACHE PATH "Explicit path to the shared Lib corpus")
    add_subdirectory("${KVM_LIB_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

add_library(kvm-types INTERFACE)
target_include_directories(kvm-types INTERFACE "${CMAKE_CURRENT_LIST_DIR}/..")
target_link_libraries(kvm-types INTERFACE lib-types)

set(KVM_BASE_SOURCES
    base/publisher.c
    base/frame_exchange.c
    base/component.c
    base/hotkey.c
    base/input.c
    base/mailbox.c)
add_library(kvm-base STATIC ${KVM_BASE_SOURCES})
target_link_libraries(kvm-base PUBLIC lib-types lib-base-core kvm-types)

add_library(kvm-window STATIC window/window.c window/geometry.c window/render.c window/motion.c
    window/worker.c window/layout.c window/presentation.c window/events.c)
target_link_libraries(kvm-window PUBLIC lib-types lib-base-core lib-window kvm-base)

add_library(kvm-console STATIC console/console.c console/worker.c)
target_link_libraries(kvm-console PUBLIC lib-types lib-base-core lib-console kvm-base)

add_subdirectory(session)

add_custom_target(kvm-verify
    COMMAND "${CMAKE_COMMAND}" -DKVM_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DKVM_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
