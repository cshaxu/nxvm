cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-nxvm-hardware LANGUAGES C)
    enable_testing()
endif()
if(DEFINED REPOSITORY_TEST_WORK)
    set(test_work "${REPOSITORY_TEST_WORK}/nxvm-hardware")
else()
    set(test_work "${CMAKE_CURRENT_BINARY_DIR}")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

get_filename_component(NXVM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/nxvm-hardware" ABSOLUTE)
if(NOT TARGET nxvm-hardware-adapter)
    add_subdirectory("${NXVM_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/nxvm-hardware")
endif()
set(SHARED_NXVM_HARDWARE_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../register.cmake")
lib_test_register(nxvm-hardware adapter/frame nxvm-hardware-adapter)
shared_test_suite(nxvm-hardware pit825x LINK nxvm-hardware-chip-pit825x CASES
    chips/pit825x/pit_8253
    chips/pit825x/pit_readback
    chips/pit825x/pit_waveform
    chips/pit825x/pit_contract)
shared_test_suite(nxvm-hardware rtc146818 LINK nxvm-hardware-chip-rtc146818 CASES
    chips/rtc146818/rtc_calendar
    chips/rtc146818/rtc_contract)
lib_test_register(nxvm-hardware chips/vl82c420/vl82c420_config nxvm-hardware-chip-vl82c420)
shared_test_suite(nxvm-hardware pic8259 LINK nxvm-hardware-chip-pic8259 CASES
    chips/pic8259/pic_contract
    chips/pic8259/pic_commands)
lib_test_register(nxvm-hardware chips/dma8237/dma_contract nxvm-hardware-chip-dma8237)
shared_test_suite(nxvm-hardware fdc8272 LINK nxvm-hardware-chip-fdc8272 CASES
    chips/fdc8272/fdc_contract
    chips/fdc8272/fdc_records
    chips/fdc8272/fdc_causes)
lib_test_register(nxvm-hardware chips/fdc8272/fdc_allocation nxvm-hardware-chip-fdc8272)
shared_test_suite(nxvm-hardware hdc LINK nxvm-hardware-ata-dma nxvm-hardware-xebec nxvm-hardware-wd1003 nxvm-hardware-chip-hdc CASES
    chips/hdc/hdc_contract
    chips/hdc/hdc_taskfile)
lib_test_register(nxvm-hardware chips/hdc/hdc_allocation "nxvm-hardware-xebec;nxvm-hardware-wd1003;nxvm-hardware-chip-hdc")
nxvm_hardware_firmware_vbe(nxvm-hardware-vbe-fixture "${CMAKE_CURRENT_SOURCE_DIR}/firmware/vbe/fixture.inc")
shared_test_suite(nxvm-hardware vbe LINK nxvm-hardware-chip-svga x86-core-soft CASES firmware/vbe/boot)
target_sources(nxvm-hardware-suite-vbe PRIVATE $<TARGET_OBJECTS:nxvm-hardware-vbe-fixture>)

shared_test_suite(nxvm-hardware optical LINK nxvm-hardware-chip-optical CASES chips/optical/transport)
shared_test_suite(nxvm-hardware svga LINK nxvm-hardware-chip-svga CASES chips/svga/registers)

shared_test_suite(nxvm-hardware video LINK nxvm-hardware-cga nxvm-hardware-chip-video CASES
    chips/video/video_contract
    chips/video/video_inspection
    chips/video/video_allocation
    chips/video/video_text
    chips/video/video_text_status
    chips/video/ega_crtc_boundary_port
    chips/video/ega_sequencer
    chips/video/ega_controller
    chips/video/ega_external
    chips/video/cga_graphics
    chips/video/cga_640
    chips/video/ega_mode10
    chips/video/vga_mode12
    chips/video/ega_planar)
lib_test_register(nxvm-hardware chips/ct-vga/ct_vga_contract nxvm-hardware-chip-ct-vga)
lib_test_register(nxvm-hardware chips/rb5c396/rb5c396_contract nxvm-hardware-chip-rb5c396)
lib_test_register(nxvm-hardware chips/uart16550/uart16550_contract nxvm-hardware-chip-uart16550)
lib_test_register(nxvm-hardware chips/ps2mouse/mouse_contract nxvm-hardware-chip-ps2mouse)
lib_test_register(nxvm-hardware chips/keyboard/keyboard_contract nxvm-hardware-chip-keyboard)
lib_test_register(nxvm-hardware chips/kbc8042/controller_contract "nxvm-hardware-chip-kbc8042;nxvm-hardware-chip-keyboard;nxvm-hardware-chip-ps2mouse")
lib_test_register(nxvm-hardware chips/ppi8255/ppi_contract nxvm-hardware-chip-ppi8255)
lib_test_register(nxvm-hardware chips/xtkeyboard/xt_keyboard_contract nxvm-hardware-chip-xtkeyboard)
include("${CMAKE_CURRENT_LIST_DIR}/board_tests.cmake")
add_custom_target(shared-nxvm-hardware-tests DEPENDS nxvm-hardware-board-tests)

add_test(NAME nxvm-hardware.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_LIST_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_types_boundary.cmake")
add_test(NAME nxvm-hardware.test-ownership COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" "-DTEST_LAYER=nxvm-hardware"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
add_test(NAME nxvm-hardware.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_manifest.cmake")
add_test(NAME nxvm-hardware.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_corpus.cmake")
add_test(NAME nxvm-hardware.verifier-negative COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" "-DPROBE_ROOT=${test_work}/verifier-probe"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_negative.cmake")
add_test(NAME nxvm-hardware.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(
    nxvm-hardware.test-types-boundary
    nxvm-hardware.test-ownership
    nxvm-hardware.manifest
    nxvm-hardware.corpus
    nxvm-hardware.verifier-negative
    nxvm-hardware.test-manifest
    PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
# Whole-corpus negative probes copy the corpus and run without competition.
set_tests_properties(nxvm-hardware.verifier-negative PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)

shared_verify_test_links(nxvm-hardware)
