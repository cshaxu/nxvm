cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-x86-nxvm LANGUAGES C)
    enable_testing()
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

get_filename_component(X86_NXVM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/x86-nxvm" ABSOLUTE)
if(NOT TARGET x86-nxvm-product)
    add_subdirectory("${X86_NXVM_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/x86-nxvm")
endif()
set(SHARED_X86_NXVM_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/../register.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/suite.cmake")
shared_register_test(x86-nxvm product/machine x86-nxvm-product)
shared_register_test(x86-nxvm machine/frame x86-nxvm-machine-conversion)
nxvm_suite(pit825x LINK x86-nxvm-chip-pit825x CASES
    chips/pit825x/pit_8253
    chips/pit825x/pit_readback
    chips/pit825x/pit_waveform
    chips/pit825x/pit_contract)
nxvm_suite(rtc146818 LINK x86-nxvm-chip-rtc146818 CASES
    chips/rtc146818/rtc_calendar
    chips/rtc146818/rtc_contract)
shared_register_test(x86-nxvm chips/vl82c420/vl82c420_config x86-nxvm-chip-vl82c420)
nxvm_suite(pic8259 LINK x86-nxvm-chip-pic8259 CASES
    chips/pic8259/pic_contract
    chips/pic8259/pic_commands)
shared_register_test(x86-nxvm chips/dma8237/dma_contract x86-nxvm-chip-dma8237)
nxvm_suite(fdc8272 LINK x86-nxvm-chip-fdc8272 CASES
    chips/fdc8272/fdc_contract
    chips/fdc8272/fdc_records
    chips/fdc8272/fdc_causes)
shared_register_test(x86-nxvm chips/fdc8272/fdc_allocation x86-nxvm-chip-fdc8272)
nxvm_suite(hdc LINK x86-nxvm-ata-dma x86-nxvm-xebec x86-nxvm-wd1003 x86-nxvm-chip-hdc CASES
    chips/hdc/hdc_contract
    chips/hdc/hdc_taskfile)
shared_register_test(x86-nxvm chips/hdc/hdc_allocation "x86-nxvm-xebec;x86-nxvm-wd1003;x86-nxvm-chip-hdc")
x86_nxvm_vbe(x86-nxvm-vbe-fixture "${CMAKE_CURRENT_SOURCE_DIR}/firmware/vbe/fixture.inc")
nxvm_suite(vbe LINK x86-nxvm-chip-svga x86-core-machine CASES firmware/vbe/boot)
target_sources(x86-nxvm-suite-vbe PRIVATE $<TARGET_OBJECTS:x86-nxvm-vbe-fixture>)

nxvm_suite(optical LINK x86-nxvm-chip-optical CASES chips/optical/transport)
nxvm_suite(svga LINK x86-nxvm-chip-svga CASES chips/svga/registers)

nxvm_suite(video LINK x86-nxvm-cga x86-nxvm-chip-video CASES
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
shared_register_test(x86-nxvm chips/ct-vga/ct_vga_contract x86-nxvm-chip-ct-vga)
shared_register_test(x86-nxvm chips/rb5c396/rb5c396_contract x86-nxvm-chip-rb5c396)
shared_register_test(x86-nxvm chips/uart16550/uart16550_contract x86-nxvm-chip-uart16550)
shared_register_test(x86-nxvm chips/ps2mouse/mouse_contract x86-nxvm-chip-ps2mouse)
shared_register_test(x86-nxvm chips/keyboard/keyboard_contract x86-nxvm-chip-keyboard)
shared_register_test(x86-nxvm chips/kbc8042/controller_contract "x86-nxvm-chip-kbc8042;x86-nxvm-chip-keyboard;x86-nxvm-chip-ps2mouse")
shared_register_test(x86-nxvm chips/ppi8255/ppi_contract x86-nxvm-chip-ppi8255)
shared_register_test(x86-nxvm chips/xtkeyboard/xt_keyboard_contract x86-nxvm-chip-xtkeyboard)
shared_register_test(x86-nxvm product/ini x86-nxvm-product)
shared_register_test(x86-nxvm product/factory x86-nxvm-product)
shared_register_test(x86-nxvm product/startup x86-nxvm-product)

# These three host harnesses launch real products or select their binding.
# New integration tests and all fixture headers follow the unit rules by default.
set(host_sources setup/session_ini.c
    integration/product_ini_identity_smoke.c integration/dos/pc_profile_floppy_boot_matrix.c)
string(REPLACE ";" "\\;" host_sources_argument "${host_sources}")

add_test(NAME x86-nxvm.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_LIST_DIR}"
    "-DTEST_HOST_SOURCES=${host_sources_argument}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_types_boundary.cmake")
add_test(NAME x86-nxvm.test-ownership COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" "-DTEST_LAYER=x86-nxvm"
    "-DTEST_HOST_SOURCES=${host_sources_argument}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
add_test(NAME x86-nxvm.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${X86_NXVM_ROOT}" -P "${X86_NXVM_ROOT}/verify_manifest.cmake")
add_test(NAME x86-nxvm.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${X86_NXVM_ROOT}" -P "${X86_NXVM_ROOT}/verify_corpus.cmake")
add_test(NAME x86-nxvm.verifier-negative COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${X86_NXVM_ROOT}" "-DPROBE_ROOT=${CMAKE_CURRENT_BINARY_DIR}/verifier-probe"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_negative.cmake")
add_test(NAME x86-nxvm.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(
    x86-nxvm.test-types-boundary
    x86-nxvm.test-ownership
    x86-nxvm.manifest
    x86-nxvm.corpus
    x86-nxvm.verifier-negative
    x86-nxvm.test-manifest
    PROPERTIES LABELS "unit;x86-nxvm" TIMEOUT 30)
# Whole-corpus negative probes copy the corpus and run without competition.
set_tests_properties(x86-nxvm.verifier-negative PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)

add_custom_target(x86-nxvm-product-tests DEPENDS ${SHARED_X86_NXVM_TEST_TARGETS})
set(SHARED_X86_NXVM_TEST_TARGETS)
include("${CMAKE_CURRENT_LIST_DIR}/board_tests.cmake")
add_custom_target(shared-x86-nxvm-tests DEPENDS x86-nxvm-product-tests
    x86-nxvm-board-tests)
shared_verify_test_links(x86-nxvm)
