cmake_minimum_required(VERSION 3.24)
# This standalone cross-build never loads or installs a driver.
find_program(CC32 i686-w64-mingw32-gcc REQUIRED)

function(runos_build_runguest output)
    set(src "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../src/app-runos/addon/winnt")
    execute_process(COMMAND "${CC32}" -I "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../src"
        -Os -ffreestanding -nostdlib -Wall -Werror -std=c11
        -Wl,--subsystem,windows:5.00,--entry,_start@0,--strip-all,--no-insert-timestamp
        -o "${output}/runguest.exe" "${src}/runguest.c" "${src}/../common/vbe.c"
        -luser32 -ladvapi32 -lkernel32 COMMAND_ERROR_IS_FATAL ANY)
endfunction()

if(NOT CMAKE_CURRENT_LIST_FILE STREQUAL CMAKE_SCRIPT_MODE_FILE)
    return()
endif()

execute_process(COMMAND "${CC32}" -print-file-name=libvideoprt.a
    OUTPUT_VARIABLE port OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
get_filename_component(lib "${port}" DIRECTORY)
set(src "${CMAKE_CURRENT_LIST_DIR}/../../src/app-runos/addon/winnt")
set(out "${CMAKE_CURRENT_BINARY_DIR}/runvbe")
file(MAKE_DIRECTORY "${out}")
execute_process(COMMAND "${CC32}" -I "${CMAKE_CURRENT_LIST_DIR}/../../src" -isystem "${lib}/../include/ddk"
    -Os -ffreestanding -nostdlib -Wall -Werror -std=c11
    -Wl,--subsystem,native:5.00,--entry,_DriverEntry@8
    -Wl,--disable-dynamicbase,--disable-nxcompat,--strip-all,--enable-reloc-section
    -Wl,--no-insert-timestamp
    -o "${out}/runvbe.sys" "${src}/runvbe.c" "${src}/surface.c" "${src}/viewport.c" "${src}/../common/vbe.c" -lvideoprt -lntoskrnl
    COMMAND_ERROR_IS_FATAL ANY)
runos_build_runguest("${out}")
configure_file("${src}/runvbe.inf" "${out}/runvbe.inf" @ONLY NEWLINE_STYLE CRLF)
execute_process(COMMAND "${CC32}" -shared -Os -ffreestanding -nostdlib -Wall -Werror -std=c11
    -Wl,--subsystem,windows:5.00,--entry,0,--kill-at,--strip-all,--no-insert-timestamp
    -o "${out}/runcom.dll" "${src}/runcom.c" -lsetupapi -luser32 -ladvapi32 -lkernel32
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CC32}" -Os -ffreestanding -nostdlib -Wall -Werror -std=c11
    -Wl,--subsystem,windows:5.00,--entry,_start@0,--strip-all,--no-insert-timestamp
    -o "${out}/runcom.exe" "${src}/runcom_install.c" -lnewdev -luser32 -lkernel32
    COMMAND_ERROR_IS_FATAL ANY)
configure_file("${src}/runcom.inf" "${out}/runcom.inf" @ONLY NEWLINE_STYLE CRLF)
find_program(NODE node REQUIRED)
if(RUNOS_VERIFY_ADDON)
    execute_process(COMMAND "${CC32}" -Os -ffreestanding -nostdlib -Wall -Werror -std=c11
        -Wl,--subsystem,windows:5.00,--entry,_start@0,--strip-all,--no-insert-timestamp
        -o "${out}/check.exe" "${CMAKE_CURRENT_LIST_DIR}/../../test/app-runos/integration/addon/viewport.c"
        -lshell32 -luser32 -ladvapi32 -lkernel32 COMMAND_ERROR_IS_FATAL ANY)
    set(check --check)
endif()
execute_process(COMMAND "${NODE}" "${CMAKE_CURRENT_LIST_DIR}/runvbe.cjs" "${out}" ${check}
    COMMAND_ERROR_IS_FATAL ANY)
