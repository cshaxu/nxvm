cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-nxvm-hardware LANGUAGES C)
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

function(nxvm_hardware_add_chip target source)
    add_library(${target} STATIC ${source})
    target_include_directories(${target} PUBLIC ${NXVM_SOURCE_ROOT})
    target_link_libraries(${target} PUBLIC lib-types)
endfunction()

nxvm_hardware_add_chip(nxvm-hardware-chip-pit825x chips/pit825x/pit.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-rtc146818 chips/rtc146818/rtc.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-vl82c420 chips/vl82c420/vl82c420.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-pic8259 chips/pic8259/pic.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-dma8237 chips/dma8237/dma.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-fdc8272 chips/fdc8272/fdc.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-hdc chips/hdc/hdc.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-optical chips/optical/mmc.c)
target_sources(nxvm-hardware-chip-optical PRIVATE chips/optical/atapi.c
    chips/optical/scsi.c chips/optical/mpt.c chips/optical/ohci.c chips/optical/usb_disc.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-svga chips/svga/svga.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-video chips/video/video.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-ct-vga chips/ct-vga/ct_vga.c)
target_link_libraries(nxvm-hardware-chip-ct-vga PUBLIC nxvm-hardware-chip-video)
nxvm_hardware_add_chip(nxvm-hardware-chip-rb5c396 chips/rb5c396/rb5c396.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-uart16550 chips/uart16550/uart16550.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-ps2mouse chips/ps2mouse/mouse.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-keyboard chips/keyboard/keyboard.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-ppi8255 chips/ppi8255/ppi.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-xtkeyboard chips/xtkeyboard/keyboard.c)
nxvm_hardware_add_chip(nxvm-hardware-chip-kbc8042 chips/kbc8042/controller.c)
target_link_libraries(nxvm-hardware-chip-kbc8042 PUBLIC nxvm-hardware-chip-keyboard)


if(NOT TARGET x86-core-machine)
    add_subdirectory("${NXVM_SOURCE_ROOT}/x86-core-soft" "${CMAKE_CURRENT_BINARY_DIR}/x86-core-soft")
endif()
if(NOT TARGET x86-core-machine-api)
    # The standalone fixture has only the reference provider.
    add_library(x86-core-machine-api ALIAS x86-core-machine)
endif()

add_library(nxvm-hardware-board-at STATIC board-at/kbc.c board-at/parity.c board-at/wiring.c)
target_include_directories(nxvm-hardware-board-at PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-hardware-board-at PUBLIC lib-types nxvm-hardware-chip-kbc8042 nxvm-hardware-chip-keyboard
    nxvm-hardware-chip-ps2mouse nxvm-hardware-chip-pit825x)

add_library(nxvm-hardware-board-xt STATIC board-xt/xt_ppi_keyboard.c)
target_include_directories(nxvm-hardware-board-xt PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-hardware-board-xt PUBLIC lib-types nxvm-hardware-chip-ppi8255)

set(nxvm_board_support_sources
    board-base/floppy.c board-base/rom_validation.c board-base/rom_mapping.c
    board-base/pc_at_rom.c board-base/pc_at_profile.c
    board-base/profile_contract.c board-base/at_assembly.c
    board-base/media_interface.c board-base/display.c
    board-base/pit_bus.c board-base/dma_bus.c
)

# Support and board state use the same ABI for both trace policies.
add_library(nxvm-hardware-support-objects OBJECT ${nxvm_board_support_sources})
target_include_directories(nxvm-hardware-support-objects PRIVATE ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-hardware-support-objects PRIVATE lib-types x86-core-machine-api
    nxvm-hardware-chip-pit825x nxvm-hardware-chip-dma8237 nxvm-hardware-board-at)
add_library(nxvm-hardware-board-support STATIC $<TARGET_OBJECTS:nxvm-hardware-support-objects>)
target_include_directories(nxvm-hardware-board-support PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-hardware-board-support PUBLIC lib-types x86-core-machine-api
    nxvm-hardware-chip-pit825x nxvm-hardware-chip-dma8237 nxvm-hardware-board-at)
target_compile_definitions(nxvm-hardware-board-support PUBLIC
    X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED=$<IF:$<CONFIG:Debug>,1,0>)

set(nxvm_board_base_sources
    board-base/pic_bus.c board-base/io_apic.c
    board-base/fdc.c board-base/hdc.c board-base/vadp.c
    board-base/board_deadline.c
    board-base/machine_board.c board-base/machine_plan.c
    board-base/machine_display.c)
