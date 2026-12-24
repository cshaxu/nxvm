cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-x86-nxvm LANGUAGES C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
if(NOT TARGET types)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../lib" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()
if(NOT TARGET emulator-machine)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../emulator" "${CMAKE_CURRENT_BINARY_DIR}/emulator")
endif()

get_filename_component(X86_NXVM_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

include("${CMAKE_CURRENT_LIST_DIR}/firmware/vbe/build.cmake")

function(x86_nxvm_add_chip target source)
    add_library(${target} STATIC ${source})
    target_include_directories(${target} PUBLIC ${X86_NXVM_SOURCE_ROOT})
    target_link_libraries(${target} PUBLIC types)
endfunction()

x86_nxvm_add_chip(x86-nxvm-chip-pit825x chips/pit825x/pit.c)
x86_nxvm_add_chip(x86-nxvm-chip-rtc146818 chips/rtc146818/rtc.c)
x86_nxvm_add_chip(x86-nxvm-chip-vl82c420 chips/vl82c420/vl82c420.c)
x86_nxvm_add_chip(x86-nxvm-chip-pic8259 chips/pic8259/pic.c)
x86_nxvm_add_chip(x86-nxvm-chip-dma8237 chips/dma8237/dma.c)
x86_nxvm_add_chip(x86-nxvm-chip-fdc8272 chips/fdc8272/fdc.c)
x86_nxvm_add_chip(x86-nxvm-chip-hdc chips/hdc/hdc.c)
x86_nxvm_add_chip(x86-nxvm-chip-optical chips/optical/mmc.c)
target_sources(x86-nxvm-chip-optical PRIVATE chips/optical/atapi.c
    chips/optical/scsi.c chips/optical/mpt.c chips/optical/ohci.c chips/optical/usb_disc.c)
x86_nxvm_add_chip(x86-nxvm-chip-svga chips/svga/svga.c)
x86_nxvm_add_chip(x86-nxvm-chip-video chips/video/video.c)
x86_nxvm_add_chip(x86-nxvm-chip-ct-vga chips/ct-vga/ct_vga.c)
target_link_libraries(x86-nxvm-chip-ct-vga PUBLIC x86-nxvm-chip-video)
x86_nxvm_add_chip(x86-nxvm-chip-rb5c396 chips/rb5c396/rb5c396.c)
x86_nxvm_add_chip(x86-nxvm-chip-uart16550 chips/uart16550/uart16550.c)
x86_nxvm_add_chip(x86-nxvm-chip-ps2mouse chips/ps2mouse/mouse.c)
x86_nxvm_add_chip(x86-nxvm-chip-keyboard chips/keyboard/keyboard.c)
x86_nxvm_add_chip(x86-nxvm-chip-ppi8255 chips/ppi8255/ppi.c)
x86_nxvm_add_chip(x86-nxvm-chip-xtkeyboard chips/xtkeyboard/keyboard.c)
x86_nxvm_add_chip(x86-nxvm-chip-kbc8042 chips/kbc8042/controller.c)
target_link_libraries(x86-nxvm-chip-kbc8042 PUBLIC x86-nxvm-chip-keyboard)


if(NOT TARGET x86-core-machine)
    add_subdirectory("${X86_NXVM_SOURCE_ROOT}/x86-core-soft" "${CMAKE_CURRENT_BINARY_DIR}/x86-core-soft")
endif()
if(NOT TARGET x86-core-machine-api)
    # The standalone fixture has only the reference provider.
    add_library(x86-core-machine-api ALIAS x86-core-machine)
endif()
if(NOT TARGET app-utils-ini)
    add_subdirectory("${X86_NXVM_SOURCE_ROOT}/app-utils" "${CMAKE_CURRENT_BINARY_DIR}/app-utils")
endif()
if(NOT TARGET ibmpc-product)
    add_subdirectory("${X86_NXVM_SOURCE_ROOT}/ibmpc-product" "${CMAKE_CURRENT_BINARY_DIR}/ibmpc-product")
endif()

add_library(x86-nxvm-board-at STATIC board-at/kbc.c board-at/parity.c board-at/wiring.c)
target_include_directories(x86-nxvm-board-at PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-board-at PUBLIC types x86-nxvm-chip-kbc8042 x86-nxvm-chip-keyboard
    x86-nxvm-chip-ps2mouse x86-nxvm-chip-pit825x)

add_library(x86-nxvm-board-xt STATIC board-xt/xt_ppi_keyboard.c)
target_include_directories(x86-nxvm-board-xt PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-board-xt PUBLIC types x86-nxvm-chip-ppi8255)

set(x86_nxvm_board_support_sources
    board-base/floppy.c board-base/rom_validation.c board-base/rom_mapping.c
    board-base/pc_at_rom.c board-base/pc_at_profile.c
    board-base/profile_contract.c board-base/at_assembly.c
    board-base/media_interface.c board-base/display.c
    board-base/pit_bus.c board-base/dma_bus.c
)

# Support and board state use the same ABI for both trace policies.
add_library(x86-nxvm-support-objects OBJECT ${x86_nxvm_board_support_sources})
target_include_directories(x86-nxvm-support-objects PRIVATE ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-support-objects PRIVATE types x86-core-machine-api
    x86-nxvm-chip-pit825x x86-nxvm-chip-dma8237 x86-nxvm-board-at)
add_library(x86-nxvm-board-support STATIC $<TARGET_OBJECTS:x86-nxvm-support-objects>)
target_include_directories(x86-nxvm-board-support PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-board-support PUBLIC types x86-core-machine-api
    x86-nxvm-chip-pit825x x86-nxvm-chip-dma8237 x86-nxvm-board-at)
target_compile_definitions(x86-nxvm-board-support PUBLIC
    X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED=$<IF:$<CONFIG:Debug>,1,0>)

set(x86_nxvm_board_base_sources
    board-base/pic_bus.c board-base/io_apic.c
    board-base/fdc.c board-base/hdc.c board-base/vadp.c
    board-base/board_deadline.c
    board-base/machine_board.c board-base/machine_plan.c
    board-base/machine_display.c)
# Only board_advance records Machine trace events. Keep the common
# objects inside both archives without exporting a second trace policy.
add_library(x86-nxvm-cga STATIC chips/video/cga.c)
target_link_libraries(x86-nxvm-cga PUBLIC x86-nxvm-chip-video)
add_library(x86-nxvm-ata-dma STATIC board-base/ata_dma.c chips/hdc/ata_dma.c)
target_link_libraries(x86-nxvm-ata-dma PUBLIC x86-nxvm-chip-hdc)
add_library(x86-nxvm-xebec STATIC board-base/xebec.c chips/hdc/xebec.c)
target_link_libraries(x86-nxvm-xebec PUBLIC x86-nxvm-chip-hdc)
add_library(x86-nxvm-wd1003 STATIC board-base/wd1003.c chips/hdc/wd1003.c)
target_link_libraries(x86-nxvm-wd1003 PUBLIC x86-nxvm-chip-hdc)

add_library(x86-nxvm-xt-binding STATIC board-base/xt_binding.c)
target_link_libraries(x86-nxvm-xt-binding PUBLIC x86-nxvm-board-xt x86-nxvm-chip-xtkeyboard)

add_library(x86-nxvm-board-objects OBJECT ${x86_nxvm_board_base_sources})
target_include_directories(x86-nxvm-board-objects PRIVATE ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-board-objects PRIVATE x86-nxvm-board-support
    x86-nxvm-chip-pic8259 x86-nxvm-chip-fdc8272 x86-nxvm-chip-hdc x86-nxvm-chip-video
    x86-nxvm-chip-rtc146818)
add_library(x86-nxvm-board-base STATIC board-base/board_advance.c
    $<TARGET_OBJECTS:x86-nxvm-board-objects>)
target_include_directories(x86-nxvm-board-base PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-board-base PUBLIC x86-nxvm-board-support x86-nxvm-chip-pic8259
    x86-nxvm-chip-fdc8272 x86-nxvm-chip-hdc x86-nxvm-chip-video
    x86-nxvm-chip-rtc146818 x86-nxvm-board-at)
target_link_libraries(x86-nxvm-board-base PUBLIC x86-core-machine-api)
target_compile_definitions(x86-nxvm-board-base PUBLIC
    X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED=$<IF:$<CONFIG:Debug>,1,0>)

add_library(x86-nxvm-board-base-observable STATIC EXCLUDE_FROM_ALL
    board-base/board_advance.c $<TARGET_OBJECTS:x86-nxvm-board-objects>
    $<TARGET_OBJECTS:x86-nxvm-support-objects>)
target_include_directories(x86-nxvm-board-base-observable PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-board-base-observable PUBLIC types x86-nxvm-chip-pit825x x86-nxvm-chip-pic8259
    x86-nxvm-chip-dma8237 x86-nxvm-chip-fdc8272 x86-nxvm-chip-hdc x86-nxvm-chip-video
    x86-nxvm-chip-rtc146818 x86-nxvm-board-at)
target_link_libraries(x86-nxvm-board-base-observable PUBLIC x86-core-machine-observable)
target_compile_definitions(x86-nxvm-board-base-observable PUBLIC X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED=1)

add_library(x86-nxvm-machine-media STATIC machine/media/fdd.c machine/media/hdd.c)
target_include_directories(x86-nxvm-machine-media PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-machine-media PUBLIC types storage)

add_library(x86-nxvm-machine-conversion STATIC machine/frame.c machine/keyboard_mapper.c
    machine/mouse_mapper.c)
target_include_directories(x86-nxvm-machine-conversion PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-machine-conversion PUBLIC types kvm-types kvm-base)

add_library(x86-nxvm-machine STATIC machine/preparation.c machine/debug.c
    machine/pc_at_preparation.c machine/executor_state.c machine/debug_adapter.c
    machine/display.c machine/lifecycle.c machine/machine.c machine/control.c
    machine/fault.c machine/runner.c machine/waiting.c machine/machine_devices.c
    machine/machine_info.c)
target_include_directories(x86-nxvm-machine PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-machine PUBLIC types base storage kvm-types kvm-base emulator-machine
    x86-nxvm-machine-media x86-nxvm-machine-conversion x86-nxvm-board-base x86-core-machine-api PRIVATE x86-debug-linear)

add_library(x86-nxvm-product-exact STATIC product/exact.c)
target_link_libraries(x86-nxvm-product-exact PRIVATE types)

add_library(x86-nxvm-product STATIC product/extensions.c product/factory.c product/ini.c product/startup.c)
target_include_directories(x86-nxvm-product PUBLIC ${X86_NXVM_SOURCE_ROOT})
target_link_libraries(x86-nxvm-product PUBLIC x86-nxvm-machine ibmpc-product emulator-product types storage base PRIVATE ibmpc-product-floppy app-utils-ini)

add_custom_target(x86-nxvm-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
