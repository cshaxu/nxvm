cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-ibmpc-hardware LANGUAGES C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
if(NOT TARGET lib-types)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../lib" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()

get_filename_component(NXVM_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

include("${CMAKE_CURRENT_LIST_DIR}/firmware/vbe/build.cmake")

function(ibmpc_hardware_add_chip target source)
    add_library(${target} STATIC ${source})
    target_include_directories(${target} PUBLIC ${NXVM_SOURCE_ROOT})
    target_link_libraries(${target} PUBLIC lib-types)
endfunction()

ibmpc_hardware_add_chip(ibmpc-hardware-chip-pit825x chips/pit825x/pit.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-rtc146818 chips/rtc146818/rtc.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-vl82c420 chips/vl82c420/vl82c420.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-pic8259 chips/pic8259/pic.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-dma8237 chips/dma8237/dma.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-fdc8272 chips/fdc8272/fdc.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-hdc chips/hdc/hdc.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-optical chips/optical/mmc.c)
target_sources(ibmpc-hardware-chip-optical PRIVATE chips/optical/atapi.c
    chips/optical/scsi.c chips/optical/mpt.c chips/optical/ohci.c chips/optical/usb_disc.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-svga chips/svga/svga.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-video chips/video/video.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-ct-vga chips/ct-vga/ct_vga.c)
target_link_libraries(ibmpc-hardware-chip-ct-vga PUBLIC ibmpc-hardware-chip-video)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-rb5c396 chips/rb5c396/rb5c396.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-uart16550 chips/uart16550/uart16550.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-ps2mouse chips/ps2mouse/mouse.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-keyboard chips/keyboard/keyboard.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-ppi8255 chips/ppi8255/ppi.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-xtkeyboard chips/xtkeyboard/keyboard.c)
ibmpc_hardware_add_chip(ibmpc-hardware-chip-kbc8042 chips/kbc8042/controller.c)
target_link_libraries(ibmpc-hardware-chip-kbc8042 PUBLIC ibmpc-hardware-chip-keyboard)


if(NOT TARGET x86-core-soft)
    add_subdirectory("${NXVM_SOURCE_ROOT}/x86-core-soft" "${CMAKE_CURRENT_BINARY_DIR}/x86-core-soft")
endif()
if(NOT TARGET x86-core-machine-api)
    # The standalone fixture has only the reference provider.
    add_library(x86-core-machine-api ALIAS x86-core-soft)
endif()

add_library(ibmpc-hardware-board-at STATIC board-at/kbc.c board-at/parity.c board-at/wiring.c)
target_include_directories(ibmpc-hardware-board-at PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-hardware-board-at PUBLIC lib-types ibmpc-hardware-chip-kbc8042 ibmpc-hardware-chip-keyboard
    ibmpc-hardware-chip-ps2mouse ibmpc-hardware-chip-pit825x)

add_library(ibmpc-hardware-board-xt STATIC board-xt/xt_ppi_keyboard.c)
target_include_directories(ibmpc-hardware-board-xt PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-hardware-board-xt PUBLIC lib-types ibmpc-hardware-chip-ppi8255)

set(nxvm_board_support_sources
    board-base/floppy.c board-base/rom_validation.c board-base/rom_mapping.c
    board-base/pc_at_rom.c board-base/pc_at_profile.c
    board-base/profile_contract.c board-base/at_assembly.c
    board-base/media_interface.c board-base/display.c
    board-base/pit_bus.c board-base/dma_bus.c
)

# Support and board state use the same ABI for both trace policies.
add_library(ibmpc-hardware-support-objects OBJECT ${nxvm_board_support_sources})
target_include_directories(ibmpc-hardware-support-objects PRIVATE ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-hardware-support-objects PRIVATE lib-types x86-core-machine-api
    ibmpc-hardware-chip-pit825x ibmpc-hardware-chip-dma8237 ibmpc-hardware-board-at)
add_library(ibmpc-hardware-board-support STATIC $<TARGET_OBJECTS:ibmpc-hardware-support-objects>)
target_include_directories(ibmpc-hardware-board-support PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-hardware-board-support PUBLIC lib-types x86-core-machine-api
    ibmpc-hardware-chip-pit825x ibmpc-hardware-chip-dma8237 ibmpc-hardware-board-at)
target_compile_definitions(ibmpc-hardware-board-support PUBLIC
    X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED=$<IF:$<CONFIG:Debug>,1,0>)

