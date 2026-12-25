# Retire the legacy cache selector without touching the user's counter files.
unset(REPOSITORY_CORE_PGO_DIRECTORY CACHE)
foreach(flags IN ITEMS CMAKE_C_FLAGS CMAKE_C_FLAGS_RELEASE CMAKE_EXE_LINKER_FLAGS
        CMAKE_EXE_LINKER_FLAGS_RELEASE)
    if("${${flags}}" MATCHES "-f(auto-profile|profile-(use|generate|instr-use|instr-generate|sample-use))")
        message(FATAL_ERROR "Profile flags in ${flags} are not allowed in product builds. Use the standalone Core experiment.")
    endif()
endforeach()
