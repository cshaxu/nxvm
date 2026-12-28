cmake_minimum_required(VERSION 3.24)
# Independent x86 guest build. Run in the authorized scratch directory
# with the x86 MSVC tools on PATH and the WDK 7.1 include and lib paths.
find_program(RUNOS_CL32 cl REQUIRED)
include("${CMAKE_CURRENT_LIST_DIR}/addon.cmake")
get_filename_component(bin "${RUNOS_CL32}" DIRECTORY)
set(src "${CMAKE_CURRENT_LIST_DIR}/../../src/app-runos/addon/wddm")
if(RUNOS_NT STREQUAL "vista")
    set(nt 0x0600)
    # WDK 7.1 Vista displib requires revision 1053 even on Vista RTM.
    set(ddi DXGKDDI_INTERFACE_VERSION_VISTA_SP1)
elseif(RUNOS_NT STREQUAL "win7")
    set(nt 0x0601)
    set(ddi DXGKDDI_INTERFACE_VERSION_WIN7)
else()
    message(FATAL_ERROR "Select RUNOS_NT=vista or win7 and matching WDK_LIB")
endif()
set(out "${CMAKE_CURRENT_BINARY_DIR}/runwdm/${RUNOS_NT}")
file(MAKE_DIRECTORY "${out}")
# WDDM 1.0 with DirectX 9 uses the 7.14 series. Keep both PE versions
# tied to the package the guest installed.
find_program(RUNOS_WINDRES NAMES i686-w64-mingw32-windres windres REQUIRED)
file(STRINGS "${src}/runwdm.inf" driver_ver REGEX "^DriverVer=")
string(REGEX REPLACE "^DriverVer=[^,]+," "" version "${driver_ver}")
string(REPLACE "." "," version_tuple "${version}")
function(runos_wddm_version file_name file_type file_subtype)
    configure_file("${src}/version.rc.in" "${out}/${file_name}.rc" @ONLY)
    execute_process(COMMAND "${RUNOS_WINDRES}" -O res -i "${file_name}.rc" -o "${file_name}.res"
        WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
endfunction()
runos_wddm_version(runwdm.sys 3 4)
runos_wddm_version(runumd.dll 2 0)
set(common /nologo /c /TC /W3 /WX /Zl /Zp8 /D_X86_ /Di386
    /DWINVER=${nt} /D_WIN32_WINNT=${nt} /DNTDDI_VERSION=${nt}0000
    /DD3D_UMD_INTERFACE_VERSION=D3D_UMD_INTERFACE_VERSION_VISTA
    /DDXGKDDI_INTERFACE_VERSION=${ddi} /Gz /O2 "/I${WDK_INCLUDE}")
execute_process(COMMAND "${RUNOS_CL32}" ${common} /kernel /DRUNOS_WDDM "${src}/adapter.c" "${src}/../winnt/viewport.c"
    WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${bin}/link.exe" /nologo /driver /machine:x86
    /subsystem:native,6.00 /nodefaultlib /entry:GsDriverEntry@8 /out:runwdm.sys
    adapter.obj viewport.obj runwdm.sys.res "${WDK_LIB}/displib.lib" "${WDK_LIB}/ntoskrnl.lib"
    "${WDK_LIB}/hal.lib" "${WDK_LIB}/BufferOverflowK.lib"
    WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${RUNOS_CL32}" ${common} "${src}/runtime.c"
    WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${bin}/link.exe" /nologo /dll /entry:DllMain@12 /subsystem:windows,6.00 /machine:x86
    /nodefaultlib /out:runumd.dll /export:OpenAdapter=_OpenAdapter@4
    runtime.obj runumd.dll.res "${WDK_LIB}/kernel32.lib" "${WDK_LIB}/BufferOverflowU.lib"
    WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
configure_file("${src}/runwdm.inf" "${out}/runwdm.inf" @ONLY NEWLINE_STYLE CRLF)

if(RUNOS_VERIFY_ADDON)
    set(test "${CMAKE_CURRENT_LIST_DIR}/../../test/app-runos/addon/wddm")
    execute_process(COMMAND "${RUNOS_CL32}" ${common} "${test}/entry.c"
        WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
    foreach(check IN ITEMS allocation mode runtime transfer)
        set(extra)
        if(NOT check STREQUAL "allocation")
            list(APPEND extra entry.obj "${WDK_LIB}/BufferOverflowU.lib")
        endif()
        if(check STREQUAL "transfer")
            list(APPEND extra "${WDK_LIB}/user32.lib" "${WDK_LIB}/gdi32.lib")
        endif()
        execute_process(COMMAND "${RUNOS_CL32}" ${common} "/I${src}" "/Fo${check}-test.obj" "${test}/${check}.c"
            WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
        execute_process(COMMAND "${bin}/link.exe" /nologo /machine:x86 /subsystem:console,6.00
            /nodefaultlib /entry:entry@0 /out:${check}.exe ${check}-test.obj ${extra}
            "${WDK_LIB}/kernel32.lib"
            WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
        if(NOT check STREQUAL "transfer")
            execute_process(COMMAND "${out}/${check}.exe" WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
        endif()
    endforeach()
    # Use the same source for both guests. Only run inside an interactive NT6 session.
    execute_process(COMMAND "${CC32}" -Os -ffreestanding -nostdlib
        -Wall -Wextra -Werror -DCOBJMACROS -D_WIN32_WINNT=0x0600
        -Wl,--entry,_start@0,--subsystem,console:6.00,--strip-all,--no-insert-timestamp
        -o "${out}/glass.exe" "${test}/glass.c" -lshell32 -ldwmapi -ld3d9 -ldxguid -lgdi32 -luser32 -lkernel32
        WORKING_DIRECTORY "${out}" COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${NODE}" "${CMAKE_CURRENT_LIST_DIR}/runvbe.cjs" "${out}" --glass
        COMMAND_ERROR_IS_FATAL ANY)
endif()

# RunOS mounts one read-only add-on disk. Keep verification programs off it.
runos_pack_addon("${out}" --wddm)
