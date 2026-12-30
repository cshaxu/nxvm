cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-ibmpc-hardware LANGUAGES C)
    enable_testing()
endif()
if(DEFINED REPOSITORY_TEST_WORK)
    set(test_work "${REPOSITORY_TEST_WORK}/ibmpc-hardware")
else()
    set(test_work "${CMAKE_CURRENT_BINARY_DIR}")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

get_filename_component(NXVM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/ibmpc-hardware" ABSOLUTE)
if(NOT TARGET ibmpc-hardware-adapter)
    add_subdirectory("${NXVM_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/ibmpc-hardware")
endif()
set(SHARED_IBMPC_HARDWARE_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../register.cmake")
lib_test_register(ibmpc-hardware adapter/frame ibmpc-hardware-adapter)
shared_test_suite(ibmpc-hardware pit825x LINK ibmpc-hardware-chip-pit825x CASES
    chips/pit825x/pit_8253
    chips/pit825x/pit_readback
    chips/pit825x/pit_waveform
    chips/pit825x/pit_contract)
shared_test_suite(ibmpc-hardware rtc146818 LINK ibmpc-hardware-chip-rtc146818 CASES
    chips/rtc146818/rtc_calendar
    chips/rtc146818/rtc_contract)
lib_test_register(ibmpc-hardware chips/vl82c420/vl82c420_config ibmpc-hardware-chip-vl82c420)
shared_test_suite(ibmpc-hardware pic8259 LINK ibmpc-hardware-chip-pic8259 CASES
    chips/pic8259/pic_contract
    chips/pic8259/pic_commands)
lib_test_register(ibmpc-hardware chips/dma8237/dma_contract ibmpc-hardware-chip-dma8237)
shared_test_suite(ibmpc-hardware fdc8272 LINK ibmpc-hardware-chip-fdc8272 CASES
    chips/fdc8272/fdc_contract
    chips/fdc8272/fdc_records
    chips/fdc8272/fdc_causes)
lib_test_register(ibmpc-hardware chips/fdc8272/fdc_allocation ibmpc-hardware-chip-fdc8272)
shared_test_suite(ibmpc-hardware hdc LINK ibmpc-hardware-ata-dma ibmpc-hardware-xebec ibmpc-hardware-wd1003 ibmpc-hardware-chip-hdc CASES
    chips/hdc/hdc_contract
    chips/hdc/hdc_taskfile)
lib_test_register(ibmpc-hardware chips/hdc/hdc_allocation "ibmpc-hardware-xebec;ibmpc-hardware-wd1003;ibmpc-hardware-chip-hdc")
ibmpc_hardware_firmware_vbe(ibmpc-hardware-vbe-fixture "${CMAKE_CURRENT_SOURCE_DIR}/firmware/vbe/fixture.inc")
shared_test_suite(ibmpc-hardware vbe LINK ibmpc-hardware-chip-svga x86-core-soft CASES firmware/vbe/boot)
target_sources(ibmpc-hardware-suite-vbe PRIVATE $<TARGET_OBJECTS:ibmpc-hardware-vbe-fixture>)

shared_test_suite(ibmpc-hardware optical LINK ibmpc-hardware-chip-optical CASES chips/optical/transport)
shared_test_suite(ibmpc-hardware svga LINK ibmpc-hardware-chip-svga CASES chips/svga/registers)

shared_test_suite(ibmpc-hardware video LINK ibmpc-hardware-cga ibmpc-hardware-chip-video CASES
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
lib_test_register(ibmpc-hardware chips/ct-vga/ct_vga_contract ibmpc-hardware-chip-ct-vga)
lib_test_register(ibmpc-hardware chips/rb5c396/rb5c396_contract ibmpc-hardware-chip-rb5c396)
lib_test_register(ibmpc-hardware chips/uart16550/uart16550_contract ibmpc-hardware-chip-uart16550)
lib_test_register(ibmpc-hardware chips/ps2mouse/mouse_contract ibmpc-hardware-chip-ps2mouse)
lib_test_register(ibmpc-hardware chips/keyboard/keyboard_contract ibmpc-hardware-chip-keyboard)
lib_test_register(ibmpc-hardware chips/kbc8042/controller_contract "ibmpc-hardware-chip-kbc8042;ibmpc-hardware-chip-keyboard;ibmpc-hardware-chip-ps2mouse")
lib_test_register(ibmpc-hardware chips/ppi8255/ppi_contract ibmpc-hardware-chip-ppi8255)
lib_test_register(ibmpc-hardware chips/xtkeyboard/xt_keyboard_contract ibmpc-hardware-chip-xtkeyboard)
include("${CMAKE_CURRENT_LIST_DIR}/board_tests.cmake")
add_custom_target(shared-ibmpc-hardware-tests DEPENDS ibmpc-hardware-board-tests)

add_test(NAME ibmpc-hardware.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_LIST_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_types_boundary.cmake")
add_test(NAME ibmpc-hardware.test-ownership COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" "-DTEST_LAYER=ibmpc-hardware"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
add_test(NAME ibmpc-hardware.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_manifest.cmake")
add_test(NAME ibmpc-hardware.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" -P "${NXVM_ROOT}/verify_corpus.cmake")
add_test(NAME ibmpc-hardware.verifier-negative COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${NXVM_ROOT}" "-DPROBE_ROOT=${test_work}/verifier-probe"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_negative.cmake")
add_test(NAME ibmpc-hardware.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(
    ibmpc-hardware.test-types-boundary
    ibmpc-hardware.test-ownership
    ibmpc-hardware.manifest
    ibmpc-hardware.corpus
    ibmpc-hardware.verifier-negative
    ibmpc-hardware.test-manifest
    PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
# Whole-corpus negative probes copy the corpus and run without competition.
set_tests_properties(ibmpc-hardware.verifier-negative PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)

shared_verify_test_links(ibmpc-hardware)