set(nxvm_board_base_sources
    board-base/pic_bus.c board-base/io_apic.c
    board-base/fdc.c board-base/hdc.c board-base/vadp.c
    board-base/board_deadline.c
    board-base/machine_board.c board-base/machine_plan.c
    board-base/machine_display.c)
# Only board_advance records Machine trace events. Keep the common
# objects inside both archives without exporting a second trace policy.
add_library(ibmpc-hardware-cga STATIC chips/video/cga.c)
target_link_libraries(ibmpc-hardware-cga PUBLIC ibmpc-hardware-chip-video)
add_library(ibmpc-hardware-ata-dma STATIC board-base/ata_dma.c chips/hdc/ata_dma.c)
target_link_libraries(ibmpc-hardware-ata-dma PUBLIC ibmpc-hardware-chip-hdc)
add_library(ibmpc-hardware-xebec STATIC board-base/xebec.c chips/hdc/xebec.c)
target_link_libraries(ibmpc-hardware-xebec PUBLIC ibmpc-hardware-chip-hdc)
add_library(ibmpc-hardware-wd1003 STATIC board-base/wd1003.c chips/hdc/wd1003.c)
target_link_libraries(ibmpc-hardware-wd1003 PUBLIC ibmpc-hardware-chip-hdc)

add_library(ibmpc-hardware-xt-binding STATIC board-base/xt_binding.c)
target_link_libraries(ibmpc-hardware-xt-binding PUBLIC ibmpc-hardware-board-xt ibmpc-hardware-chip-xtkeyboard)

add_library(ibmpc-hardware-board-objects OBJECT ${nxvm_board_base_sources})
target_include_directories(ibmpc-hardware-board-objects PRIVATE ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-hardware-board-objects PRIVATE ibmpc-hardware-board-support
    ibmpc-hardware-chip-pic8259 ibmpc-hardware-chip-fdc8272 ibmpc-hardware-chip-hdc ibmpc-hardware-chip-video
    ibmpc-hardware-chip-rtc146818)
add_library(ibmpc-hardware-board-base STATIC board-base/board_advance.c
    $<TARGET_OBJECTS:ibmpc-hardware-board-objects>)
target_include_directories(ibmpc-hardware-board-base PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-hardware-board-base PUBLIC ibmpc-hardware-board-support ibmpc-hardware-chip-pic8259
    ibmpc-hardware-chip-fdc8272 ibmpc-hardware-chip-hdc ibmpc-hardware-chip-video
    ibmpc-hardware-chip-rtc146818 ibmpc-hardware-board-at)
target_link_libraries(ibmpc-hardware-board-base PUBLIC x86-core-machine-api)
target_compile_definitions(ibmpc-hardware-board-base PUBLIC
    X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED=$<IF:$<CONFIG:Debug>,1,0>)

add_library(ibmpc-hardware-board-base-observable STATIC EXCLUDE_FROM_ALL
    board-base/board_advance.c $<TARGET_OBJECTS:ibmpc-hardware-board-objects>
    $<TARGET_OBJECTS:ibmpc-hardware-support-objects>)
target_include_directories(ibmpc-hardware-board-base-observable PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-hardware-board-base-observable PUBLIC lib-types ibmpc-hardware-chip-pit825x ibmpc-hardware-chip-pic8259
    ibmpc-hardware-chip-dma8237 ibmpc-hardware-chip-fdc8272 ibmpc-hardware-chip-hdc ibmpc-hardware-chip-video
    ibmpc-hardware-chip-rtc146818 ibmpc-hardware-board-at)
target_link_libraries(ibmpc-hardware-board-base-observable PUBLIC x86-core-soft-observable)
target_compile_definitions(ibmpc-hardware-board-base-observable PUBLIC X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED=1)

option(IBMPC_HARDWARE_ADAPTER "Build KVM input and display conversion" ON)
if(IBMPC_HARDWARE_ADAPTER)
    if(NOT TARGET kvm-base)
        add_subdirectory("${NXVM_SOURCE_ROOT}/kvm" "${CMAKE_CURRENT_BINARY_DIR}/kvm")
    endif()
    add_library(ibmpc-hardware-adapter STATIC adapter/frame.c adapter/keyboard_mapper.c
        adapter/mouse_mapper.c)
    target_include_directories(ibmpc-hardware-adapter PUBLIC ${NXVM_SOURCE_ROOT})
    target_link_libraries(ibmpc-hardware-adapter PUBLIC lib-types kvm-types kvm-base)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    get_property(hardware_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    add_custom_target(ibmpc-hardware DEPENDS ${hardware_targets})
endif()

add_custom_target(ibmpc-hardware-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
