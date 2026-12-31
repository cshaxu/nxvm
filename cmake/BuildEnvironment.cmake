include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/Temp.cmake")
get_filename_component(graph_name "${CMAKE_BINARY_DIR}" NAME)
set(REPOSITORY_TEST_WORK "${NXVM_TEMP}/current/graphs/${graph_name}")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
include("${CMAKE_CURRENT_LIST_DIR}/WindowsToolchainVersion.cmake")

# Repository policy is injected by its root or its standalone build tool,
# never by an independently reusable source/test corpus.
get_filename_component(repository_root "${CMAKE_CURRENT_LIST_DIR}/.." REALPATH)
if(CMAKE_GENERATOR MATCHES "^Ninja")
    if(IS_SYMLINK "${repository_root}/build" OR
       IS_SYMLINK "${repository_root}/build/.ninja")
        message(FATAL_ERROR "Ninja cache roots must not be links.")
    endif()
    set(ninja_root "${repository_root}/build/.ninja")
    file(REAL_PATH "${CMAKE_BINARY_DIR}" actual_binary)
    cmake_path(IS_PREFIX ninja_root "${actual_binary}" NORMALIZE inside_ninja)
    if(NOT inside_ninja OR actual_binary STREQUAL ninja_root)
        message(FATAL_ERROR "Ninja build directories must be below ${ninja_root}")
    endif()
endif()

option(REPOSITORY_USE_CCACHE "Use optional repository-local compiler cache" OFF)
if(REPOSITORY_USE_CCACHE)
    find_program(repository_ccache NAMES ccache REQUIRED)
    set(cache_root "${repository_root}/build/.ccache")
    if(IS_SYMLINK "${repository_root}/build" OR IS_SYMLINK "${cache_root}" OR
       IS_SYMLINK "${cache_root}/tmp")
        message(FATAL_ERROR "Compiler cache roots must not be links.")
    endif()
    file(MAKE_DIRECTORY "${cache_root}/tmp")
    set(CMAKE_C_COMPILER_LAUNCHER
        "${repository_ccache};cache_dir=${cache_root};temporary_dir=${cache_root}/tmp;max_size=5G"
        CACHE STRING "Repository compiler cache route" FORCE)
else()
    set(CMAKE_C_COMPILER_LAUNCHER "" CACHE STRING "Compiler cache disabled" FORCE)
endif()

# WinLibs does not lock its LTRANS cache. Keep each linker in its own
# directory within a single-writer Ninja tree. Unit links stay native.
function(repository_cache_lto)
    if(NOT REPOSITORY_USE_CCACHE OR NOT CMAKE_GENERATOR STREQUAL "Ninja" OR
       NOT CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_C_COMPILER_VERSION VERSION_LESS 16)
        return()
    endif()
    set(root "${CMAKE_BINARY_DIR}/ltrans")
    set(version "${root}/${CMAKE_C_COMPILER_VERSION}")
    list(REMOVE_DUPLICATES ARGN)
    foreach(target IN LISTS ARGN)
        get_target_property(kind ${target} TYPE)
        if(NOT kind MATCHES "^(EXECUTABLE|MODULE_LIBRARY)$")
            continue()
        endif()
        set(cache "${version}/${target}")
        if(IS_SYMLINK "${root}" OR IS_SYMLINK "${version}" OR IS_SYMLINK "${cache}")
            message(FATAL_ERROR "LTO cache directories must not be links.")
        endif()
        file(MAKE_DIRECTORY "${cache}")
        target_link_options(${target} PRIVATE "-flto-incremental=${cache}"
            -flto-incremental-cache-size=32)
    endforeach()
endfunction()

# Set options before the portable suites seal their link inputs.
function(repository_portable_tests owner)
    if(CMAKE_HOST_WIN32)
        add_link_options("$<$<C_COMPILER_ID:GNU>:-Wl,--no-insert-timestamp>")
        if(owner STREQUAL "kvm")
            add_link_options("$<$<C_COMPILER_ID:GNU>:-Wl,--stack,8388608>"
                "$<$<C_COMPILER_ID:MSVC>:/STACK:8388608>")
        endif()
    endif()
endfunction()
if(CMAKE_SOURCE_DIR MATCHES "/test/(lib|kvm|emulator|ibmpc-product|x86-debug)$")
    repository_portable_tests("${CMAKE_MATCH_1}")
endif()

# Make registered native unit images comparable without touching products,
# integration probes, libraries or the inputs of independent package builds.
function(repository_unit_images)
    if(NOT MINGW OR NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
        return()
    endif()
    foreach(pkg IN ITEMS lib kvm emulator x86-debug ibmpc-product x86-core-base x86-core-soft x86-core-whp ibmpc-hardware ibmpc-machine)
        set(dir "${repository_root}/test/${pkg}")
        if(NOT CMAKE_SOURCE_DIR STREQUAL dir)
            get_property(children DIRECTORY PROPERTY SUBDIRECTORIES)
            if(NOT dir IN_LIST children)
                continue()
            endif()
        endif()
        # Both scripts derive relative paths from their actual working directory.
        get_property(cases DIRECTORY "${dir}" PROPERTY TESTS)
        foreach(name IN ITEMS kvm.session/frontend_link emulator.verifier-negative)
            if(name IN_LIST cases)
                set_property(TEST "${name}" DIRECTORY "${dir}" PROPERTY WORKING_DIRECTORY "${REPOSITORY_TEST_WORK}/${pkg}")
            endif()
        endforeach()
        # Only the generated build tree persists. Recreate the isolated
        # source import in the normal scratch workspace on every run.
        foreach(name IN ITEMS kvm.session/frontend_link "${pkg}.consumer-link")
            if(name IN_LIST cases)
                set_property(TEST "${name}" DIRECTORY "${dir}" APPEND PROPERTY ENVIRONMENT
                    "LIB_TEST_CONSUMER_CACHE=${repository_root}/build/.ninja/consumer-${graph_name}-${pkg}")
            endif()
        endforeach()
        if(NOT pkg MATCHES "^(x86-core-|nxvm-)")
            continue()
        endif()
        get_property(targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
        foreach(unit IN LISTS targets)
            get_target_property(kind ${unit} TYPE)
            if(kind STREQUAL "EXECUTABLE" AND unit MATCHES "^${pkg}-(test|suite)-" AND
               NOT unit MATCHES "-(integration|links)-")
                target_link_options(${unit} PRIVATE -Wl,--no-insert-timestamp)
                if(CMAKE_SOURCE_DIR STREQUAL dir)
                    target_link_options(${unit} PRIVATE "$<$<CONFIG:Release>:-Wl,--gc-sections>")
                endif()
            endif()
        endforeach()
    endforeach()
endfunction()
cmake_language(DEFER CALL repository_unit_images)
