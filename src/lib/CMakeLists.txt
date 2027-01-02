cmake_minimum_required(VERSION 3.23)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-lib LANGUAGES C)
    include(CTest)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

set(LIBRARY_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")

function(lib_root target)
    get_target_property(target_type ${target} TYPE)
    if(target_type STREQUAL "INTERFACE_LIBRARY")
        target_include_directories(${target} INTERFACE "${LIBRARY_SOURCE_ROOT}")
    else()
        target_include_directories(${target} PUBLIC "${LIBRARY_SOURCE_ROOT}")
    endif()
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/verify_types_pairs.cmake")

add_library(lib-types INTERFACE)
lib_root(lib-types)

if(WIN32)
    set(lib_platform win32)
    target_compile_definitions(lib-types INTERFACE "LIB_EXPORT=__declspec(dllexport)")
    set(module_kind "DLL")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(lib_platform linux)
    target_compile_definitions(lib-types INTERFACE "LIB_EXPORT=__attribute__((visibility(\"default\")))")
    set(module_kind "shared object")
else()
    message(FATAL_ERROR "Unsupported Lib platform: ${CMAKE_SYSTEM_NAME}")
endif()

# Export only the selected declarations, without a source-level dispatcher.
set(native_root "${CMAKE_CURRENT_BINARY_DIR}/include/${lib_platform}")
lib_verify_native_types("${CMAKE_CURRENT_LIST_DIR}/types")
foreach(group IN LISTS types_groups_${lib_platform})
    configure_file("types/${lib_platform}/${group}_interface.h"
        "${native_root}/lib/types/os_${group}_interface.h" COPYONLY)
endforeach()
target_include_directories(lib-types INTERFACE "${native_root}")

include("${CMAKE_CURRENT_LIST_DIR}/base_sources.cmake")
lib_base_sources("${CMAKE_CURRENT_LIST_DIR}/base" platform_sources)
# Keep the full Base contract for process consumers without making
# unrelated programs relink on a loader or path change.
set(process_sources base/${lib_platform}/module.c base/${lib_platform}/process.c)
list(REMOVE_ITEM platform_sources_${lib_platform} ${process_sources})
add_library(lib-base-core STATIC base/sync.c base/clock.c base/input.c base/text.c
    ${platform_sources_${lib_platform}})
if(WIN32)
    target_link_libraries(lib-base-core PRIVATE user32 bcrypt)
endif()
lib_root(lib-base-core)
target_link_libraries(lib-base-core PUBLIC lib-types)
add_library(lib-base STATIC base/process.c ${process_sources})
lib_root(lib-base)
target_compile_definitions(lib-base INTERFACE LIB_BASE_PROCESS_MODULE_KIND="${module_kind}")
target_link_libraries(lib-base PUBLIC lib-base-core)

add_library(lib-window STATIC)
lib_root(lib-window)
target_link_libraries(lib-window PUBLIC lib-types lib-base-core)
if(WIN32)
    target_sources(lib-window PRIVATE window/win32/component.c window/win32/geometry.c
        window/win32/input.c window/win32/mouse.c window/win32/presentation.c)
    target_link_libraries(lib-window PRIVATE user32 gdi32 imm32)
else()
    target_sources(lib-window PRIVATE window/linux/component.c)
endif()

add_library(lib-console STATIC console/console.c console/input.c)
lib_root(lib-console)
target_link_libraries(lib-console PUBLIC lib-types lib-base-core)

add_library(lib-console-broker STATIC console-broker/console.c)
if(WIN32)
    target_sources(lib-console PRIVATE console/win32/console.c
        console/win32/reader.c console/win32/output.c)
else()
    target_sources(lib-console PRIVATE console/linux/console.c)
endif()
lib_root(lib-console-broker)
target_link_libraries(lib-console-broker PUBLIC lib-types lib-base-core lib-console)

if(WIN32)
    target_link_libraries(lib-console PRIVATE user32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(lib-base-core PRIVATE Threads::Threads)
    target_link_libraries(lib-base PRIVATE dl)
endif()

if(LIB_CONSOLE_ONLY)
    return()
endif()

add_library(lib-ini STATIC ini/ini.c)
lib_root(lib-ini)
target_link_libraries(lib-ini PUBLIC lib-types)

add_library(lib-storage STATIC storage/mode.c storage/file.c storage/medium.c storage/${lib_platform}/file.c)
lib_root(lib-storage)
target_link_libraries(lib-storage PUBLIC lib-types lib-base-core)

add_library(lib-audio-pcm STATIC audio/pcm/stream.c)
target_sources(lib-audio-pcm PRIVATE audio/pcm/${lib_platform}/stream.c)
lib_root(lib-audio-pcm)
target_link_libraries(lib-audio-pcm PUBLIC lib-types lib-base-core)

add_library(lib-audio-midi STATIC audio/midi/output.c)
target_sources(lib-audio-midi PRIVATE audio/midi/${lib_platform}/output.c)
lib_root(lib-audio-midi)
target_link_libraries(lib-audio-midi PUBLIC lib-types)

if(WIN32)
    target_link_libraries(lib-audio-pcm PRIVATE ole32)
    target_link_libraries(lib-audio-midi PRIVATE winmm)
endif()

# This build-only aggregate does not create a library-root dependency. Each
# peer root remains independently compilable and names its exact dependencies.
add_library(lib-neutral-corpus INTERFACE)
target_link_libraries(lib-neutral-corpus INTERFACE
    lib-types lib-base lib-window lib-console lib-console-broker lib-ini lib-storage lib-audio-pcm lib-audio-midi)

add_custom_target(lib-verify
    COMMAND "${CMAKE_COMMAND}" -DLIBRARY_ROOT:PATH=${CMAKE_CURRENT_LIST_DIR}
        -P "${CMAKE_CURRENT_LIST_DIR}/verify_manifest.cmake"
    VERBATIM)
