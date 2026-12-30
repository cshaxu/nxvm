# Shared x86 guest helper and FAT12 packaging for both display drivers.
find_program(CC32 i686-w64-mingw32-gcc REQUIRED)
find_program(NODE node REQUIRED)
set(runos_addon_flags -Os -ffreestanding -nostdlib -Wall -Werror -std=c11)
set(runos_addon_gui -Wl,--subsystem,windows:5.00,--entry,_start@0,--strip-all,--no-insert-timestamp)

function(runos_pack_addon output)
    set(src "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../src/dll-runos/addon/winnt")
    execute_process(COMMAND "${CC32}" -I "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../src"
        ${runos_addon_flags} ${runos_addon_gui}
        -o "${output}/runguest.exe" "${src}/runguest.c" "${src}/../common/vbe.c"
        -luser32 -ladvapi32 -lkernel32 COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${NODE}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/runvbe.cjs" "${output}" ${ARGN}
        COMMAND_ERROR_IS_FATAL ANY)
endfunction()
