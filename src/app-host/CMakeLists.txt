# This executable has a fixed import library per ABI and width. Do not derive
# its exports, name or dependencies from the list of configured backends.
add_executable(app-host main.c config.c services.def)
set_target_properties(app-host PROPERTIES ENABLE_EXPORTS TRUE
    OUTPUT_NAME "nxvm${repository_width}")
target_link_libraries(app-host PRIVATE lib-neutral-corpus emulator-product emulator-snapshot
    INTERFACE lib-types kvm-types)
if(MINGW)
    target_compile_options(app-host PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_link_options(app-host PRIVATE -Wl,--no-insert-timestamp
        -Wl,--stack,8388608 "LINKER:-Map,$<TARGET_FILE:app-host>.map")
endif()
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(REPOSITORY_REFRESH_HOST)
        set(stamp "${CMAKE_CURRENT_BINARY_DIR}/host.stamp")
        add_custom_target(app-host-build-stamp
            COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
            BYPRODUCTS "${stamp}" VERBATIM)
        set_property(SOURCE main.c APPEND PROPERTY OBJECT_DEPENDS "${stamp}")
        add_dependencies(app-host app-host-build-stamp)
    endif()
    add_custom_target(candidate-host DEPENDS app-host)
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/candidate-host.txt"
        CONTENT "$<TARGET_FILE:app-host>|$<TARGET_FILE_NAME:app-host>\n")
endif()

# Generate the ABI import archive without building the frontend. CMAKE_DLLTOOL
# can refer to the other width when both MinGW distributions share PATH.
add_library(app-host-services INTERFACE)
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
    add_custom_target(app-host-imports DEPENDS "${archive}")
    add_dependencies(app-host-services app-host-imports)
    target_link_libraries(app-host-services INTERFACE "${archive}" lib-types kvm-types)
else()
    target_link_libraries(app-host-services INTERFACE app-host)
endif()
