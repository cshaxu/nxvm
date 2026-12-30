cmake_minimum_required(VERSION 3.24)
# This standalone cross-build never loads or installs a driver.
include("${CMAKE_CURRENT_LIST_DIR}/addon.cmake")

execute_process(COMMAND "${CC32}" -print-file-name=libvideoprt.a
    OUTPUT_VARIABLE port OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
get_filename_component(lib "${port}" DIRECTORY)
set(src "${CMAKE_CURRENT_LIST_DIR}/../../src/dll-runos/addon/winnt")
set(out "${CMAKE_CURRENT_BINARY_DIR}/runvbe")
file(MAKE_DIRECTORY "${out}")
execute_process(COMMAND "${CC32}" -I "${CMAKE_CURRENT_LIST_DIR}/../../src" -isystem "${lib}/../include/ddk"
    ${runos_addon_flags}
    -Wl,--subsystem,native:5.00,--entry,_DriverEntry@8
    -Wl,--disable-dynamicbase,--disable-nxcompat,--strip-all,--enable-reloc-section
    -Wl,--no-insert-timestamp
    -o "${out}/runvbe.sys" "${src}/runvbe.c" "${src}/surface.c" "${src}/viewport.c" "${src}/../common/vbe.c" -lvideoprt -lntoskrnl
    COMMAND_ERROR_IS_FATAL ANY)
configure_file("${src}/runvbe.inf" "${out}/runvbe.inf" @ONLY NEWLINE_STYLE CRLF)
execute_process(COMMAND "${CC32}" -shared ${runos_addon_flags}
    -Wl,--subsystem,windows:5.00,--entry,0,--kill-at,--strip-all,--no-insert-timestamp
    -o "${out}/runcom.dll" "${src}/runcom.c" -lsetupapi -luser32 -ladvapi32 -lkernel32
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CC32}" ${runos_addon_flags} ${runos_addon_gui}
    -o "${out}/runcom.exe" "${src}/runcom_install.c" -lnewdev -luser32 -lkernel32
    COMMAND_ERROR_IS_FATAL ANY)
configure_file("${src}/runcom.inf" "${out}/runcom.inf" @ONLY NEWLINE_STYLE CRLF)
set(check "")
if(RUNOS_VERIFY_ADDON)
    execute_process(COMMAND "${CC32}" ${runos_addon_flags} ${runos_addon_gui}
        -o "${out}/check.exe" "${CMAKE_CURRENT_LIST_DIR}/../../test/dll-runos/integration/addon/viewport.c"
        -lshell32 -luser32 -ladvapi32 -lkernel32 COMMAND_ERROR_IS_FATAL ANY)
    set(check --check)
endif()
runos_pack_addon("${out}" ${check})
