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

function(library_root target)
    get_target_property(target_type ${target} TYPE)
    if(target_type STREQUAL "INTERFACE_LIBRARY")
        target_include_directories(${target} INTERFACE "${LIBRARY_SOURCE_ROOT}")
    else()
        target_include_directories(${target} PUBLIC "${LIBRARY_SOURCE_ROOT}")
    endif()
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/verify_types_pairs.cmake")

add_library(types INTERFACE)
library_root(types)

if(WIN32)
    set(lib_platform win32)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(lib_platform linux)
else()
    message(FATAL_ERROR "Unsupported Lib platform: ${CMAKE_SYSTEM_NAME}")
endif()

# Export only the selected declarations, without a source-level dispatcher.
set(native_root "${CMAKE_CURRENT_BINARY_DIR}/include/${lib_platform}")
verify_native_types("${CMAKE_CURRENT_LIST_DIR}/types")
foreach(group IN LISTS types_groups_${lib_platform})
    configure_file("types/${lib_platform}/${group}_interface.h"
        "${native_root}/lib/types/os_${group}_interface.h" COPYONLY)
endforeach()
target_include_directories(types INTERFACE "${native_root}")

include("${CMAKE_CURRENT_LIST_DIR}/base_sources.cmake")
base_sources("${CMAKE_CURRENT_LIST_DIR}/base" "${lib_platform}" platform_sources)
add_library(base STATIC base/sync.c base/clock.c base/input.c base/process.c base/text.c ${platform_sources})
if(WIN32)
    target_link_libraries(base PRIVATE user32 bcrypt)
endif()
library_root(base)
target_link_libraries(base PUBLIC types)

add_library(window STATIC)
library_root(window)
target_link_libraries(window PUBLIC types base)
if(WIN32)
    target_sources(window PRIVATE window/win32/component.c window/win32/geometry.c
        window/win32/input.c window/win32/mouse.c window/win32/presentation.c)
    target_link_libraries(window PRIVATE user32 gdi32)
else()
    target_sources(window PRIVATE window/linux/component.c)
endif()

add_library(console STATIC console/console.c console/input.c)
library_root(console)
target_link_libraries(console PUBLIC types base)

add_library(console-broker STATIC console-broker/console.c)
if(WIN32)
    target_sources(console PRIVATE console/win32/console.c
        console/win32/reader.c console/win32/output.c)
else()
    target_sources(console PRIVATE console/linux/console.c)
endif()
library_root(console-broker)
target_link_libraries(console-broker PUBLIC types base console)

if(WIN32)
    target_link_libraries(console PRIVATE user32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(base PRIVATE Threads::Threads)
endif()

if(LIB_CONSOLE_ONLY)
    return()
endif()

add_library(storage STATIC storage/mode.c storage/file.c storage/medium.c storage/${lib_platform}/file.c)
library_root(storage)
target_link_libraries(storage PUBLIC types base)

add_library(audio-pcm STATIC audio/pcm/stream.c)
target_sources(audio-pcm PRIVATE audio/pcm/${lib_platform}/stream.c)
library_root(audio-pcm)
target_link_libraries(audio-pcm PUBLIC types base)

add_library(audio-midi STATIC audio/midi/output.c)
target_sources(audio-midi PRIVATE audio/midi/${lib_platform}/output.c)
library_root(audio-midi)
target_link_libraries(audio-midi PUBLIC types)

if(WIN32)
    target_link_libraries(audio-pcm PRIVATE ole32)
    target_link_libraries(audio-midi PRIVATE winmm)
endif()

# This build-only aggregate does not create a library-root dependency. Each
# peer root remains independently compilable and names its exact dependencies.
add_library(lib-neutral-corpus INTERFACE)
target_link_libraries(lib-neutral-corpus INTERFACE
    types base window console console-broker storage audio-pcm audio-midi)

add_custom_target(lib-verify-manifest
    COMMAND "${CMAKE_COMMAND}" -DLIBRARY_ROOT:PATH=${CMAKE_CURRENT_LIST_DIR}
        -P "${CMAKE_CURRENT_LIST_DIR}/verify_manifest.cmake"
    VERBATIM)
