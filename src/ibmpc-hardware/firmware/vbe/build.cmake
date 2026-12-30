# Caller owns profile selection. The firmware package owns all build inputs.
function(ibmpc_hardware_firmware_vbe target profile)
    find_program(ibmpc_hardware_firmware_vbe_nasm nasm REQUIRED)
    set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    set(image "${CMAKE_CURRENT_BINARY_DIR}/${target}.c")
    set(source "${root}/vbe.asm")
    set(layout "${root}/../../chips/svga/svga_interface.h")
    add_custom_command(OUTPUT "${image}"
        COMMAND "${CMAKE_COMMAND}" "-DNASM=${ibmpc_hardware_firmware_vbe_nasm}" "-DINPUT=${source}"
            "-DPROFILE=${profile}" "-DLAYOUT=${layout}" "-DOUTPUT=${image}"
            -P "${root}/image.cmake"
        DEPENDS "${source}" "${profile}" "${layout}" "${root}/image.cmake"
            "${ibmpc_hardware_firmware_vbe_nasm}" VERBATIM)
    add_library(${target} OBJECT "${image}")
    target_include_directories(${target} PRIVATE "${root}/../../.."
        "$<TARGET_PROPERTY:lib-types,INTERFACE_INCLUDE_DIRECTORIES>")
endfunction()
