# This executable has a fixed import library per ABI and width. Do not derive
# its exports, name or dependencies from the list of configured backends.
add_library(exe-nxvm-storage STATIC storage.c)
target_link_libraries(exe-nxvm-storage PRIVATE lib-types)
add_library(exe-nxvm-config OBJECT config.c)
target_link_libraries(exe-nxvm-config PUBLIC lib-ini lib-base lib-storage)
add_library(exe-nxvm-product OBJECT product.c)
target_link_libraries(exe-nxvm-product PUBLIC emulator-product PRIVATE lib-window lib-console)
add_executable(exe-nxvm main.c)
set_target_properties(exe-nxvm PROPERTIES ENABLE_EXPORTS TRUE)
if(WIN32)
    target_sources(exe-nxvm PRIVATE services.def)
    set_target_properties(exe-nxvm PROPERTIES OUTPUT_NAME "nxvm${repository_width}")
else()
    set_target_properties(exe-nxvm PROPERTIES OUTPUT_NAME nxvm)
    set(services "${CMAKE_CURRENT_SOURCE_DIR}/services.def")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${services}")
    file(STRINGS "${services}" symbols REGEX "^[ \t]+(emulator|kvm|lib|exe_nxvm)_")
    list(TRANSFORM symbols STRIP)
    # Keep every service available even when the host never calls it.
    foreach(symbol IN LISTS symbols)
        target_link_options(exe-nxvm PRIVATE "LINKER:--require-defined=${symbol}")
    endforeach()
    list(JOIN symbols ";\n" exports)
    set(script "${CMAKE_CURRENT_BINARY_DIR}/services.map")
    file(CONFIGURE OUTPUT "${script}" CONTENT "{ global:\n@exports@;\nlocal: *; };\n" @ONLY)
    set_property(TARGET exe-nxvm APPEND PROPERTY LINK_DEPENDS "${script}")
    target_link_options(exe-nxvm PRIVATE "LINKER:--version-script=${script}"
        "LINKER:-Map,$<TARGET_FILE:exe-nxvm>.map")
endif()
target_link_libraries(exe-nxvm PRIVATE lib-console exe-nxvm-storage exe-nxvm-config exe-nxvm-product lib-neutral-corpus emulator-snapshot
    INTERFACE lib-types kvm-types)
if(MINGW)
    foreach(target IN ITEMS exe-nxvm exe-nxvm-storage exe-nxvm-config exe-nxvm-product)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endforeach()
    target_link_options(exe-nxvm PRIVATE -Wl,--no-insert-timestamp
        -Wl,--stack,8388608 "LINKER:-Map,$<TARGET_FILE:exe-nxvm>.map")
endif()
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(REPOSITORY_REFRESH_HOST)
        set(stamp "${CMAKE_CURRENT_BINARY_DIR}/host.stamp")
        add_custom_target(exe-nxvm-build-stamp
            COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
            BYPRODUCTS "${stamp}" VERBATIM)
        set_property(SOURCE main.c APPEND PROPERTY OBJECT_DEPENDS "${stamp}")
        add_dependencies(exe-nxvm exe-nxvm-build-stamp)
    endif()
    add_custom_target(candidate-host DEPENDS exe-nxvm)
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/candidate-host.txt"
        CONTENT "$<TARGET_FILE:exe-nxvm>|$<TARGET_FILE_NAME:exe-nxvm>\n")
endif()

# Generate the ABI import archive without building the frontend. CMAKE_DLLTOOL
# can refer to the other width when both MinGW distributions share PATH.
add_library(exe-nxvm-services INTERFACE)
if(MINGW)
    foreach(tool IN ITEMS dlltool as)
        execute_process(COMMAND "${CMAKE_C_COMPILER}" "-print-prog-name=${tool}"
            OUTPUT_VARIABLE path OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
        file(REAL_PATH "${path}" ${tool})
    endforeach()
    set(archive "${CMAKE_CURRENT_BINARY_DIR}/services.a")
    add_custom_command(OUTPUT "${archive}"
        COMMAND "${dlltool}" --as "${as}"
            --dllname "nxvm${repository_width}.exe"
            --def "${CMAKE_CURRENT_SOURCE_DIR}/services.def" --output-lib "${archive}"
        DEPENDS services.def "${dlltool}" "${as}" VERBATIM)
    add_custom_target(exe-nxvm-imports DEPENDS "${archive}")
    add_dependencies(exe-nxvm-services exe-nxvm-imports)
    target_link_libraries(exe-nxvm-services INTERFACE "${archive}" lib-types kvm-types)
elseif(WIN32)
    target_link_libraries(exe-nxvm-services INTERFACE exe-nxvm)
else()
    target_link_libraries(exe-nxvm-services INTERFACE lib-types kvm-types)
endif()