# Only board_advance records Machine trace events. Keep the common
# objects inside both archives without exporting a second trace policy.
add_library(nxvm-hardware-cga STATIC chips/video/cga.c)
target_link_libraries(nxvm-hardware-cga PUBLIC nxvm-hardware-chip-video)
add_library(nxvm-hardware-ata-dma STATIC board-base/ata_dma.c chips/hdc/ata_dma.c)
target_link_libraries(nxvm-hardware-ata-dma PUBLIC nxvm-hardware-chip-hdc)
add_library(nxvm-hardware-xebec STATIC board-base/xebec.c chips/hdc/xebec.c)
target_link_libraries(nxvm-hardware-xebec PUBLIC nxvm-hardware-chip-hdc)
add_library(nxvm-hardware-wd1003 STATIC board-base/wd1003.c chips/hdc/wd1003.c)
target_link_libraries(nxvm-hardware-wd1003 PUBLIC nxvm-hardware-chip-hdc)

add_library(nxvm-hardware-xt-binding STATIC board-base/xt_binding.c)
target_link_libraries(nxvm-hardware-xt-binding PUBLIC nxvm-hardware-board-xt nxvm-hardware-chip-xtkeyboard)

add_library(nxvm-hardware-board-objects OBJECT ${nxvm_board_base_sources})
target_include_directories(nxvm-hardware-board-objects PRIVATE ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-hardware-board-objects PRIVATE nxvm-hardware-board-support
    nxvm-hardware-chip-pic8259 nxvm-hardware-chip-fdc8272 nxvm-hardware-chip-hdc nxvm-hardware-chip-video
    nxvm-hardware-chip-rtc146818)
add_library(nxvm-hardware-board-base STATIC board-base/board_advance.c
    $<TARGET_OBJECTS:nxvm-hardware-board-objects>)
target_include_directories(nxvm-hardware-board-base PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-hardware-board-base PUBLIC nxvm-hardware-board-support nxvm-hardware-chip-pic8259
    nxvm-hardware-chip-fdc8272 nxvm-hardware-chip-hdc nxvm-hardware-chip-video
    nxvm-hardware-chip-rtc146818 nxvm-hardware-board-at)
target_link_libraries(nxvm-hardware-board-base PUBLIC x86-core-machine-api)
target_compile_definitions(nxvm-hardware-board-base PUBLIC
    X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED=$<IF:$<CONFIG:Debug>,1,0>)

add_library(nxvm-hardware-board-base-observable STATIC EXCLUDE_FROM_ALL
    board-base/board_advance.c $<TARGET_OBJECTS:nxvm-hardware-board-objects>
    $<TARGET_OBJECTS:nxvm-hardware-support-objects>)
target_include_directories(nxvm-hardware-board-base-observable PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-hardware-board-base-observable PUBLIC lib-types nxvm-hardware-chip-pit825x nxvm-hardware-chip-pic8259
    nxvm-hardware-chip-dma8237 nxvm-hardware-chip-fdc8272 nxvm-hardware-chip-hdc nxvm-hardware-chip-video
    nxvm-hardware-chip-rtc146818 nxvm-hardware-board-at)
target_link_libraries(nxvm-hardware-board-base-observable PUBLIC x86-core-machine-observable)
target_compile_definitions(nxvm-hardware-board-base-observable PUBLIC X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED=1)

option(NXVM_HARDWARE_ADAPTER "Build KVM input and display conversion" ON)
if(NXVM_HARDWARE_ADAPTER)
    if(NOT TARGET kvm-base)
        add_subdirectory("${NXVM_SOURCE_ROOT}/kvm" "${CMAKE_CURRENT_BINARY_DIR}/kvm")
    endif()
    add_library(nxvm-hardware-adapter STATIC adapter/frame.c adapter/keyboard_mapper.c
        adapter/mouse_mapper.c)
    target_include_directories(nxvm-hardware-adapter PUBLIC ${NXVM_SOURCE_ROOT})
    target_link_libraries(nxvm-hardware-adapter PUBLIC lib-types kvm-types kvm-base)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    get_property(hardware_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    add_custom_target(nxvm-hardware DEPENDS ${hardware_targets})
endif()

add_custom_target(nxvm-hardware-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
