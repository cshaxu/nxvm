if(CMAKE_BUILD_TYPE STREQUAL "Release" AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set(nxvm_release_flags "${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_RELEASE}")
    if(NOT nxvm_release_flags MATCHES "(^|[ \t])-O(1|2|3|s|z|fast)([ \t]|$)" OR
       nxvm_release_flags MATCHES "(^|[ \t])-O0([ \t]|$)")
        message(FATAL_ERROR "NXVM Release requires optimized C compiler flags")
    endif()
endif()

add_executable(nxvm-firmware-build EXCLUDE_FROM_ALL
    src/app-default/firmware/build.c)
target_link_libraries(nxvm-firmware-build PRIVATE x86-debug-xasm32 lib-storage)

set(nxvm_default_firmware_sources)
foreach(unit IN ITEMS entry boot video equipment memory system floppy_post
    floppy_irq floppy disk disk_irq keyboard_irq keyboard rtc_post timer_irq clock
    dma_post pic_post pit_post)
    list(APPEND nxvm_default_firmware_sources
        "${CMAKE_SOURCE_DIR}/src/app-default/firmware/${unit}.asm")
endforeach()
set(nxvm_default_firmware_rom "${CMAKE_BINARY_DIR}/generated/default-pc-at.rom")
include(cmake/nxvm/NxvmProductProfile.cmake)
add_custom_command(OUTPUT "${nxvm_default_firmware_rom}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/generated"
    COMMAND nxvm-firmware-build "${CMAKE_SOURCE_DIR}/src/app-default/firmware"
        "${nxvm_default_firmware_rom}" "${NXVM_PROFILE_FONT}"
    DEPENDS nxvm-firmware-build ${nxvm_default_firmware_sources} "${NXVM_PROFILE_FONT}"
    COMMENT "Assembling project-owned default BIOS with selected BYOB font" VERBATIM)

function(pc_product_binding)
    add_library(app-${NXVM_APP_NAME}-binding STATIC ${NXVM_PRODUCT_BINDING})
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(app-${NXVM_APP_NAME}-binding PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    target_compile_definitions(app-${NXVM_APP_NAME}-binding PUBLIC
        VM_PRODUCT_BINDING_HEADER="${NXVM_PRODUCT_BINDING_HEADER}")
    target_include_directories(app-${NXVM_APP_NAME}-binding PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_BINARY_DIR}/generated"
    )
    target_link_libraries(app-${NXVM_APP_NAME}-binding PUBLIC
        ibmpc-product
        ibmpc-machine-backend
        emulator-session
        x86-debug-product
        x86-debug-xasm32
        app-${NXVM_APP_NAME}-machine
        lib-storage
        lib-base)

    ibmpc_machine_backend_request(app-${NXVM_APP_NAME}-binding)
endfunction()
pc_product_binding()

# Each VM module contains only the selected binding and firmware.
function(add_current_vm_artifact target version)
    if(NOT version MATCHES "^[0-9]+[.][0-9]+[.][0-9]+[.][0-9]+$")
        message(FATAL_ERROR "Invalid NXVM current artifact version: ${version}")
    endif()
    add_library(app-${NXVM_APP_NAME}-entry OBJECT EXCLUDE_FROM_ALL "${NXVM_PRODUCT_ENTRY}")
    target_link_libraries(app-${NXVM_APP_NAME}-entry PRIVATE app-${NXVM_APP_NAME}-binding)
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(app-${NXVM_APP_NAME}-entry PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    ibmpc_machine_backend_add_product(${target} "$<TARGET_OBJECTS:app-${NXVM_APP_NAME}-entry>"
        "${PROJECT_ARTIFACT_ARCHITECTURE}" app-${NXVM_APP_NAME}-binding app-${NXVM_APP_NAME}-firmware)
    x86_core_select_machine(${target} x86-core-soft)
    if(REPOSITORY_BUILD_WHP AND NXVM_PRODUCT_MACHINE_KEY STREQUAL "default")
        ibmpc_machine_backend_add_product(${target}-whp "$<TARGET_OBJECTS:app-${NXVM_APP_NAME}-entry>"
            x64 app-${NXVM_APP_NAME}-binding app-${NXVM_APP_NAME}-firmware)
        nxvm_select_service(${target}-whp app-default-service src/app-default/host_service.c)
    endif()
endfunction()

set(PROJECT_CURRENT_VM_ARTIFACT_TARGET "app-${NXVM_APP_NAME}")
add_current_vm_artifact("${PROJECT_CURRENT_VM_ARTIFACT_TARGET}" "${NXVM_PC_PRODUCT_VERSION}")

include("${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_selected_composition.cmake")

# Desktop observers use the Windows qualification graph.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    return()
endif()

set(nxvm_test_firmware_rom "${CMAKE_BINARY_DIR}/generated/default-pc-at-test.rom")
set(nxvm_test_firmware_font "${CMAKE_BINARY_DIR}/generated/default-pc-at-test-font.rom")
# Code-owned rows distinguish the two halves of the character generator.
string(REPEAT "U" 2048 nxvm_test_font_top)
string(REPEAT "3" 6144 nxvm_test_font_bottom)
file(CONFIGURE OUTPUT "${nxvm_test_firmware_font}"
    CONTENT "${nxvm_test_font_top}${nxvm_test_font_bottom}" @ONLY)
set(nxvm_test_firmware_source "${CMAKE_BINARY_DIR}/generated/firmware-test.c")
add_custom_command(OUTPUT "${nxvm_test_firmware_source}"
    COMMAND "${CMAKE_COMMAND}"
        -DAPP_OWNER=app_default "-DINPUT_BIOS_0=${nxvm_test_firmware_rom}"
        -DINPUT_BIOS_1=LIB_NULL -DINPUT_VIDEO=LIB_NULL
        -DINPUT_CMOS=LIB_NULL -DINPUT_FONT=LIB_NULL
        "-DOUTPUT=${nxvm_test_firmware_source}"
        -P "${CMAKE_SOURCE_DIR}/src/ibmpc-machine/backend/embed_firmware.cmake"
    DEPENDS "${nxvm_test_firmware_rom}" src/ibmpc-machine/backend/embed_firmware.cmake
    VERBATIM)
# The generated byte array is shared data, not an opcode test source.
add_library(nxvm-test-firmware OBJECT "${nxvm_test_firmware_source}")
target_link_libraries(nxvm-test-firmware PRIVATE app-default-machine)
add_executable(app-default-test-firmware-floppy
    test/app-default/firmware/floppy_smoke.c)
target_link_libraries(app-default-test-firmware-floppy PRIVATE app-default-machine nxvm-test-firmware)
add_executable(app-default-test-firmware-text-cursor
    test/app-default/firmware/text_cursor_smoke.c)
target_link_libraries(app-default-test-firmware-text-cursor PRIVATE nxvm-test-session app-default-machine nxvm-test-firmware)
add_custom_command(OUTPUT "${nxvm_test_firmware_rom}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/generated"
    COMMAND nxvm-firmware-build "${CMAKE_SOURCE_DIR}/src/app-default/firmware"
        "${nxvm_test_firmware_rom}" "${nxvm_test_firmware_font}"
    DEPENDS nxvm-firmware-build ${nxvm_default_firmware_sources} "${nxvm_test_firmware_font}"
    COMMENT "Assembling project-owned default BIOS with unit font" VERBATIM)

set(PROJECT_PROBE_DIR "${REPOSITORY_TEST_WORK}/probes")
add_executable(app-default-test-machine-config
    test/app-default/machine_config_smoke.c)
target_link_libraries(app-default-test-machine-config PRIVATE app-default-machine)
add_executable(app-default-test-nxvm-pcat-topology
    test/app-default/nxvm_pcat_topology_smoke.c)
target_link_libraries(app-default-test-nxvm-pcat-topology PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-pcat-composition
    test/app-default/nxvm_pcat_composition_smoke.c)
target_link_libraries(app-default-test-nxvm-pcat-composition PRIVATE nxvm-test-session app-default-machine)
add_executable(app-5170-test-machine-composition
    test/app-5170/machine_composition_smoke.c)
target_link_libraries(app-5170-test-machine-composition PRIVATE nxvm-test-session app-5170-machine)
add_executable(ibmpc-machine-test-backend-integration-product-ini-identity
    test/integration/pc/product_ini_identity_smoke.c
    $<TARGET_OBJECTS:pc-fixture-console>)
target_include_directories(ibmpc-machine-test-backend-integration-product-ini-identity PRIVATE
    "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/src")
# INI probes extract only configuration and factory objects from the real
# archives. The product entry and its per-build banner stay on product links.
add_library(nxvm-test-ini INTERFACE)
target_link_libraries(nxvm-test-ini INTERFACE
    "$<TARGET_FILE:ibmpc-machine-backend>" ibmpc-machine lib-storage lib-base ibmpc-product-floppy lib-ini)
target_link_libraries(ibmpc-machine-test-backend-integration-product-ini-identity PRIVATE nxvm-test-ini)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(ibmpc-machine-test-backend-integration-product-ini-identity PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()
add_executable(app-5170-test-machine-clock-contract
    test/app-5170/machine_clock_contract_smoke.c)
target_sources(app-5170-test-machine-clock-contract PRIVATE
    $<TARGET_OBJECTS:pc-fixture-support>
    $<TARGET_OBJECTS:pc-fixture-kbc>
    $<TARGET_OBJECTS:pc-fixture-at-state>)
target_link_libraries(app-5170-test-machine-clock-contract PRIVATE nxvm-test-session app-5170-machine)
add_executable(app-5170-test-machine-video-topology
    test/app-5170/machine_video_topology_smoke.c)
target_link_libraries(app-5170-test-machine-video-topology PRIVATE nxvm-test-session app-5170-machine)
target_sources(app-5170-test-machine-video-topology PRIVATE
    $<TARGET_OBJECTS:board-fixture-composition>
    $<TARGET_OBJECTS:pc-fixture-board-video>)
add_executable(app-default-test-nxvm-ega-topology
    test/app-default/nxvm_ega_topology_smoke.c)
target_link_libraries(app-default-test-nxvm-ega-topology PRIVATE nxvm-test-session app-default-machine)
target_sources(app-default-test-nxvm-ega-topology PRIVATE
    $<TARGET_OBJECTS:board-fixture-composition>
    $<TARGET_OBJECTS:pc-fixture-board-video>)
add_executable(app-5170-test-machine-firmware-fdc-topology
    test/app-5170/machine_firmware_fdc_topology_smoke.c)
target_link_libraries(app-5170-test-machine-firmware-fdc-topology PRIVATE nxvm-test-session app-5170-machine)
add_executable(app-default-test-nxvm-hdc-port test/app-default/nxvm_hdc_port_smoke.c)
target_link_libraries(app-default-test-nxvm-hdc-port PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-machine-apply
    test/app-default/machine_apply_smoke.c)
target_link_libraries(app-default-test-machine-apply PRIVATE nxvm-test-session app-default-machine)

add_executable(app-default-test-machine-rom-materialization
    test/app-default/machine_rom_materialization_smoke.c)
target_link_libraries(app-default-test-machine-rom-materialization PRIVATE nxvm-test-session app-default-machine)
add_executable(app-5170-test-integration-my5170-console-lifecycle
    test/app-5170/integration/my5170_console_lifecycle_smoke.c
    $<TARGET_OBJECTS:pc-fixture-console>)
target_include_directories(app-5170-test-integration-my5170-console-lifecycle PRIVATE
    "${CMAKE_SOURCE_DIR}")
target_link_libraries(app-5170-test-integration-my5170-console-lifecycle PRIVATE
    lib-types)
if(WIN32)
    # Diagnostic observer only: a captured screen requires semantic review;
    # process survival must not become a passing CTest boot assertion.
    add_executable(app-default-test-diagnostic-product-nxvm-deployed-boot-probe
        test/app-default/diagnostic/product/nxvm_deployed_boot_probe.c
        $<TARGET_OBJECTS:pc-fixture-console>)
    target_include_directories(app-default-test-diagnostic-product-nxvm-deployed-boot-probe PRIVATE
        "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/src")
    target_link_libraries(app-default-test-diagnostic-product-nxvm-deployed-boot-probe PRIVATE gdi32 user32)

    # Keep the deployed console and window probes off the user's desktop.
    add_executable(app-default-test-diagnostic-product-private-desktop EXCLUDE_FROM_ALL
        test/tools/private_desktop.c)
    target_link_libraries(app-default-test-diagnostic-product-private-desktop PRIVATE user32)
    if(MINGW)
        target_link_options(app-default-test-diagnostic-product-private-desktop PRIVATE -municode)
    endif()
endif()
add_executable(app-default-test-nxvm-machine test/app-default/nxvm_machine_smoke.c)
target_link_libraries(app-default-test-nxvm-machine PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-initialization-atomicity
    test/app-default/nxvm_initialization_atomicity_smoke.c)
target_sources(app-default-test-nxvm-initialization-atomicity PRIVATE
    $<TARGET_OBJECTS:pc-fixture-support>)
target_link_libraries(app-default-test-nxvm-initialization-atomicity PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-machine-media-lifecycle
    test/app-default/nxvm_machine_media_lifecycle_smoke.c)
target_link_libraries(app-default-test-nxvm-machine-media-lifecycle PRIVATE nxvm-test-session app-default-machine lib-storage)
add_executable(app-default-test-nxvm-machine-speed-policy
    test/app-default/nxvm_machine_speed_policy_smoke.c
    test/ibmpc-machine/runtime/support/machine_speed_policy_checks.c)
target_link_libraries(app-default-test-nxvm-machine-speed-policy PRIVATE app-default-machine)
add_executable(app-default-test-nxvm-dma-deadline
    test/app-default/nxvm_dma_deadline_smoke.c)
target_link_libraries(app-default-test-nxvm-dma-deadline PRIVATE app-default-machine)
add_executable(app-5170-test-machine-dma-deadline
    test/app-5170/machine_dma_deadline_smoke.c)
target_link_libraries(app-5170-test-machine-dma-deadline PRIVATE app-5170-machine)
add_executable(app-5160-test-machine-dma-deadline
    test/app-5160/machine_dma_deadline_smoke.c)
target_link_libraries(app-5160-test-machine-dma-deadline PRIVATE app-5160-machine)
foreach(target IN ITEMS
    app-default-test-nxvm-dma-deadline
    app-5170-test-machine-dma-deadline
    app-5160-test-machine-dma-deadline)
    target_sources(${target} PRIVATE $<TARGET_OBJECTS:pc-fixture-support>)
endforeach()
add_executable(app-default-test-machine-plan
    test/app-default/machine_plan_smoke.c)
target_link_libraries(app-default-test-machine-plan PRIVATE app-default-machine)
add_executable(app-5170-test-machine-plan
    test/app-5170/machine_plan_smoke.c)
target_link_libraries(app-5170-test-machine-plan PRIVATE
    app-5170-machine)
add_executable(app-5160-test-machine
    test/app-5160/machine_smoke.c)
target_sources(app-5160-test-machine PRIVATE
    $<TARGET_OBJECTS:pc-fixture-support>
    $<TARGET_OBJECTS:pc-fixture-controller>)
target_link_libraries(app-5160-test-machine PRIVATE app-5160-machine)

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(x86-core-soft-test-machine-machine-string-io-timing PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(x86-core-soft-test-machine-machine-80386-secondary-integer-timing PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(x86-core-soft-test-machine-machine-80386-privileged-timing PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(x86-core-soft-test-machine-machine-8086-instruction-timing-ledger PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(x86-core-soft-test-machine-machine-80186-instruction-timing-ledger PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(x86-core-soft-test-machine-machine-80386-protected-io-timing PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(ibmpc-hardware-test-board-base-board-direct-flags-board PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-hardware-test-board-base-board-lahf-sahf-board PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-hardware-test-board-base-board-pushf-popf-board PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()
if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(x86-core-soft-test-machine-machine-task-switch-cross-width PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()

# Qualify the smoke sources directly. Linked libraries do not establish strict compilation.
function(project_configure_strict_cpu_smokes)
set(PROJECT_STRICT_CPU_SMOKE_INVENTORY
    "ibmpc-hardware-test-board-base-board-cli-sti-profiles|test/ibmpc-hardware/board-base/board_cli_sti_profiles_smoke.c"
    "ibmpc-hardware-test-board-base-machine-cli-sti-interrupt|test/ibmpc-hardware/board-base/machine_cli_sti_interrupt_smoke.c"
    "x86-core-soft-test-cpu-cpu-control-state|test/x86-core-soft/cpu/cpu_control_state_smoke.c"
    "x86-core-soft-test-cpu-cpu-control-transfer-branch|test/x86-core-soft/cpu/cpu_control_transfer_branch_smoke.c"
    "x86-core-soft-test-cpu-cpu-control-transfer-near|test/x86-core-soft/cpu/cpu_control_transfer_near_smoke.c"
    "x86-core-soft-test-cpu-cpu-control-transfer-far|test/x86-core-soft/cpu/cpu_control_transfer_far_smoke.c"
    "x86-core-soft-test-cpu-cpu-idt-privilege-entry|test/x86-core-soft/cpu/cpu_idt_privilege_entry_smoke.c"
    "x86-core-soft-test-cpu-cpu-protected-far|test/x86-core-soft/cpu/cpu_protected_far_smoke.c"
    "x86-core-soft-test-cpu-cpu-protected-data-access|test/x86-core-soft/cpu/cpu_protected_data_access_smoke.c"
    "x86-core-soft-test-cpu-cpu-debug-state|test/x86-core-soft/cpu/cpu_debug_state_smoke.c"
    "x86-core-soft-test-cpu-cpu-descriptor-table-register|test/x86-core-soft/cpu/cpu_descriptor_table_register_smoke.c"
    "x86-core-soft-test-cpu-cpu-descriptor-system|test/x86-core-soft/cpu/cpu_descriptor_system_smoke.c"
    "x86-core-soft-test-cpu-cpu-lar-lsl|test/x86-core-soft/cpu/cpu_lar_lsl_smoke.c"
    "x86-core-soft-test-cpu-cpu-verr-verw|test/x86-core-soft/cpu/cpu_verr_verw_smoke.c"
    "x86-core-soft-test-cpu-cpu-eflags-local|test/x86-core-soft/cpu/cpu_eflags_local_smoke.c"
    "ibmpc-hardware-test-board-base-board-enter-leave|test/ibmpc-hardware/board-base/board_enter_leave_smoke.c"
    "x86-core-soft-test-machine-machine-fpu-interface|test/x86-core-soft/machine/machine_fpu_interface_smoke.c"
    "ibmpc-hardware-test-board-base-composition-board-fs-gs-stack|test/ibmpc-hardware/board-base/composition/board_fs_gs_stack_smoke.c"
    "ibmpc-hardware-test-board-base-board-gpr-mov|test/ibmpc-hardware/board-base/board_gpr_mov_smoke.c"
    "ibmpc-hardware-test-board-base-board-gpr-push-pop|test/ibmpc-hardware/board-base/board_gpr_push_pop_smoke.c"
    "ibmpc-hardware-test-board-base-board-hlt-profiles|test/ibmpc-hardware/board-base/board_hlt_profiles_smoke.c"
    "ibmpc-hardware-test-board-base-board-imul-immediate-profiles|test/ibmpc-hardware/board-base/board_imul_immediate_profiles_smoke.c"
    "x86-core-soft-test-cpu-cpu-outer-return|test/x86-core-soft/cpu/cpu_outer_return_smoke.c"
    "x86-core-soft-test-cpu-cpu-task-switch16|test/x86-core-soft/cpu/cpu_task_switch16_smoke.c"
    "x86-core-soft-test-cpu-cpu-task-switch32-decode|test/x86-core-soft/cpu/cpu_task_switch32_decode_smoke.c"
    "x86-core-soft-test-cpu-cpu-task-switch32-state|test/x86-core-soft/cpu/cpu_task_switch32_state_smoke.c"
    "ibmpc-hardware-test-board-base-board-iret-profiles|test/ibmpc-hardware/board-base/board_iret_profiles_smoke.c"
    "x86-core-soft-test-cpu-cpu-lgdt-lidt|test/x86-core-soft/cpu/cpu_lgdt_lidt_smoke.c"
    "ibmpc-hardware-test-board-base-board-lea|test/ibmpc-hardware/board-base/board_lea_smoke.c"
    "ibmpc-hardware-test-board-base-board-legacy-sreg-stack|test/ibmpc-hardware/board-base/board_legacy_sreg_stack_smoke.c"
    "ibmpc-hardware-test-board-base-board-les-lds-board|test/ibmpc-hardware/board-base/board_les_lds_board_smoke.c"
    "ibmpc-hardware-test-board-base-board-les-lds|test/ibmpc-hardware/board-base/board_les_lds_smoke.c"
    "ibmpc-hardware-test-board-base-board-lss-lfs-lgs|test/ibmpc-hardware/board-base/board_lss_lfs_lgs_smoke.c"
    "ibmpc-hardware-test-board-base-board-moffs|test/ibmpc-hardware/board-base/board_moffs_smoke.c"
    "ibmpc-hardware-test-board-base-board-prefix-attributes|test/ibmpc-hardware/board-base/board_prefix_attributes_smoke.c"
    "ibmpc-hardware-test-board-base-board-push-immediate|test/ibmpc-hardware/board-base/board_push_immediate_smoke.c"
    "ibmpc-hardware-test-board-base-board-pusha-popa|test/ibmpc-hardware/board-base/board_pusha_popa_smoke.c"
    "ibmpc-hardware-test-board-base-board-rotate|test/ibmpc-hardware/board-base/board_rotate_smoke.c"
    "ibmpc-hardware-test-board-base-board-sign-extend|test/ibmpc-hardware/board-base/board_sign_extend_smoke.c"
    "ibmpc-hardware-test-board-base-board-software-int-profiles|test/ibmpc-hardware/board-base/board_software_int_profiles_smoke.c"
    "ibmpc-hardware-test-board-base-board-sreg-mov|test/ibmpc-hardware/board-base/board_sreg_mov_smoke.c"
    "x86-core-soft-test-cpu-cpu-sgdt-sidt|test/x86-core-soft/cpu/cpu_sgdt_sidt_smoke.c"
    "ibmpc-hardware-test-board-base-machine-debug-state-board|test/ibmpc-hardware/board-base/machine_debug_state_board_smoke.c"
    "ibmpc-hardware-test-board-base-board-xchg|test/ibmpc-hardware/board-base/board_xchg_smoke.c")

list(LENGTH PROJECT_STRICT_CPU_SMOKE_INVENTORY project_strict_cpu_inventory_count)
if(NOT project_strict_cpu_inventory_count EQUAL 44)
    message(FATAL_ERROR "Strict CPU smoke inventory must contain 44 entries.")
endif()

set(PROJECT_STRICT_CPU_SMOKE_TARGETS)
set(PROJECT_STRICT_CPU_SMOKE_SOURCES)
foreach(project_strict_cpu_inventory_entry IN LISTS PROJECT_STRICT_CPU_SMOKE_INVENTORY)
    string(REPLACE "|" ";" project_strict_cpu_inventory_fields
        "${project_strict_cpu_inventory_entry}")
    list(GET project_strict_cpu_inventory_fields 0 project_strict_cpu_target)
    list(GET project_strict_cpu_inventory_fields 1 project_strict_cpu_source)
    if(NOT TARGET ${project_strict_cpu_target})
        message(FATAL_ERROR "Strict CPU smoke target is missing: ${project_strict_cpu_target}")
    endif()
    get_target_property(project_strict_cpu_target_sources ${project_strict_cpu_target} SOURCES)
    get_target_property(project_strict_cpu_target_directory ${project_strict_cpu_target} SOURCE_DIR)
    set(project_strict_cpu_absolute_sources)
    foreach(project_strict_cpu_target_source IN LISTS project_strict_cpu_target_sources)
        get_filename_component(project_strict_cpu_absolute_source
            "${project_strict_cpu_target_source}" ABSOLUTE
            BASE_DIR "${project_strict_cpu_target_directory}")
        list(APPEND project_strict_cpu_absolute_sources "${project_strict_cpu_absolute_source}")
    endforeach()
    if(project_strict_cpu_source MATCHES "^test/")
        set(project_strict_cpu_inventory_directory "${CMAKE_SOURCE_DIR}")
    else()
        set(project_strict_cpu_inventory_directory "${project_strict_cpu_target_directory}")
    endif()
    get_filename_component(project_strict_cpu_expected_source "${project_strict_cpu_source}"
        ABSOLUTE BASE_DIR "${project_strict_cpu_inventory_directory}")
    list(FIND project_strict_cpu_absolute_sources "${project_strict_cpu_expected_source}"
        project_strict_cpu_source_index)
    if(project_strict_cpu_source_index EQUAL -1)
        message(FATAL_ERROR
            "Strict CPU smoke mapping is invalid: ${project_strict_cpu_target} does not own ${project_strict_cpu_source}")
    endif()
    list(APPEND PROJECT_STRICT_CPU_SMOKE_TARGETS ${project_strict_cpu_target})
    list(APPEND PROJECT_STRICT_CPU_SMOKE_SOURCES ${project_strict_cpu_source})
endforeach()
list(REMOVE_DUPLICATES PROJECT_STRICT_CPU_SMOKE_TARGETS)
list(REMOVE_DUPLICATES PROJECT_STRICT_CPU_SMOKE_SOURCES)
list(LENGTH PROJECT_STRICT_CPU_SMOKE_TARGETS project_strict_cpu_target_count)
list(LENGTH PROJECT_STRICT_CPU_SMOKE_SOURCES project_strict_cpu_source_count)
if(NOT project_strict_cpu_target_count EQUAL 44 OR NOT project_strict_cpu_source_count EQUAL 44)
    message(FATAL_ERROR "Strict CPU smoke inventory must have 44 unique targets and sources.")
endif()

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    foreach(project_strict_cpu_target IN LISTS PROJECT_STRICT_CPU_SMOKE_TARGETS)
        target_compile_options(${project_strict_cpu_target} PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endforeach()
endif()

string(REPLACE ";" "\n" project_strict_cpu_inventory_contents
    "${PROJECT_STRICT_CPU_SMOKE_INVENTORY}")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/strict-cpu-smoke-inventory.txt"
    CONTENT "${project_strict_cpu_inventory_contents}\n")

add_custom_target(verify-global-fixed-width-vocabulary
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_TEST_TYPE_VOCABULARY_SOURCE_DIR=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_test_type_vocabulary.cmake"
    COMMENT "Verifying global fixed-width type vocabulary"
    VERBATIM)
add_custom_target(verify-test-type-vocabulary
    DEPENDS verify-global-fixed-width-vocabulary)

if(CMAKE_GENERATOR MATCHES "Ninja")
    add_custom_target(verify-strict-cpu-smoke-coverage
        COMMAND "${CMAKE_COMMAND}"
            -DPROJECT_STRICT_CPU_SMOKE_INVENTORY_FILE=${CMAKE_BINARY_DIR}/strict-cpu-smoke-inventory.txt
            -DPROJECT_STRICT_CPU_SMOKE_NINJA=${CMAKE_MAKE_PROGRAM}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_strict_cpu_smoke_coverage.cmake"
        DEPENDS ${PROJECT_STRICT_CPU_SMOKE_TARGETS}
        COMMENT "Verifying target-local strict CPU smoke compilation"
        VERBATIM)
endif()

endfunction()

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(nxvm-firmware-build PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(nxvm-test-firmware PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-firmware-floppy PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-firmware-text-cursor PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-machine-config PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-nxvm-pcat-topology PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-nxvm-pcat-composition PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-nxvm-hdc-port PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-machine-apply PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-5170-test-integration-my5170-console-lifecycle PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-nxvm-machine PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-nxvm-initialization-atomicity PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-core-contract PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-hardware-test-board-base-composition-machine-instance PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-machine-configuration PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-hardware-test-board-base-machine-port-ownership-board PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-machine-lifecycle PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-hardware-test-board-base-composition-machine-firmware-capability PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-hardware-test-board-base-composition-machine-reset-rom-alias PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-machine-stopped-lifecycle PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-machine-memory-reconfigure PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-hardware-test-board-base-composition-machine-checked-memory PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-machine-immutable-rom-mapping PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-machine-entry-plan PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-machine-trace PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-machine-debug PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_custom_target(generate-m1-probe
    COMMAND node "${CMAKE_SOURCE_DIR}/tools/nxvm/new_dos_probe.js"
        "${PROJECT_PROBE_DIR}" "m1-text-exit" "NTVDM64:M1:TEXT:OK" 42
    BYPRODUCTS
        "${PROJECT_PROBE_DIR}/m1-text-exit.com"
        "${PROJECT_PROBE_DIR}/m1-text-exit.json"
    COMMENT "Generating deterministic M1 DOS COM probe"
    VERBATIM
)


add_executable(app-default-test-nxvm-keyboard-host-ingress
    test/app-default/nxvm_keyboard_host_ingress_smoke.c
)
target_link_libraries(app-default-test-nxvm-keyboard-host-ingress PRIVATE
    nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-host-cancellation
    test/app-default/nxvm_host_cancellation_smoke.c
)
target_link_libraries(app-default-test-nxvm-host-cancellation PRIVATE
    nxvm-test-session app-default-machine)

add_executable(app-default-test-nxvm-kbc-aux-guest
    test/app-default/nxvm_kbc_aux_guest_smoke.c
)
target_link_libraries(app-default-test-nxvm-kbc-aux-guest PRIVATE nxvm-test-session app-default-machine)
test_fixture_object(ibmpc-machine-test-backend-integration-session-ini-status test/integration/pc/session_ini_status_smoke.c nxvm-test-session)
test_fixture_object(pc-floppy-matrix test/integration/pc/dos/pc_profile_floppy_boot_matrix.c nxvm-test-session)
target_include_directories(ibmpc-machine-test-backend-integration-session-ini-status PRIVATE "${CMAKE_SOURCE_DIR}")
target_include_directories(pc-floppy-matrix PRIVATE "${CMAKE_SOURCE_DIR}")
add_library(pc-session-ini STATIC test/ibmpc-machine/backend/setup/session_ini.c)
target_include_directories(pc-session-ini PRIVATE "${CMAKE_SOURCE_DIR}")
target_link_libraries(pc-session-ini PRIVATE nxvm-test-session nxvm-test-ini)

function(pc_session_binding)
    add_executable(${pc_prefix}session-ini-status-smoke $<TARGET_OBJECTS:ibmpc-machine-test-backend-integration-session-ini-status>)
    target_link_libraries(${pc_prefix}session-ini-status-smoke PRIVATE ${pc_prefix}integration-session-ini-support)
    add_library(${pc_prefix}integration-session-ini-support INTERFACE)
    add_library(${pc_prefix}nxvm-test-binding INTERFACE)
    target_compile_definitions(${pc_prefix}nxvm-test-binding INTERFACE "$<TARGET_PROPERTY:app-${NXVM_APP_NAME}-binding,INTERFACE_COMPILE_DEFINITIONS>")
    target_include_directories(${pc_prefix}nxvm-test-binding INTERFACE "$<TARGET_PROPERTY:app-${NXVM_APP_NAME}-binding,INTERFACE_INCLUDE_DIRECTORIES>")
    target_link_libraries(${pc_prefix}nxvm-test-binding INTERFACE nxvm-test-session
        "$<TARGET_FILE:app-${NXVM_APP_NAME}-binding>" nxvm-test-ini app-${NXVM_APP_NAME}-machine app-${NXVM_APP_NAME}-firmware)
    ibmpc_machine_backend_request(${pc_prefix}nxvm-test-binding)
    target_link_libraries(${pc_prefix}integration-session-ini-support INTERFACE pc-session-ini ${pc_prefix}nxvm-test-binding)
    target_include_directories(${pc_prefix}integration-session-ini-support INTERFACE
        "${CMAKE_SOURCE_DIR}"
    )
endfunction()
pc_session_binding()

# INI observers use the same binding and firmware as the selected product.
function(nxvm_add_ini_observer target)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE ${pc_prefix}integration-session-ini-support)
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()

if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "default")
    nxvm_add_ini_observer(app-default-test-integration-hdd-nxvm-hdc-hdd-boot
        test/app-default/integration/hdd/nxvm_hdc_hdd_boot_smoke.c
        $<TARGET_OBJECTS:pc-fixture-controller>)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-timer-firmware
        test/app-default/integration/dos/nxvm_timer_firmware_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-default-profile
        test/app-default/integration/dos/nxvm_default_profile_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-control-lifecycle-soft
        $<TARGET_OBJECTS:app-default-test-integration-dos-nxvm-control-lifecycle>)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-mouse-driver-dos
        test/app-default/integration/dos/nxvm_mouse_driver_dos_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-fdc-read-track-dos
        test/app-default/integration/dos/nxvm_fdc_read_track_dos_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-hdd-nxvm-ata-pio-dos
        test/app-default/integration/hdd/nxvm_ata_pio_dos_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-windows-nxvm-windows31-checkpoint
        test/app-default/integration/windows/nxvm_windows31_checkpoint.c)
    nxvm_add_ini_observer(app-default-test-diagnostic-windows-nxvm-windows31-setup-probe
        test/app-default/diagnostic/windows/nxvm_windows31_setup_probe.c
        $<TARGET_OBJECTS:pc-fixture-controller>)
    nxvm_add_ini_observer(app-default-test-diagnostic-windows-nxvm-windows31-int13-trace-probe
        test/app-default/diagnostic/windows/nxvm_windows31_int13_trace_probe.c)
    nxvm_add_ini_observer(app-default-test-diagnostic-dos-nxvm-dos-fdisk-probe
        test/app-default/diagnostic/dos/nxvm_dos_fdisk_probe.c)
    nxvm_add_ini_observer(app-default-test-diagnostic-windows-nxvm-windows31-hdd-admission-probe
        test/app-default/diagnostic/windows/nxvm_windows31_hdd_admission_probe.c
        $<TARGET_OBJECTS:pc-fixture-controller>)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-cga-640-system
        test/app-default/integration/dos/nxvm_cga_640_system_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-no-media-video-port
        test/app-default/integration/dos/nxvm_no_media_video_port_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-cga-graphics-dos
        test/app-default/integration/dos/nxvm_cga_graphics_dos_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-ega-planar-dos
        test/app-default/integration/dos/nxvm_ega_planar_dos_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-ega-planar-dos-rom-int10
        test/app-default/integration/dos/nxvm_ega_planar_dos_smoke.c)
    target_compile_definitions(app-default-test-integration-dos-nxvm-ega-planar-dos-rom-int10 PRIVATE
        VM_EGA_PLANAR_ROM_INT10_SMOKE=1)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-dos-video-port
        test/app-default/integration/dos/nxvm_dos_video_port_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-dos-prompt
        test/app-default/integration/dos/nxvm_dos_prompt_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-dos-keyboard
        test/app-default/integration/dos/nxvm_dos_keyboard_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-dos-mem-fault
        test/app-default/integration/dos/nxvm_dos_mem_fault_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-debug-pause-boundary
        test/app-default/integration/dos/nxvm_debug_pause_boundary_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-unified-debug-backend
        test/app-default/integration/dos/nxvm_unified_debug_backend_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-dos-nxvm-full-pc-session
        test/app-default/integration/dos/nxvm_full_pc_session_smoke.c)
    nxvm_add_ini_observer(app-default-test-integration-hdd-nxvm-int13-pio-soft
        $<TARGET_OBJECTS:app-default-test-integration-hdd-nxvm-int13-pio>)
endif()
function(pc_model_observers)
    if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "at")
        nxvm_add_ini_observer(app-5170-test-integration-ini-cmos-seed
            test/app-${NXVM_APP_NAME}/integration/ini_cmos_seed_smoke.c
            $<TARGET_OBJECTS:board-fixture-composition>)
    endif()
endfunction()
pc_model_observers()

function(pc_boot_matrix)
    add_executable(${pc_prefix}vm-profile-floppy-boot-matrix
        $<TARGET_OBJECTS:pc-floppy-matrix> $<TARGET_OBJECTS:pc-fixture-controller>)
    target_link_libraries(${pc_prefix}vm-profile-floppy-boot-matrix PRIVATE nxvm-test-capture
        ${pc_prefix}integration-session-ini-support)
endfunction()
pc_boot_matrix()

add_executable(app-default-test-nxvm-ega-controller-system
    test/app-default/nxvm_ega_controller_system_smoke.c
)
target_link_libraries(app-default-test-nxvm-ega-controller-system PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-display-composition
    test/app-default/nxvm_display_composition_smoke.c
    test/ibmpc-machine/runtime/support/display_composition_checks.c
)
target_link_libraries(app-default-test-nxvm-display-composition PRIVATE nxvm-test-capture nxvm-test-session app-default-machine)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(app-default-test-nxvm-display-composition PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
endif()
add_executable(app-default-test-nxvm-ega-sequencer-system
    test/app-default/nxvm_ega_sequencer_system_smoke.c
)
target_link_libraries(app-default-test-nxvm-ega-sequencer-system PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-cga-graphics-system
    test/app-default/nxvm_cga_graphics_system_smoke.c)
target_link_libraries(app-default-test-nxvm-cga-graphics-system PRIVATE ibmpc-hardware-cga nxvm-test-session app-default-machine)

add_executable(app-default-test-nxvm-cmos-rtc-port test/app-default/nxvm_cmos_rtc_port_smoke.c)
target_sources(app-default-test-nxvm-cmos-rtc-port PRIVATE $<TARGET_OBJECTS:pc-fixture-cmos>)
target_sources(app-default-test-machine-apply PRIVATE
    $<TARGET_OBJECTS:pc-fixture-support>
    $<TARGET_OBJECTS:pc-fixture-cmos>)
foreach(_pcat_composition_target IN ITEMS app-default-test-nxvm-pcat-topology
        app-default-test-nxvm-pcat-composition app-5170-test-machine-composition)
    target_sources(${_pcat_composition_target} PRIVATE
        $<TARGET_OBJECTS:board-fixture-composition>
        $<TARGET_OBJECTS:pc-fixture-support>
        $<TARGET_OBJECTS:pc-fixture-kbc>
        $<TARGET_OBJECTS:pc-fixture-at-state>)
endforeach()
target_link_libraries(app-default-test-nxvm-cmos-rtc-port PRIVATE nxvm-test-session app-default-machine)
target_sources(app-5170-test-machine-composition PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>)
target_sources(app-5170-test-machine-firmware-fdc-topology PRIVATE
    $<TARGET_OBJECTS:board-fixture-composition>
    $<TARGET_OBJECTS:pc-fixture-support>)
add_executable(app-default-test-nxvm-pcat-ownership test/app-default/nxvm_pcat_ownership_smoke.c)
target_link_libraries(app-default-test-nxvm-pcat-ownership PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-fdc-authority test/app-default/nxvm_fdc_authority_smoke.c)
target_link_libraries(app-default-test-nxvm-fdc-authority PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-fdc-port test/app-default/nxvm_fdc_port_smoke.c)
target_link_libraries(app-default-test-nxvm-fdc-port PRIVATE nxvm-test-session app-default-machine lib-storage)
add_executable(app-default-test-nxvm-fdc-read-track
    test/app-default/nxvm_fdc_read_track_smoke.c)
target_link_libraries(app-default-test-nxvm-fdc-read-track PRIVATE nxvm-test-session app-default-machine)
foreach(_controller_composition_target IN ITEMS app-default-test-nxvm-fdc-authority
        app-default-test-nxvm-fdc-port app-default-test-nxvm-fdc-read-track app-default-test-nxvm-hdc-port)
    target_sources(${_controller_composition_target} PRIVATE
        $<TARGET_OBJECTS:pc-fixture-controller>)
endforeach()
add_executable(app-default-test-nxvm-runner-display-cadence
    test/app-default/nxvm_runner_display_cadence_smoke.c
    test/ibmpc-machine/runtime/support/runner_display_cadence_checks.c)
target_link_libraries(app-default-test-nxvm-runner-display-cadence PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-console-pause-resume
    test/app-default/nxvm_console_pause_resume_smoke.c
    test/ibmpc-machine/runtime/support/console_pause_resume_checks.c)
target_link_libraries(app-default-test-nxvm-console-pause-resume PRIVATE nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-fault-outcome-runner
    test/app-default/nxvm_fault_outcome_runner_smoke.c
    test/ibmpc-machine/runtime/support/fault_outcome_runner_checks.c)
target_link_libraries(app-default-test-nxvm-fault-outcome-runner PRIVATE app-default-machine)
add_executable(app-default-test-nxvm-runner-error-propagation
    test/app-default/nxvm_runner_error_propagation_smoke.c
    test/ibmpc-machine/runtime/support/runner_error_propagation_checks.c
    test/ibmpc-machine/runtime/support/runner_failure_fixture.c)
target_link_libraries(app-default-test-nxvm-runner-error-propagation PRIVATE nxvm-test-session app-default-machine)
add_custom_target(core-machine-cpu-fpu-static-closure
    COMMAND ${CMAKE_COMMAND} -DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_cpu_fpu_closure.cmake
    DEPENDS x86-core-soft-test-cpu-cpu-fpu-profile-closure)
add_custom_target(core-machine-lifecycle-ownership-closure
    COMMAND ${CMAKE_COMMAND} -DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_core_lifecycle_ownership.cmake)
add_executable(app-default-test-nxvm-two-session-isolation
    test/app-default/nxvm_two_session_isolation_smoke.c
    $<TARGET_OBJECTS:pc-fixture-support>)
target_link_libraries(app-default-test-nxvm-two-session-isolation PRIVATE
    nxvm-test-session app-default-machine)
add_executable(app-default-test-nxvm-x86-debug-mapping
    test/app-default/nxvm_x86_debug_mapping_smoke.c
    test/ibmpc-machine/runtime/support/x86_debug_mapping_checks.c
)
target_link_libraries(app-default-test-nxvm-x86-debug-mapping PRIVATE nxvm-test-session
    app-default-machine
)

add_executable(app-default-test-nxvm-core-executor-storage
    test/app-default/nxvm_core_executor_storage_smoke.c
)
target_link_libraries(app-default-test-nxvm-core-executor-storage PRIVATE
    nxvm-test-session app-default-machine)

set(PROJECT_UNIT_TEST_TARGETS
    app-default-test-firmware-floppy
    app-default-test-firmware-text-cursor
    app-default-test-machine-config
    app-default-test-nxvm-pcat-topology
    app-default-test-nxvm-pcat-composition
    app-5170-test-machine-composition
    app-5170-test-machine-video-topology
    app-default-test-nxvm-ega-topology
    app-5170-test-machine-firmware-fdc-topology
    app-default-test-nxvm-hdc-port
    ibmpc-machine-test-media-provider
    ibmpc-machine-test-media-direct-readonly
    ibmpc-machine-test-media-close-failure
    app-default-test-machine-apply
    app-default-test-machine-rom-materialization
    app-default-test-nxvm-two-session-isolation
    app-default-test-nxvm-core-executor-storage
    x86-core-soft-test-machine-executor-run
    ibmpc-hardware-test-board-base-composition-board-ram-create
    ibmpc-hardware-test-board-base-composition-port-assembly-core
    ibmpc-hardware-test-board-base-machine-provider-composition
    x86-core-soft-test-machine-machine-entry-plan
    ibmpc-hardware-test-board-base-machine-arbitration
    x86-core-soft-test-machine-machine-scheduler
    ibmpc-hardware-test-board-base-machine-board-timing-qualification
    ibmpc-hardware-test-board-base-machine-timing-checkpoint
    ibmpc-hardware-test-board-base-composition-machine-transaction
    x86-core-soft-test-machine-machine-prefetch-locality
    ibmpc-hardware-test-board-base-composition-machine-80386-dma-hold
    x86-core-soft-test-machine-machine-transaction-lifecycle
    x86-core-soft-test-machine-machine-rational-clock
    ibmpc-hardware-test-board-base-composition-machine-timeline
    x86-core-soft-test-machine-machine-retirement-observation
    ibmpc-hardware-test-board-base-machine-rtc-storage
    ibmpc-hardware-test-board-base-board-planar-parity-nmi
    ibmpc-hardware-test-board-base-machine-input-display
    x86-core-soft-test-machine-real-mode-tick
    x86-core-soft-test-machine-machine-instruction-timing
    x86-core-soft-test-machine-machine-cpu-timing-preview
    x86-core-soft-test-machine-machine-instruction-timing-ledger
    ibmpc-hardware-test-board-base-machine-fpu-irq
    ibmpc-hardware-test-board-base-composition-machine-arithmetic-data-timing
    ibmpc-hardware-test-board-base-composition-machine-control-stack-timing
    x86-core-soft-test-machine-machine-string-io-timing
    x86-core-soft-test-machine-machine-80386-secondary-integer-timing
    x86-core-soft-test-machine-machine-80386-privileged-timing
    x86-core-soft-test-machine-machine-8086-instruction-timing-ledger
    x86-core-soft-test-machine-machine-80186-instruction-timing-ledger
    ibmpc-hardware-test-board-base-composition-machine-legacy-timing-normalization
    x86-core-soft-test-machine-machine-80286-instruction-timing-ledger
    x86-core-soft-test-machine-machine-80386-protected-io-timing
    x86-core-soft-test-machine-real-mode-corpus
    x86-core-soft-test-machine-real-mode-386-address
    ibmpc-hardware-test-board-base-composition-board-operand-address
    ibmpc-hardware-test-board-base-board-prefix-attributes
    ibmpc-hardware-test-board-base-composition-board-legacy-lock
    x86-core-soft-test-cpu-cpu-legacy-lock
    ibmpc-hardware-test-board-base-board-setcc
    x86-core-soft-test-cpu-cpu-setcc
    ibmpc-hardware-test-board-base-composition-board-movx
    x86-core-soft-test-cpu-cpu-movx
    x86-core-soft-test-cpu-cpu-lea
    x86-core-soft-test-cpu-cpu-prefix-attributes
    x86-core-soft-test-cpu-cpu-operand-address
    x86-core-soft-test-cpu-cpu-bit-scan
    x86-core-soft-test-cpu-cpu-double-shift
    x86-core-soft-test-cpu-cpu-imul2
    ibmpc-hardware-test-board-base-board-bit-test
    x86-core-soft-test-cpu-cpu-bit-test
    ibmpc-hardware-test-board-base-board-inc-dec-first-group-board
    ibmpc-hardware-test-board-base-board-inc-dec-second-group-board
    ibmpc-hardware-test-board-base-board-inc-dec-final-group-board
    ibmpc-hardware-test-board-base-composition-board-legacy-alu
    ibmpc-hardware-test-board-base-board-rotate
    x86-core-soft-test-cpu-cpu-eflags-local
    ibmpc-hardware-test-board-base-board-direct-flags-board
    ibmpc-hardware-test-board-base-board-lahf-sahf-board
    ibmpc-hardware-test-board-base-board-pushf-popf-board
    ibmpc-hardware-test-board-base-machine-cli-sti-interrupt
    ibmpc-hardware-test-board-base-board-cli-sti-profiles
    ibmpc-hardware-test-board-base-board-hlt-profiles
    ibmpc-hardware-test-board-base-board-software-int-profiles
    ibmpc-hardware-test-board-base-board-iret-profiles
    x86-core-soft-test-cpu-cpu-outer-return
    ibmpc-hardware-test-board-base-chips-cpu-machine-outer-iret-pic-board
    x86-core-soft-test-cpu-cpu-task-switch16
    x86-core-soft-test-cpu-cpu-task-switch32-decode
    x86-core-soft-test-cpu-cpu-task-switch32-state
    ibmpc-hardware-test-board-base-chips-cpu-machine-task-switch16-pic-board
    ibmpc-hardware-test-board-base-composition-board-fs-gs-stack
    ibmpc-hardware-test-board-base-board-lss-lfs-lgs
    ibmpc-hardware-test-board-base-board-les-lds
    ibmpc-hardware-test-board-base-board-les-lds-board
    ibmpc-hardware-test-board-base-board-pusha-popa
    ibmpc-hardware-test-board-base-board-enter-leave
    ibmpc-hardware-test-board-base-board-gpr-push-pop
    ibmpc-hardware-test-board-base-board-push-immediate
    ibmpc-hardware-test-board-base-board-legacy-sreg-stack
    ibmpc-hardware-test-board-base-board-lea
    ibmpc-hardware-test-board-base-board-xchg
    ibmpc-hardware-test-board-base-board-sign-extend
    x86-core-soft-test-cpu-cpu-sign-extend
    ibmpc-hardware-test-board-base-board-moffs
    ibmpc-hardware-test-board-base-board-gpr-mov
    ibmpc-hardware-test-board-base-board-sreg-mov
    ibmpc-hardware-test-board-base-machine-movs-board
    ibmpc-hardware-test-board-base-machine-stos-board
    ibmpc-hardware-test-board-base-machine-lods-board
    ibmpc-hardware-test-board-base-machine-scas-board
    ibmpc-hardware-test-board-base-machine-cmps-board
    x86-core-soft-test-cpu-cpu-port-strings
    ibmpc-hardware-test-board-base-machine-port-strings-board
    x86-core-soft-test-cpu-cpu-port-io
    ibmpc-hardware-test-board-base-machine-port-io-board
    x86-core-soft-test-cpu-cpu-debug-state
    ibmpc-hardware-test-board-base-machine-debug-state-board
    ibmpc-hardware-test-board-base-board-double-shift
    ibmpc-hardware-test-board-base-board-bit-scan
    ibmpc-hardware-test-board-base-board-imul2
    ibmpc-hardware-test-board-base-board-imul-immediate-profiles
    x86-core-soft-test-cpu-cpu-imul-immediate
    x86-core-soft-test-cpu-cpu-control-state
    x86-core-soft-test-cpu-cpu-control-transfer-branch
    x86-core-soft-test-cpu-cpu-control-transfer-near
    x86-core-soft-test-cpu-cpu-control-transfer-far
    x86-core-soft-test-cpu-cpu-idt-privilege-entry
    ibmpc-hardware-test-board-base-chips-cpu-machine-idt-privilege-pic-board
    ibmpc-hardware-test-board-base-machine-control-state-board
    x86-core-soft-test-cpu-cpu-protected-far
    x86-core-soft-test-cpu-cpu-protected-data-access
    ibmpc-hardware-test-board-base-chips-cpu-machine-protected-far-pic-board
    ibmpc-hardware-test-board-base-chips-cpu-machine-protected-data-pic-board
    ibmpc-hardware-test-board-base-composition-board-protected-16-gate-board
    ibmpc-hardware-test-board-base-composition-board-protected-16-external-board
    ibmpc-hardware-test-board-base-composition-board-protected-16-outer-board
    ibmpc-hardware-test-board-base-composition-board-protected-16-outer-iret-board
    ibmpc-hardware-test-board-base-composition-board-protected-16-call-gate-board
    x86-core-soft-test-machine-descriptor-system
    ibmpc-hardware-test-board-base-machine-vm86-delivery
    x86-core-soft-test-machine-machine-vm86-iret
    ibmpc-hardware-test-board-base-machine-interrupt-entry
    x86-core-soft-test-machine-real-mode-386-rep-cmps
    ibmpc-hardware-test-board-base-composition-board-80286-protected-mode
    x86-core-soft-test-cpu-cpu-arpl
    ibmpc-hardware-test-board-base-machine-arpl-board
    x86-core-soft-test-cpu-cpu-bound
    x86-core-soft-test-cpu-cpu-descriptor-table-register
    x86-core-soft-test-cpu-cpu-descriptor-system
    x86-core-soft-test-cpu-cpu-lar-lsl
    x86-core-soft-test-cpu-cpu-verr-verw
    x86-core-soft-test-cpu-cpu-lgdt-lidt
    x86-core-soft-test-cpu-cpu-sgdt-sidt
    ibmpc-hardware-test-board-base-machine-table-register-board
    ibmpc-hardware-test-board-base-machine-bound-board
    ibmpc-hardware-test-board-base-composition-board-segment-selector
    x86-core-soft-test-machine-machine-cpu-profile-gate
    ibmpc-hardware-test-board-base-composition-machine-protected-privilege-board
    x86-core-soft-test-machine-machine-protected-iret
    x86-core-soft-test-machine-machine-call-gate
    ibmpc-hardware-test-board-base-composition-board-call-gate-privilege-entry-board
    x86-core-soft-test-machine-machine-tss-iomap-port-authorization
    x86-core-soft-test-machine-machine-task-switch-cross-width
    ibmpc-hardware-test-board-base-composition-machine-task-switch32-paging
    x86-core-soft-test-machine-80386-paging
    ibmpc-hardware-test-board-base-composition-machine-fpu-escape
    x86-core-soft-test-machine-machine-fpu-interface
    x86-core-soft-test-machine-machine-fpu-8087
    ibmpc-hardware-test-board-base-composition-board-real-exception-final
    ibmpc-hardware-test-board-base-composition-board-protected-ud-delivery
    ibmpc-hardware-test-board-base-composition-board-real-ud-delivery
    ibmpc-hardware-test-board-base-machine-hardware-delivery
    ibmpc-hardware-test-board-base-board-interrupt-return-composition
    ibmpc-hardware-test-board-base-machine-vm86-lgdt-lidt
    ibmpc-hardware-test-board-base-composition-cpu-fault-diagnostic-observable
    x86-core-soft-test-machine-machine-configuration
    ibmpc-hardware-test-board-base-machine-port-ownership-board
    ibmpc-hardware-test-board-base-composition-machine-firmware-capability
    ibmpc-hardware-test-board-base-composition-machine-reset-rom-alias
    x86-core-soft-test-machine-machine-memory-device-registration
    ibmpc-hardware-test-board-base-board-pit-divider
    ibmpc-hardware-test-board-base-board-pit-irq0
    ibmpc-hardware-test-board-base-board-auxiliary-pit
    x86-core-soft-test-machine-machine-rom-route-transaction
    ibmpc-hardware-test-board-base-board-rtc-cmos
    ibmpc-hardware-test-board-base-board-pic-irq-lifecycle
    ibmpc-hardware-test-board-base-board-pic-command-priority
    ibmpc-hardware-test-board-base-board-pic-ocw3
    ibmpc-hardware-test-board-base-board-pic-lifecycle
    ibmpc-hardware-test-board-base-composition-board-pic-phase
    ibmpc-hardware-test-board-base-board-kbc-controller
    ibmpc-hardware-test-board-base-board-xt-ppi-keyboard
    ibmpc-hardware-test-board-at-board-kbc-serial-cadence
    ibmpc-hardware-test-board-base-board-kbc-aux-port
    ibmpc-hardware-test-board-base-board-dma-channel
    ibmpc-hardware-test-board-base-board-dma-binding-token
    ibmpc-hardware-test-board-base-board-media-provider
    ibmpc-hardware-test-board-base-board-rtc
    ibmpc-hardware-test-board-base-board-fdc
    ibmpc-hardware-test-board-base-board-fdc-topology-port
    ibmpc-hardware-test-board-base-board-fdc-media-change-port
    ibmpc-hardware-test-board-base-board-hdc
    ibmpc-hardware-test-board-base-board-xebec-wiring
    ibmpc-hardware-test-board-base-board-controller-authority
    ibmpc-hardware-test-board-base-composition-machine-board-binding-identity
    x86-core-soft-test-machine-machine-attachment-phases
    app-default-test-nxvm-kbc-aux-guest
    ibmpc-hardware-test-adapter-keyboard-mapper
    ibmpc-hardware-test-board-base-board-ega-external-port
    ibmpc-hardware-test-board-base-board-display-authority
    ibmpc-hardware-test-board-base-board-dma-rtc-authority
    ibmpc-hardware-test-board-base-board-cga-graphics-port
    ibmpc-hardware-test-board-base-board-cga-640-port
    ibmpc-hardware-test-board-base-board-ega-sequencer-port
    ibmpc-hardware-test-board-base-composition-board-ega-registration-transaction
    x86-core-soft-test-machine-memory-inspection
    ibmpc-hardware-test-board-base-board-ega-controller-port
    ibmpc-hardware-test-board-base-board-ega-planar-port
    app-default-test-nxvm-ega-sequencer-system
    app-default-test-nxvm-cga-graphics-system
    app-default-test-nxvm-ega-controller-system
    app-default-test-nxvm-display-composition
    x86-core-soft-test-machine-machine-stopped-lifecycle
    ibmpc-hardware-test-board-base-machine-cpu-pic-lifecycle
    ibmpc-hardware-test-board-base-composition-machine-cpu-reset-identity
    x86-core-soft-test-machine-machine-memory-reconfigure
    ibmpc-hardware-test-board-base-composition-machine-checked-memory
    x86-core-soft-test-machine-machine-immutable-rom-mapping
    x86-core-soft-test-machine-cpu-int-ivt
    emulator-machine-smoke
    emulator-session-smoke
    emulator-ui-smoke
    emulator-adapter-conformance
    ibmpc-hardware-test-board-base-profile-contract
    ibmpc-machine-test-runtime-backend-contract-soft
    host-smoke
    ibmpc-machine-test-runtime-executor-state
    storage-smoke
    app-default-test-nxvm-keyboard-host-ingress
    app-default-test-nxvm-host-cancellation
    app-default-test-nxvm-fault-outcome-runner
    app-default-test-nxvm-runner-error-propagation
    app-default-test-nxvm-cmos-rtc-port
    app-default-test-nxvm-pcat-ownership
    app-default-test-nxvm-fdc-port
    app-default-test-nxvm-fdc-read-track
    app-default-test-nxvm-runner-display-cadence
    app-default-test-nxvm-console-pause-resume
    app-default-test-nxvm-x86-debug-mapping
    app-default-test-nxvm-machine
    app-default-test-nxvm-initialization-atomicity
    app-default-test-nxvm-machine-media-lifecycle
    app-default-test-nxvm-machine-speed-policy
    app-default-test-nxvm-dma-deadline
    app-5170-test-machine-dma-deadline
    app-5160-test-machine-dma-deadline
    app-default-test-machine-plan
    app-5170-test-machine-plan
    app-5160-test-machine)
list(REMOVE_ITEM PROJECT_UNIT_TEST_TARGETS
    emulator-machine-smoke
    emulator-session-smoke
    emulator-ui-smoke
    emulator-adapter-conformance
    host-smoke
    storage-smoke)

# This root-level list is the repository registration index, not an App
# ownership list.  These Core-owned targets remain here solely so its exact
# CTest partition check accounts for their routes under test/ibmpc-hardware.
list(APPEND PROJECT_UNIT_TEST_TARGETS
    ibmpc-hardware-test-board-base-machine-time
    ibmpc-hardware-test-board-base-machine-competition
    machine-8086-timing-manifest-runner
    machine-8088-timing-manifest-runner
    machine-80186-timing-manifest-runner
    machine-80286-timing-manifest-runner
    machine-80386-timing-manifest-runner
    x86-core-soft-inventory-80186
    x86-core-soft-inventory-80286
    x86-core-soft-inventory-80386)

# The undefined-opcode verifier inventories actual unit sources, rather than a second hand-maintained
# target list.  Every source that names a #UD producer/assertion must still
# have one explicit real-delivery or terminal disposition below.
set(PROJECT_UNDEFINED_OPCODE_UNIT_TEST_TARGETS)

list(APPEND PROJECT_UNIT_TEST_TARGETS
    x86-core-soft-test-machine-core-contract
    x86-core-soft-test-machine-machine-lifecycle
    x86-core-soft-machine-neutral-link-smoke
    x86-core-soft-test-machine-machine-trace
    x86-core-soft-test-machine-machine-external-time-trace
    app-5170-test-machine-clock-contract
    ibmpc-hardware-test-board-base-board-plan
    ibmpc-hardware-test-board-base-composition-machine-instance
    ibmpc-hardware-test-board-base-composition-machine-explicit-time
    x86-core-soft-test-machine-machine-debug
    x86-core-soft-test-cpu-cpu-execution-fault-event
    app-default-test-nxvm-fdc-authority
    ibmpc-hardware-test-board-base-composition-cpu-fpu-profile
    x86-core-soft-test-cpu-cpu-execution-context
    x86-core-soft-test-cpu-cpu-fpu-profile-closure)

# A real-mode #UD owner must not rely on an all-zero IVT entry.  The terminal
# class is discovered from the shared preflight or guest-LIDT marker;
# the remaining two classes are deliberately explicit because they do not use
# that rollback helper.  Keep these target lists exact: configure fails if an
# inventoried owner has no one disposition.
set(PROJECT_UNDEFINED_OPCODE_REAL_DELIVERY_TARGETS
    ibmpc-hardware-test-board-base-machine-debug-state-board
    x86-core-soft-test-machine-real-mode-corpus
    ibmpc-hardware-test-board-base-composition-board-real-ud-delivery
    )
set(PROJECT_UNDEFINED_OPCODE_NO_REAL_NEGATIVE_TARGETS
    x86-core-soft-test-cpu-cpu-execution-fault-event
    x86-core-soft-test-cpu-cpu-descriptor-system
    x86-core-soft-test-cpu-cpu-lar-lsl
    x86-core-soft-test-cpu-cpu-verr-verw
    ibmpc-hardware-test-board-base-composition-machine-fpu-escape
    x86-core-soft-test-cpu-cpu-control-state
    x86-core-soft-test-cpu-cpu-control-transfer-branch
    x86-core-soft-test-cpu-cpu-control-transfer-far
    x86-core-soft-test-cpu-cpu-debug-state
    x86-core-soft-test-cpu-cpu-protected-data-access
    x86-core-soft-test-cpu-cpu-protected-far
    ibmpc-hardware-test-board-base-composition-board-protected-ud-delivery
    x86-core-soft-test-machine-machine-task-switch-cross-width
    ibmpc-hardware-test-board-base-machine-vm86-delivery)

function(project_verify_undefined_opcode_dispositions)
foreach(undefined_opcode_target IN LISTS PROJECT_UNDEFINED_OPCODE_UNIT_TEST_TARGETS)
    if(NOT TARGET ${undefined_opcode_target})
        message(FATAL_ERROR
            "Undefined-opcode owner is not a registered test target: ${undefined_opcode_target}")
    endif()
    get_target_property(undefined_opcode_sources ${undefined_opcode_target} SOURCES)
    get_target_property(undefined_opcode_source_dir ${undefined_opcode_target} SOURCE_DIR)
    set(undefined_opcode_found FALSE)
    set(undefined_opcode_terminal FALSE)
    set(undefined_opcode_delivery_marker FALSE)
    foreach(undefined_opcode_source IN LISTS undefined_opcode_sources)
        if(IS_ABSOLUTE "${undefined_opcode_source}")
            set(undefined_opcode_source_path "${undefined_opcode_source}")
        else()
            set(undefined_opcode_source_path
                "${undefined_opcode_source_dir}/${undefined_opcode_source}")
        endif()
        if(EXISTS "${undefined_opcode_source_path}")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${undefined_opcode_source_path}")
            file(READ "${undefined_opcode_source_path}" undefined_opcode_source_text)
            if(undefined_opcode_source_text MATCHES
                "X86_CORE_BASE_VCPUINS_EXCEPT_UD|X86_CORE_SOFT_CPU_SET_EXCEPT_UD|x86_core_soft_cpu_undefined_opcode")
                set(undefined_opcode_found TRUE)
            endif()
            if(undefined_opcode_source_text MATCHES
                "REAL_UD_TERMINAL_GUEST_LIDT|REAL_UD_TERMINAL_CPU_OWNER|REAL_UD_TERMINAL_IVT_REJECT")
                set(undefined_opcode_terminal TRUE)
            endif()
            if(undefined_opcode_source_text MATCHES "REAL_UD_DELIVERY_CONTRACT")
                set(undefined_opcode_delivery_marker TRUE)
            endif()
        endif()
    endforeach()
    if(NOT undefined_opcode_found)
        message(FATAL_ERROR
            "Undefined-opcode owner has no #UD source assertion: ${undefined_opcode_target}")
    endif()
    list(FIND PROJECT_UNDEFINED_OPCODE_REAL_DELIVERY_TARGETS "${undefined_opcode_target}"
        undefined_opcode_delivery_index)
    list(FIND PROJECT_UNDEFINED_OPCODE_NO_REAL_NEGATIVE_TARGETS "${undefined_opcode_target}"
        undefined_opcode_nonreal_index)
    if(undefined_opcode_terminal)
        if(NOT undefined_opcode_delivery_index LESS 0 OR NOT undefined_opcode_nonreal_index LESS 0)
            message(FATAL_ERROR
                "Undefined-opcode terminal owner has a conflicting disposition: "
                "${undefined_opcode_target}")
        endif()
    elseif(undefined_opcode_delivery_index LESS 0 AND undefined_opcode_nonreal_index LESS 0)
        message(FATAL_ERROR
            "Undefined-opcode owner lacks real-mode delivery disposition: "
            "${undefined_opcode_target}")
    elseif(NOT undefined_opcode_delivery_index LESS 0 AND NOT undefined_opcode_nonreal_index LESS 0)
        message(FATAL_ERROR
            "Undefined-opcode owner has multiple non-terminal dispositions: "
            "${undefined_opcode_target}")
    elseif(NOT undefined_opcode_delivery_index LESS 0 AND
        NOT undefined_opcode_delivery_marker)
        message(FATAL_ERROR
            "Undefined-opcode delivery owner lacks its source contract marker: "
            "${undefined_opcode_target}")
    endif()
endforeach()
endfunction()

function(project_verify_undefined_opcode_unit_test_inventory)
foreach(undefined_opcode_candidate_target IN LISTS PROJECT_UNIT_TEST_TARGETS)
    get_target_property(undefined_opcode_candidate_sources ${undefined_opcode_candidate_target} SOURCES)
    get_target_property(undefined_opcode_candidate_source_dir ${undefined_opcode_candidate_target} SOURCE_DIR)
    foreach(undefined_opcode_candidate_source IN LISTS undefined_opcode_candidate_sources)
        if(IS_ABSOLUTE "${undefined_opcode_candidate_source}")
            set(undefined_opcode_candidate_source_path "${undefined_opcode_candidate_source}")
        else()
            set(undefined_opcode_candidate_source_path "${undefined_opcode_candidate_source_dir}/${undefined_opcode_candidate_source}")
        endif()
        if(EXISTS "${undefined_opcode_candidate_source_path}")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${undefined_opcode_candidate_source_path}")
            file(READ "${undefined_opcode_candidate_source_path}" undefined_opcode_candidate_source_text)
            if(undefined_opcode_candidate_source_text MATCHES
                "X86_CORE_BASE_VCPUINS_EXCEPT_UD|X86_CORE_SOFT_CPU_SET_EXCEPT_UD|x86_core_soft_cpu_undefined_opcode")
                list(APPEND PROJECT_UNDEFINED_OPCODE_UNIT_TEST_TARGETS
                    ${undefined_opcode_candidate_target})
                break()
            endif()
        endif()
    endforeach()
endforeach()
list(REMOVE_DUPLICATES PROJECT_UNDEFINED_OPCODE_UNIT_TEST_TARGETS)
project_verify_undefined_opcode_dispositions()
endfunction()

# Keep the DOS integration assertion in the opcode inventory without
# treating the executable as a unit test.
if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "default")
    list(APPEND PROJECT_UNDEFINED_OPCODE_UNIT_TEST_TARGETS app-default-test-integration-dos-nxvm-dos-mem-fault)
    list(APPEND PROJECT_UNDEFINED_OPCODE_NO_REAL_NEGATIVE_TARGETS app-default-test-integration-dos-nxvm-dos-mem-fault)
endif()
project_verify_undefined_opcode_unit_test_inventory()

set(PROJECT_LEGACY_M1_FDD_SMOKE_TARGETS
    app-default-test-integration-dos-nxvm-dos-prompt
    app-default-test-integration-dos-nxvm-dos-keyboard
    app-default-test-integration-dos-nxvm-dos-mem-fault
    app-default-test-integration-dos-nxvm-dos-video-port
    app-default-test-integration-dos-nxvm-cga-graphics-dos
    app-default-test-integration-dos-nxvm-cga-640-system
    app-default-test-integration-dos-nxvm-no-media-video-port
    app-default-test-integration-dos-nxvm-ega-planar-dos
    app-default-test-integration-dos-nxvm-ega-planar-dos-rom-int10
    app-default-test-integration-dos-nxvm-mouse-driver-dos
    app-default-test-integration-dos-nxvm-fdc-read-track-dos)
set(PROJECT_INTEGRATION_FDD_TARGETS
    app-default-test-integration-dos-nxvm-timer-firmware
    app-default-test-integration-dos-nxvm-debug-pause-boundary
    app-default-test-integration-dos-nxvm-unified-debug-backend
    app-default-test-integration-dos-nxvm-control-lifecycle-soft)
function(nxvm_add_service_integration target source)
    add_executable(${target} ${source})
    target_include_directories(${target} PRIVATE "${CMAKE_SOURCE_DIR}")
    target_link_libraries(${target} PRIVATE integration-session-ini-support)
    x86_core_select_machine(${target} x86-core-whp)
    set_property(TARGET ${target} PROPERTY NXVM_EXECUTION_REQUEST app-default-service)
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()

if(REPOSITORY_BUILD_WHP AND NXVM_PRODUCT_MACHINE_KEY STREQUAL "default")
    nxvm_add_service_integration(app-default-test-integration-dos-nxvm-control-lifecycle-whp
        $<TARGET_OBJECTS:app-default-test-integration-dos-nxvm-control-lifecycle>)
    list(APPEND PROJECT_INTEGRATION_FDD_TARGETS app-default-test-integration-dos-nxvm-control-lifecycle-whp)
endif()
set(PROJECT_INTEGRATION_FDD_HDD_TARGETS
    app-default-test-integration-dos-nxvm-default-profile
    app-default-test-integration-dos-nxvm-full-pc-session
    app-default-test-integration-windows-nxvm-windows31-checkpoint)
list(APPEND PROJECT_INTEGRATION_FDD_HDD_TARGETS app-default-test-integration-hdd-nxvm-int13-pio-soft)
if(TARGET app-default-test-integration-dos-nxvm-control-lifecycle-whp)
    nxvm_add_service_integration(app-default-test-integration-hdd-nxvm-int13-pio-whp
        $<TARGET_OBJECTS:app-default-test-integration-hdd-nxvm-int13-pio>)
    list(APPEND PROJECT_INTEGRATION_FDD_HDD_TARGETS app-default-test-integration-hdd-nxvm-int13-pio-whp)
endif()
set(PROJECT_INTEGRATION_DOS_FDD_HDD_TARGETS app-default-test-integration-hdd-nxvm-ata-pio-dos)
set(PROJECT_INTEGRATION_HDD_TARGETS app-default-test-integration-hdd-nxvm-hdc-hdd-boot)
set(PROJECT_INTEGRATION_PROFILE_FLOPPY_MATRIX_TARGETS
    vm-profile-floppy-boot-matrix)
set(PROJECT_INTEGRATION_PRODUCT_TARGETS
    ibmpc-machine-test-backend-integration-product-ini-identity
    app-5170-test-integration-my5170-console-lifecycle
    app-5170-test-integration-ini-cmos-seed
    session-ini-status-smoke
    )
set(PROJECT_INTEGRATION_TEST_TARGETS
    ${PROJECT_LEGACY_M1_FDD_SMOKE_TARGETS}
    ${PROJECT_INTEGRATION_FDD_TARGETS}
    ${PROJECT_INTEGRATION_HDD_TARGETS}
    ${PROJECT_INTEGRATION_FDD_HDD_TARGETS}
    ${PROJECT_INTEGRATION_DOS_FDD_HDD_TARGETS}
    ${PROJECT_INTEGRATION_PROFILE_FLOPPY_MATRIX_TARGETS}
    ${PROJECT_INTEGRATION_PRODUCT_TARGETS})

# Only register tests that exercise this product. The family matrix runs
# the four profile selections separately.
set(PROJECT_ACTIVE_INTEGRATION_TEST_TARGETS
    vm-profile-floppy-boot-matrix ibmpc-machine-test-backend-integration-product-ini-identity)
if(NXVM_PRODUCT_PROFILE STREQUAL "default-pc-at-80386-1440k-hdd")
    list(APPEND PROJECT_ACTIVE_INTEGRATION_TEST_TARGETS
        ${PROJECT_LEGACY_M1_FDD_SMOKE_TARGETS}
        ${PROJECT_INTEGRATION_FDD_TARGETS}
        ${PROJECT_INTEGRATION_HDD_TARGETS}
        ${PROJECT_INTEGRATION_FDD_HDD_TARGETS}
        ${PROJECT_INTEGRATION_DOS_FDD_HDD_TARGETS}
        session-ini-status-smoke)
elseif(NXVM_PRODUCT_PROFILE STREQUAL "ibm-5160-model-268-360k")
    list(APPEND PROJECT_ACTIVE_INTEGRATION_TEST_TARGETS
        session-ini-status-smoke)
elseif(NXVM_PRODUCT_PROFILE STREQUAL "ibm-5170-model-339-1200k")
    list(APPEND PROJECT_ACTIVE_INTEGRATION_TEST_TARGETS
        app-5170-test-integration-my5170-console-lifecycle
        app-5170-test-integration-ini-cmos-seed
        session-ini-status-smoke)
endif()

# The unit-registration gate keeps one canonical partition.  A duplicate is a
# registration defect, not an aggregate-list cleanup opportunity.
list(REMOVE_ITEM PROJECT_UNIT_TEST_TARGETS ${PROJECT_INTEGRATION_TEST_TARGETS})
function(project_verify_unit_test_partition)
    set(project_unit_test_partition_targets)
    foreach(project_unit_test_target IN LISTS PROJECT_UNIT_TEST_TARGETS)
        if(NOT TARGET ${project_unit_test_target})
            message(FATAL_ERROR
                "Unit target is missing: ${project_unit_test_target}")
        endif()
        list(FIND project_unit_test_partition_targets "${project_unit_test_target}"
            project_unit_test_target_index)
        if(NOT project_unit_test_target_index EQUAL -1)
            message(FATAL_ERROR
                "Unit target is duplicated: ${project_unit_test_target}")
        endif()
        list(APPEND project_unit_test_partition_targets "${project_unit_test_target}")
    endforeach()

    set(project_integration_media_targets)
    foreach(project_unit_test_target IN LISTS PROJECT_ACTIVE_INTEGRATION_TEST_TARGETS)
            if(NOT TARGET ${project_unit_test_target})
                message(FATAL_ERROR
                    "Current media target is missing: ${project_unit_test_target}")
            endif()
            list(FIND project_unit_test_partition_targets "${project_unit_test_target}"
                project_unit_test_target_index)
            list(FIND project_integration_media_targets "${project_unit_test_target}"
                project_integration_media_index)
            if(NOT project_integration_media_index EQUAL -1)
                message(FATAL_ERROR
                    "Current media target has multiple classifications: "
                    "${project_unit_test_target}")
            endif()
            list(APPEND project_integration_media_targets "${project_unit_test_target}")
            if(project_unit_test_target_index EQUAL -1)
                list(APPEND project_unit_test_partition_targets "${project_unit_test_target}")
            endif()
    endforeach()
    set(PROJECT_ALL_TEST_TARGETS "${project_unit_test_partition_targets}"
        PARENT_SCOPE)
endfunction()
project_verify_unit_test_partition()
set(PROJECT_ALL_TEST_TARGETS ${PROJECT_ALL_TEST_TARGETS})
set(PROJECT_UNIT_TEST_TARGETS ${PROJECT_ALL_TEST_TARGETS})
list(REMOVE_ITEM PROJECT_UNIT_TEST_TARGETS
    ${PROJECT_INTEGRATION_TEST_TARGETS})
set(PROJECT_UNIT_TEST_JOBS "4" CACHE STRING
    "Positive CTest parallel job count for current smoke targets")
if(NOT PROJECT_UNIT_TEST_JOBS MATCHES "^[1-4]$")
    message(FATAL_ERROR
        "PROJECT_UNIT_TEST_JOBS must be between 1 and 4, got: ${PROJECT_UNIT_TEST_JOBS}")
endif()
set(PROJECT_UNIT_TEST_DEADLINE_SECONDS "300" CACHE STRING
    "Aggregate deadline for the complete test-aggregate CTest invocation")
if(NOT PROJECT_UNIT_TEST_DEADLINE_SECONDS MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR
        "PROJECT_UNIT_TEST_DEADLINE_SECONDS must be a positive integer, got: ${PROJECT_UNIT_TEST_DEADLINE_SECONDS}")
endif()
set(PROJECT_INTEGRATION_TEST_JOBS "4" CACHE STRING
    "Positive CTest parallel job count for external integration tests")
if(NOT PROJECT_INTEGRATION_TEST_JOBS MATCHES "^[1-4]$")
    message(FATAL_ERROR
        "PROJECT_INTEGRATION_TEST_JOBS must be between 1 and 4, got: ${PROJECT_INTEGRATION_TEST_JOBS}")
endif()
set(PROJECT_ASSETS_ROOT "${CMAKE_SOURCE_DIR}/../nxvm-assets/media-nxvm" CACHE PATH
    "Owner-provided local asset root for current runtime smoke coverage")

if(TARGET app-default-test-diagnostic-windows-nxvm-windows31-hdd-admission-probe)
    set(PROJECT_WINDOWS31_CHECKPOINT_HDD_IMAGE "" CACHE FILEPATH
        "Owner-supplied local HDD image for the opt-in Windows readiness checkpoint")
    # The retained Windows HDD/INT13 observation remains explicitly outside
    # the current gate.  The runner validates this opt-in input before it can
    # execute the host-side diagnostic probe.
    add_custom_target(run-windows31-hdd-checkpoint
        COMMAND "${CMAKE_COMMAND}"
            "-DPROJECT_WINDOWS31_CHECKPOINT_EXECUTABLE:FILEPATH=$<TARGET_FILE:app-default-test-diagnostic-windows-nxvm-windows31-hdd-admission-probe>"
            "-DPROJECT_WINDOWS31_CHECKPOINT_HDD_IMAGE:FILEPATH=${PROJECT_WINDOWS31_CHECKPOINT_HDD_IMAGE}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/run_windows31_hdd_checkpoint.cmake"
        DEPENDS app-default-test-diagnostic-windows-nxvm-windows31-hdd-admission-probe
        COMMENT "Running the opt-in owner-supplied Windows readiness HDD checkpoint"
        VERBATIM)
endif()

test_fixture_object(app-default-test-integration-dos-nxvm-control-lifecycle test/app-default/integration/dos/nxvm_control_lifecycle_smoke.c app-default-test-integration-dos-nxvm-control-lifecycle-soft)
test_fixture_object(app-default-test-integration-hdd-nxvm-int13-pio test/app-default/integration/hdd/nxvm_int13_pio_smoke.c app-default-test-integration-hdd-nxvm-int13-pio-soft)

# Keep the capture archive out of non-observing unit and session links.
foreach(observer IN ITEMS app-default-test-integration-dos-nxvm-control-lifecycle-soft app-default-test-integration-hdd-nxvm-int13-pio-soft
        app-default-test-integration-dos-nxvm-control-lifecycle-whp app-default-test-integration-hdd-nxvm-int13-pio-whp app-default-test-integration-windows-nxvm-windows31-checkpoint
        app-default-test-diagnostic-windows-nxvm-windows31-setup-probe app-default-test-diagnostic-dos-nxvm-dos-fdisk-probe app-default-test-integration-dos-nxvm-dos-prompt
        app-default-test-integration-dos-nxvm-dos-keyboard app-default-test-integration-dos-nxvm-dos-mem-fault)
    if(TARGET ${observer})
        target_link_libraries(${observer} PRIVATE nxvm-test-capture)
    endif()
endforeach()

function(pc_test_owner label output)
    if(label STREQUAL "app-default")
        set(owner nxvm)
    else()
        string(REGEX REPLACE "^app-" "my" owner "${label}")
    endif()
    set(${output} "${owner}" PARENT_SCOPE)
endfunction()

function(project_test_app_label target out_label)
    get_target_property(project_test_sources ${target} SOURCES)
    get_target_property(project_test_source_dir ${target} SOURCE_DIR)
    set(project_test_labels)
    # A probe may link a shared main object without compiling a local C file.
    if(project_test_sources MATCHES "^[$]<TARGET_OBJECTS:([^>]+)>$")
        get_target_property(project_test_source_dir ${CMAKE_MATCH_1} SOURCE_DIR)
        get_target_property(project_test_sources ${CMAKE_MATCH_1} SOURCES)
    endif()

    foreach(project_test_source IN LISTS project_test_sources)
        if(IS_ABSOLUTE "${project_test_source}")
            set(project_test_source_path "${project_test_source}")
        else()
            set(project_test_source_path "${project_test_source_dir}/${project_test_source}")
        endif()
        file(RELATIVE_PATH project_test_relative_path
            "${CMAKE_SOURCE_DIR}" "${project_test_source_path}")
        if(project_test_relative_path MATCHES "^test/app-default/")
            list(APPEND project_test_labels app-default)
        elseif(project_test_relative_path MATCHES "^test/app-5160/")
            list(APPEND project_test_labels app-5160)
        elseif(project_test_relative_path MATCHES "^test/app-5170/")
            list(APPEND project_test_labels app-5170)
        elseif(project_test_relative_path MATCHES "^test/(integration/pc|ibmpc-machine/backend/diagnostic)/")
            list(APPEND project_test_labels ibmpc-machine)
        elseif(project_test_relative_path MATCHES "^test/ibmpc-hardware/board-base/composition/[^/]+_smoke[.]c$")
            list(APPEND project_test_labels ibmpc-hardware)
        elseif(project_test_relative_path MATCHES "^test/ibmpc-machine/runtime/qualification/")
            list(APPEND project_test_labels pc-qualification)
        endif()
    endforeach()
    list(REMOVE_DUPLICATES project_test_labels)
    list(LENGTH project_test_labels project_test_label_count)
    if(project_test_label_count EQUAL 1)
        list(GET project_test_labels 0 project_test_label)
        set(${out_label} "${project_test_label}" PARENT_SCOPE)
    else()
        set(${out_label} "" PARENT_SCOPE)
    endif()
endfunction()

function(project_add_test target route)
    set(case_target "${target}")
    if(target STREQUAL "session-ini-status-smoke")
        set(target "${pc_prefix}${target}")
    endif()
    if(NOT TARGET ${target})
        message(FATAL_ERROR "Current smoke target is missing: ${target}")
    endif()
    get_property(project_unit_test_registered_targets GLOBAL
        PROPERTY PROJECT_UNIT_TEST_REGISTERED_TARGETS)
    list(FIND project_unit_test_registered_targets "${pc_prefix}${case_target}"
        project_unit_test_registered_index)
    if(NOT project_unit_test_registered_index EQUAL -1)
        message(FATAL_ERROR "Current smoke target is registered twice: ${target}")
    endif()
    set_property(GLOBAL APPEND PROPERTY
        PROJECT_UNIT_TEST_REGISTERED_TARGETS "${pc_prefix}${case_target}")
    project_test_app_label(${target} project_test_app_label)
    if(route STREQUAL "integration")
        set(receiver "${NXVM_PRODUCT_ARTIFACT_NAME}")
    else()
        pc_test_owner("${project_test_app_label}" receiver)
    endif()
    if(ARGV2 STREQUAL "CMAKE_SCRIPT")
        list(POP_FRONT ARGN)
        owner_test("${receiver}" "${route}.${case_target}" "${CMAKE_COMMAND}" ${ARGN})
    else()
        owner_test("${receiver}" "${route}.${case_target}" "$<TARGET_FILE:${target}>" ${ARGN})
    endif()
    set(project_test_labels "${route}")
    if(NOT project_test_app_label STREQUAL "")
        list(APPEND project_test_labels "${project_test_app_label}")
    endif()
    owner_properties("${route}.${case_target}" PROPERTIES
        LABELS "${project_test_labels}"
        TIMEOUT 30)
endfunction()

function(project_add_ini_boot_case session_file)
    set(project_ini_boot_session_path "nxvm.ini")
    if(NOT EXISTS "${NXVM_PRODUCT_FIXTURE}/${project_ini_boot_session_path}")
        message(FATAL_ERROR "INI boot session is missing: ${session_file}")
    endif()
    set(project_ini_boot_test_suffix "vm-profile-floppy-boot-matrix.${session_file}")
    set(project_ini_boot_test "integration.${project_ini_boot_test_suffix}")
    # These are real turbo guest boots with a bounded wall-clock terminal.
    set(project_ini_boot_timeout 190)
    set(project_ini_boot_arguments)
    get_property(project_ini_boot_registered_cases GLOBAL
        PROPERTY PROJECT_INI_BOOT_REGISTERED_CASES)
    list(FIND project_ini_boot_registered_cases "${project_ini_boot_test_suffix}"
        project_ini_boot_registered_index)
    if(NOT project_ini_boot_registered_index EQUAL -1)
        message(FATAL_ERROR "INI boot case is registered twice: ${session_file}")
    endif()
    set_property(GLOBAL APPEND PROPERTY PROJECT_INI_BOOT_REGISTERED_CASES
        "${project_ini_boot_test_suffix}")
    set(project_ini_boot_workspace "${REPOSITORY_TEST_WORK}/test/${project_ini_boot_test}")
    file(MAKE_DIRECTORY "${project_ini_boot_workspace}")
    owner_test(${NXVM_PRODUCT_ARTIFACT_NAME} "${project_ini_boot_test}" "$<TARGET_FILE:${pc_prefix}vm-profile-floppy-boot-matrix>"
            "${NXVM_PRODUCT_FIXTURE}" "${project_ini_boot_session_path}"
            ${project_ini_boot_arguments})
    owner_properties("${project_ini_boot_test}" PROPERTIES
        LABELS "integration;ibmpc-machine"
        SKIP_RETURN_CODE 77
        TIMEOUT ${project_ini_boot_timeout}
        RUN_SERIAL TRUE
        WORKING_DIRECTORY "${project_ini_boot_workspace}")
endfunction()

function(project_add_ini_integration_test target session_file)
    set(project_ini_boot_test "integration.${target}")
    set(project_ini_boot_workspace "${REPOSITORY_TEST_WORK}/test/${pc_prefix}${project_ini_boot_test}")

    set(project_ini_boot_session_path "nxvm.ini")
    if(NOT EXISTS
       "${NXVM_PRODUCT_FIXTURE}/${project_ini_boot_session_path}")
        message(FATAL_ERROR
            "INI boot integration session is missing: ${session_file}")
    endif()
    file(MAKE_DIRECTORY "${project_ini_boot_workspace}")
    project_add_test(${target} integration "${NXVM_PRODUCT_FIXTURE}"
        "${project_ini_boot_session_path}" ${ARGN})
    owner_properties("${project_ini_boot_test}" PROPERTIES
        SKIP_RETURN_CODE 77
        WORKING_DIRECTORY "${project_ini_boot_workspace}")
endfunction()

get_property(shared_core_test_names DIRECTORY "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware" PROPERTY TESTS)
get_property(shared_cpu_test_names DIRECTORY "${PROJECT_SOURCE_DIR}/test/x86-core-soft" PROPERTY TESTS)
list(APPEND shared_core_test_names ${shared_cpu_test_names})
foreach(pkg IN ITEMS ibmpc-machine)
    set(dir "${PROJECT_SOURCE_DIR}/test/${pkg}")
    get_property(names DIRECTORY "${dir}" PROPERTY TESTS)
    get_property(targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    list(APPEND shared_core_test_names ${names})
    list(APPEND shared_core_test_targets ${targets})
endforeach()
get_directory_property(shared_cpu_test_targets
    DIRECTORY "${PROJECT_SOURCE_DIR}/test/x86-core-soft"
    DEFINITION SHARED_X86_CORE_SOFT_TEST_TARGETS)
set(shared_core_x86_test_targets ${NXVM_X86_TEST_TARGETS})
get_directory_property(shared_core_board_test_targets
    DIRECTORY "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware"
    DEFINITION IBMPC_HARDWARE_TEST_BOARD_TARGETS)
list(APPEND shared_core_test_targets
    ${shared_core_x86_test_targets} ${shared_core_board_test_targets} ${shared_cpu_test_targets})
foreach(app IN ITEMS nxvm my5160 my5170)
    add_custom_target(build-${app}-units)
endforeach()
foreach(target IN LISTS PROJECT_UNIT_TEST_TARGETS)
    project_test_app_label(${target} unit_owner)
    pc_test_owner("${unit_owner}" product)
    if(TARGET build-${product}-units)
        add_dependencies(build-${product}-units ${target})
    endif()
    # Canonical component cases already own these executables. Do not also
    # register a product unit.* alias for the identical command.
    if(target IN_LIST shared_core_test_targets AND
       NOT "unit.${target}" IN_LIST shared_core_test_names)
        set_property(GLOBAL APPEND PROPERTY
            PROJECT_UNIT_TEST_REGISTERED_TARGETS ${target})
        continue()
    endif()
    if(NOT "unit.${target}" IN_LIST shared_core_test_names)
        project_add_test(${target} unit)
    else()
        set_property(GLOBAL APPEND PROPERTY PROJECT_UNIT_TEST_REGISTERED_TARGETS ${target})
    endif()
endforeach()

owner_test(nxvm unit.nxvm-firmware-embedding "${CMAKE_COMMAND}"
        "-DWORK=${REPOSITORY_TEST_WORK}/test/nxvm-firmware-embedding"
        "-DEMBED_SCRIPT=${CMAKE_SOURCE_DIR}/src/ibmpc-machine/backend/embed_firmware.cmake"
        -P "${CMAKE_SOURCE_DIR}/test/app-default/firmware/firmware_embedding.cmake")
owner_properties(unit.nxvm-firmware-embedding PROPERTIES LABELS "unit;app-default")
owner_test(nxvm unit.nxvm-firmware-build "${CMAKE_COMMAND}"
        "-DBUILDER=$<TARGET_FILE:nxvm-firmware-build>"
        "-DSOURCE=${CMAKE_SOURCE_DIR}/src/app-default/firmware"
        "-DWORK=${REPOSITORY_TEST_WORK}/test/nxvm-firmware-build"
        -P "${CMAKE_SOURCE_DIR}/test/app-default/firmware/firmware_build.cmake")
owner_properties(unit.nxvm-firmware-build PROPERTIES LABELS "unit;app-default" TIMEOUT 30)
# Fixed-write unit smokes need an owned build-tree directory so CTest jobs
# cannot contribute fixture state to another smoke.
foreach(target IN ITEMS
    app-5160-test-machine)
    set(project_console_smoke_workspace
        "${REPOSITORY_TEST_WORK}/test/${target}")
    file(MAKE_DIRECTORY "${project_console_smoke_workspace}")
    owner_properties("unit.${target}" PROPERTIES
        WORKING_DIRECTORY "${project_console_smoke_workspace}")
endforeach()

if(NXVM_PRODUCT_PROFILE STREQUAL "default-pc-at-80386-1440k-hdd")
foreach(target IN LISTS PROJECT_INTEGRATION_FDD_TARGETS)
    project_add_ini_integration_test(${target} default-pc-at-80386-1440k-hdd.ini)
endforeach()
# Three boot checkpoints plus two deliberate running intervals exceed the
# generic single-boot timeout even when each checkpoint stays within budget.
owner_properties(integration.app-default-test-integration-dos-nxvm-control-lifecycle-soft PROPERTIES TIMEOUT 60)
if(TARGET app-default-test-integration-dos-nxvm-control-lifecycle-whp)
    owner_properties(integration.app-default-test-integration-dos-nxvm-control-lifecycle-whp PROPERTIES TIMEOUT 60)
endif()
foreach(target IN LISTS PROJECT_LEGACY_M1_FDD_SMOKE_TARGETS)
    if(target STREQUAL "app-default-test-integration-dos-nxvm-dos-keyboard")
        project_add_ini_integration_test(${target} default-pc-at-80386-1440k-hdd.ini extended)
    else()
        project_add_ini_integration_test(${target} default-pc-at-80386-1440k-hdd.ini)
    endif()
endforeach()
foreach(target IN LISTS PROJECT_INTEGRATION_HDD_TARGETS)
    project_add_ini_integration_test(${target} default-pc-at-80386-1440k-hdd.ini)
endforeach()
foreach(target IN LISTS PROJECT_INTEGRATION_FDD_HDD_TARGETS)
    if(target STREQUAL "app-default-test-integration-windows-nxvm-windows31-checkpoint" OR target STREQUAL "app-default-test-integration-dos-nxvm-full-pc-session" OR
       target STREQUAL "app-default-test-integration-hdd-nxvm-int13-pio-soft" OR target STREQUAL "app-default-test-integration-hdd-nxvm-int13-pio-whp")
        project_add_ini_integration_test(${target} default-pc-at-80386-1440k-hdd.ini)
    elseif(target STREQUAL "app-default-test-integration-dos-nxvm-default-profile")
        project_add_ini_integration_test(${target} default-pc-at-80386-1440k-hdd.ini
            "nxvm.ini")
    else()
        message(FATAL_ERROR "INI boot integration mapping is missing: ${target}")
    endif()
endforeach()
foreach(target IN LISTS PROJECT_INTEGRATION_DOS_FDD_HDD_TARGETS)
    project_add_ini_integration_test(${target} default-pc-at-80386-1440k-hdd.ini)
endforeach()
project_add_ini_integration_test(session-ini-status-smoke
    default-pc-at-80386-1440k-hdd.ini)
endif()

function(pc_identity_case)
    set(work "${REPOSITORY_TEST_WORK}/test/${pc_prefix}pc-product-ini-identity")
    file(MAKE_DIRECTORY "${work}")
    project_add_test(ibmpc-machine-test-backend-integration-product-ini-identity integration
        "${repository_test_host}" "$<TARGET_FILE:${PROJECT_CURRENT_VM_ARTIFACT_TARGET}>" "${work}")
    owner_properties(integration.ibmpc-machine-test-backend-integration-product-ini-identity PROPERTIES
        WORKING_DIRECTORY "${work}" LABELS "ibmpc-machine;integration" TIMEOUT 45 RUN_SERIAL TRUE)
endfunction()
pc_identity_case()

function(project_add_console_integration_test target)
    # Delivery installs after building and before CTest. Stage the actual
    # installed pair at test time so a previous delivery cannot be tested.
    if(REPOSITORY_TEST_CANDIDATES)
        if(NOT REPOSITORY_TEST_CANDIDATES STREQUAL "current")
            message(FATAL_ERROR "Expected the current test package root")
        endif()
        set(host "${repository_test_host}")
        set(backend "$<TARGET_FILE:${PROJECT_CURRENT_VM_ARTIFACT_TARGET}>")
        add_dependencies(${target} ${PROJECT_CURRENT_VM_ARTIFACT_TARGET})
    else()
        set(host "${CMAKE_SOURCE_DIR}/assets/$<TARGET_FILE_NAME:exe-nxvm>")
        set(backend "${CMAKE_SOURCE_DIR}/assets/$<TARGET_FILE_NAME:${PROJECT_CURRENT_VM_ARTIFACT_TARGET}>")
    endif()
    set(package "packages/${PROJECT_ARTIFACT_ARCHITECTURE}/${NXVM_PRODUCT_ARTIFACT_NAME}")
    project_add_test(${target} integration CMAKE_SCRIPT
        "-DHOST=${host}" "-DBACKEND=${backend}" "-DDESTINATION=${package}"
        "-DINI=${NXVM_PRODUCT_FIXTURE}/nxvm.ini" "-DPROBE=$<TARGET_FILE:${target}>"
        -P "${CMAKE_SOURCE_DIR}/cmake/Current.cmake")
    owner_properties("integration.${target}" PROPERTIES SKIP_RETURN_CODE 77)
endfunction()
if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "xt")
    include("${CMAKE_SOURCE_DIR}/test/app-5160/integration/register.cmake")
elseif(NXVM_PRODUCT_MACHINE_KEY STREQUAL "at")
    include("${CMAKE_SOURCE_DIR}/test/app-5170/integration/register.cmake")
else()
foreach(project_ini_boot_session IN ITEMS ${NXVM_PRODUCT_PROFILE}.ini)
    project_add_ini_boot_case(${project_ini_boot_session})
endforeach()
endif()
if(NXVM_PRODUCT_PROFILE STREQUAL "default-pc-at-80386-1440k-hdd")
    owner_properties("integration.app-default-test-integration-windows-nxvm-windows31-checkpoint" PROPERTIES
        TIMEOUT 130)
endif()
owner_properties("unit.app-default-test-nxvm-runner-display-cadence" PROPERTIES
    RUN_SERIAL TRUE)

get_property(project_unit_test_registered_targets GLOBAL
    PROPERTY PROJECT_UNIT_TEST_REGISTERED_TARGETS)
set(project_unit_test_single_targets ${PROJECT_ALL_TEST_TARGETS})
list(REMOVE_ITEM project_unit_test_single_targets vm-profile-floppy-boot-matrix)
foreach(project_unit_test_target IN LISTS project_unit_test_single_targets)
    list(FIND project_unit_test_registered_targets "${project_unit_test_target}"
        project_unit_test_registered_index)
    if(project_unit_test_registered_index EQUAL -1)
        message(FATAL_ERROR
            "Canonical unit target is not registered: ${project_unit_test_target}")
    endif()
endforeach()
list(LENGTH project_unit_test_single_targets project_unit_test_expected_count)
list(LENGTH project_unit_test_registered_targets project_unit_test_registered_count)
if(NOT project_unit_test_expected_count EQUAL project_unit_test_registered_count)
    message(FATAL_ERROR
        "Unit registration has an unexpected target.")
endif()
get_property(project_ini_boot_registered_cases GLOBAL
    PROPERTY PROJECT_INI_BOOT_REGISTERED_CASES)
list(LENGTH project_ini_boot_registered_cases project_ini_boot_registered_case_count)
if(NOT project_ini_boot_registered_case_count EQUAL 1)
    message(FATAL_ERROR "Fixed product build must register exactly one matching boot row.")
endif()
set(PROJECT_UNIT_TEST_AUXILIARY_TESTS
    nxvm-firmware-embedding nxvm-firmware-build fdc-boundary-negative
    core-machine-8086-timing-results core-machine-8088-timing-results core-machine-8086-decoder-ledger)
if(REPOSITORY_BUILD_WHP)
    list(APPEND PROJECT_UNIT_TEST_AUXILIARY_TESTS ibmpc-machine-test-runtime-backend-contract-whp)
endif()
if(REPOSITORY_BUILD_WHP AND MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set(linear_dir test/app-default/diagnostic/linear)
    add_library(app-default-test-diagnostic-linear-objects OBJECT ${linear_dir}/main.c ${linear_dir}/surface.c
        ${linear_dir}/matrix.c ${linear_dir}/window.c)
    target_compile_options(app-default-test-diagnostic-linear-objects PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
    target_link_libraries(app-default-test-diagnostic-linear-objects PRIVATE emulator-machine kvm-window x86-core-machine-api)
    foreach(binding IN ITEMS software hardware)
        set(probe app-default-test-diagnostic-linear-${binding})
        add_executable(${probe} $<TARGET_OBJECTS:app-default-test-diagnostic-linear-objects> ${linear_dir}/${binding}.c)
        target_compile_options(${probe} PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
        target_link_libraries(${probe} PRIVATE emulator-machine kvm-window gdi32 user32)
        if(binding STREQUAL "hardware")
            target_link_libraries(${probe} PRIVATE x86-core-whp)
            x86_core_select_machine(${probe} x86-core-whp)
            target_link_options(${probe} PRIVATE
                LINKER:--wrap=WHvMapGpaRange LINKER:--wrap=WHvRunVirtualProcessor)
        else()
            target_link_libraries(${probe} PRIVATE x86-core-soft)
            x86_core_select_machine(${probe} x86-core-soft)
        endif()
        list(APPEND PROJECT_UNIT_TEST_AUXILIARY_TESTS ${probe})
        list(APPEND diagnostic_display_tests ${probe})
        project_add_test(${probe} integration)
        owner_properties(integration.${probe} PROPERTIES
            RUN_SERIAL TRUE TIMEOUT 60)
    endforeach()
endif()
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/unit-test-targets.txt"
    CONTENT "$<JOIN:${project_unit_test_single_targets},\n>\n")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/unit-test-auxiliary-tests.txt"
    CONTENT "$<JOIN:${PROJECT_UNIT_TEST_AUXILIARY_TESTS},\n>\n")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/ini-boot-tests.txt"
    CONTENT "$<JOIN:${project_ini_boot_registered_cases},\n>\n")
add_custom_target(verify-unit-test-registration
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_UNIT_TEST_CURRENT_TARGETS_FILE:FILEPATH=${CMAKE_BINARY_DIR}/unit-test-targets.txt
        -DPROJECT_UNIT_TEST_AUXILIARY_TESTS_FILE:FILEPATH=${CMAKE_BINARY_DIR}/unit-test-auxiliary-tests.txt
        -DPROJECT_UNIT_TEST_CTEST_FILE:FILEPATH=${CMAKE_BINARY_DIR}/CTestTestfile.cmake
        -DPROJECT_INI_BOOT_CASES_FILE:FILEPATH=${CMAKE_BINARY_DIR}/ini-boot-tests.txt
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_unit_test_registration.cmake"
    COMMENT "Verifying unit registration integrity"
    VERBATIM)
add_custom_target(verify-integration-ini-boundary
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_integration_ini_boundary.cmake"
    COMMENT "Verifying integration sessions use the INI provider boundary"
    VERBATIM)
add_custom_target(verify-product-artifact-roots
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_product_artifact_roots.cmake"
    COMMENT "Verifying product artifact roots"
    VERBATIM)

add_custom_target(build-unit-tests)
add_dependencies(build-unit-tests
    ${PROJECT_UNIT_TEST_TARGETS}
    nxvm-firmware-build)

if(NXVM_PRODUCT_MACHINE_KEY STREQUAL "default")
    add_dependencies(build-nxvm-units nxvm-firmware-build)
    add_custom_target(build-nxvm-integrations DEPENDS
        ${PROJECT_ACTIVE_INTEGRATION_TEST_TARGETS} ${diagnostic_display_tests})
endif()
add_custom_target(build-integration-tests)
add_dependencies(build-integration-tests
    ${PROJECT_ACTIVE_INTEGRATION_TEST_TARGETS} ${diagnostic_display_tests} shared-lib-tests)

if(WIN32)
    add_custom_target(run-unit-tests
        COMMAND "${CMAKE_COMMAND}" "-DCTEST_PATH=${CMAKE_CTEST_COMMAND}"
            "-DTEST_DIRECTORY=${CMAKE_BINARY_DIR}" "-DPARALLEL_JOBS=${PROJECT_UNIT_TEST_JOBS}"
            "-DDEADLINE_SECONDS=${PROJECT_UNIT_TEST_DEADLINE_SECONDS}" -DROUTE=unit
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/run_test_aggregate.cmake"
        COMMENT "Building and executing repository-only unit tests" VERBATIM)
    add_dependencies(run-unit-tests build-unit-tests)
    set(project_integration_deadline "${PROJECT_UNIT_TEST_DEADLINE_SECONDS}")
    add_custom_target(run-integration-tests
        COMMAND "${CMAKE_COMMAND}" "-DCTEST_PATH=${CMAKE_CTEST_COMMAND}"
            "-DTEST_DIRECTORY=${CMAKE_BINARY_DIR}" "-DPARALLEL_JOBS=${PROJECT_INTEGRATION_TEST_JOBS}"
            "-DDEADLINE_SECONDS=${project_integration_deadline}" -DROUTE=integration
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/run_test_aggregate.cmake"
        COMMENT "Building and executing owner-provided integration tests" VERBATIM)
    add_dependencies(run-integration-tests build-integration-tests)
    add_custom_target(verify-unit-aggregate
        COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            "-DTEST_WORK_DIR=${CMAKE_BINARY_DIR}" -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_test_aggregate.cmake"
        COMMENT "Verifying unit aggregate deadline and cleanup" VERBATIM)
else()
    add_custom_target(run-unit-tests COMMAND "${CMAKE_COMMAND}" -E false
        COMMENT "run-unit-tests requires Windows headless-run process-tree cleanup")
    add_custom_target(run-integration-tests COMMAND "${CMAKE_COMMAND}" -E false
        COMMENT "run-integration-tests requires Windows headless-run process-tree cleanup")
endif()
project_configure_strict_cpu_smokes()

add_custom_target(verify-cpu-fixture-lifecycle
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_CPU_FIXTURE_LIFECYCLE_SOURCE_DIR=${CMAKE_SOURCE_DIR}
        -DPROJECT_STRICT_CPU_SMOKE_INVENTORY_FILE=${CMAKE_BINARY_DIR}/strict-cpu-smoke-inventory.txt
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_cpu_fixture_lifecycle.cmake"
    COMMENT "Verifying CPU smoke fixture lifecycle closure"
    VERBATIM)

add_custom_target(verify-fixture-shapes
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_FIXTURE_SHAPES_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_fixture_shapes.cmake"
    COMMENT "Verifying fixture-shape ownership contracts"
    VERBATIM)

add_custom_target(verify-legacy-profile-metadata
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_legacy_profile_metadata.cmake"
    COMMENT "Verifying 8086/80186 profile metadata and LOCK ownership"
    VERBATIM)

if(TARGET run-integration-tests)
    add_dependencies(run-integration-tests ${PROJECT_CURRENT_VM_ARTIFACT_TARGET})
endif()
option(PROJECT_VERIFY_DEPENDENCY_DAG
    "Reject newly introduced mixed-owner CMake targets" ON)

if(PROJECT_VERIFY_DEPENDENCY_DAG)
    function(project_verify_target_source_owners target)
        get_target_property(target_sources ${target} SOURCES)
        get_target_property(target_source_dir ${target} SOURCE_DIR)
        set(owners)
        foreach(source IN LISTS target_sources)
            get_filename_component(source_path "${source}" ABSOLUTE
                BASE_DIR "${target_source_dir}")
            file(RELATIVE_PATH source_relative "${CMAKE_SOURCE_DIR}" "${source_path}")
            if(source_relative MATCHES "^src/(app-default)/([^/]+)/")
                list(APPEND owners "${CMAKE_MATCH_1}/${CMAKE_MATCH_2}")
            endif()
        endforeach()
        list(REMOVE_DUPLICATES owners)
        list(LENGTH owners owner_count)
        if(owner_count GREATER 1)
            message(FATAL_ERROR
                "Dependency DAG violation: target ${target} mixes source owners: ${owners}")
        endif()
    endfunction()

    get_property(PROJECT_ALL_TARGETS DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS PROJECT_ALL_TARGETS)
        project_verify_target_source_owners(${target})
    endforeach()

    add_custom_target(verify-dependency-dag
        COMMAND "${CMAKE_COMMAND}" "-DREPOSITORY_ROOT=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_dependency_dag.cmake"
        COMMENT "Verifying M5 source dependency allowlist"
        VERBATIM)

    add_custom_target(verify-live-machine-authority
        COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_live_machine_authority.cmake"
        COMMENT "Verifying M5 live-machine storage closure"
        VERBATIM)

    add_custom_target(verify-facade-ownership
        COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_facade_ownership.cmake"
        COMMENT "Verifying M5 residual facade ownership baseline"
        VERBATIM)

    add_custom_target(verify-executor-closure
        COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_executor_closure.cmake"
        COMMENT "Verifying M5 single executor closure"
        VERBATIM)

    add_custom_target(verify-public-raw-borrow-closure
        COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_public_raw_borrow_closure.cmake"
        COMMENT "Verifying M5 public raw-borrow closure"
        VERBATIM)

    add_custom_target(verify-session-readiness
        COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_session_readiness.cmake"
        COMMENT "Verifying M5 mutable-state inventory"
        VERBATIM)

    add_custom_target(verify-product-session-manager
        COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_product_session_manager.cmake"
        COMMENT "Verifying M5 product single-session closure"
        VERBATIM)

    add_custom_target(verify-c-facade-headers
        COMMAND "${CMAKE_COMMAND}" "-DPROJECT_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_c_facade_headers.cmake"
        COMMENT "Verifying ISO C header facade ownership"
        VERBATIM)

    add_custom_target(verify-bounded-formatting
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_bounded_formatting.cmake"
        COMMENT "Verifying bounded formatting facade closure"
        VERBATIM)

    add_custom_target(verify-documentation-governance
        COMMAND "${CMAKE_COMMAND}" "-DREPOSITORY_ROOT=${CMAKE_SOURCE_DIR}" -DPRODUCT=nxvm
            -P "${CMAKE_SOURCE_DIR}/tools/shared/verify_documentation_governance.cmake"
        COMMENT "Verifying documentation governance closure"
        VERBATIM)

    add_custom_target(verify-vm-provider-composition
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_vm_provider_composition.cmake"
        COMMENT "Verifying VM provider composition separation"
        VERBATIM)

    add_custom_target(verify-ram-reconfigure-closure
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_ram_reconfigure_closure.cmake"
        COMMENT "Verifying M5 RAM cold-reconfiguration closure"
        VERBATIM)

    include("${CMAKE_SOURCE_DIR}/tools/nxvm/verification_static.cmake")

    add_custom_target(verify-debugger-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_debugger_boundary.cmake"
        COMMENT "Verifying Core debugger interpreter ownership"
        VERBATIM)

    add_custom_target(verify-collaborator-plan-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_collaborator_plan_boundary.cmake"
        COMMENT "Verifying Core-owned machine collaborator and plan endpoints"
        VERBATIM)

    add_custom_target(verify-current-artifact-target
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -DPROJECT_CURRENT_ARTIFACT_GRAPH:FILEPATH=${CMAKE_BINARY_DIR}/selected-composition-targets.txt
            -DPROJECT_CURRENT_APP:STRING=${NXVM_PRODUCT_ARTIFACT_NAME}
            -DPROJECT_CURRENT_PROFILE:STRING=${NXVM_PRODUCT_PROFILE}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_current_artifact_target.cmake"
        COMMENT "Verifying current artifact target truthfulness"
        VERBATIM)

    add_custom_target(verify-firmware-capability
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_firmware_capability.cmake"
        COMMENT "Verifying firmware capability closure"
        VERBATIM)

    add_custom_target(verify-debugger-capability
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_debugger_capability.cmake"
        COMMENT "Verifying debugger capability closure"
        VERBATIM)

    add_custom_target(verify-fdc-state-machine-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_fdc_state_machine_boundary.cmake"
        COMMENT "Verifying VM FDC/FDD state-machine ownership boundary"
        VERBATIM)

    add_custom_target(verify-console-adapter-closure
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_console_adapter_closure.cmake"
        COMMENT "Verifying Console adapter selected-borrow closure"
        VERBATIM)

    add_custom_target(verify-core-vm-pcat-ownership
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_core_vm_pcat_ownership.cmake"
        COMMENT "Verifying Core/VM PC/AT ownership closure"
        VERBATIM)

    add_custom_target(verify-rom-ega-int10-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_rom_ega_int10_boundary.cmake"
        COMMENT "Verifying ROM EGA INT 10h boundary"
        VERBATIM)

    add_custom_target(verify-boot-failure-portal-closure
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_boot_failure_portal_closure.cmake"
        COMMENT "Verifying boot-failure portal retirement"
        VERBATIM)

    add_custom_target(verify-hdc-portal-closure
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_hdc_portal_closure.cmake"
        COMMENT "Verifying HDC portal retirement"
        VERBATIM)

    add_custom_target(verify-cmos-rtc-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_cmos_rtc_boundary.cmake"
        COMMENT "Verifying VM CMOS/RTC deterministic-time boundary"
        VERBATIM)

    add_custom_target(verify-dma-core-cycle-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_dma_core_cycle_boundary.cmake"
        COMMENT "Verifying Core-owned DMA memory and transaction cycle"
        VERBATIM)

    add_custom_target(verify-media-sole-route
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_media_sole_route.cmake"
        COMMENT "Verifying the sole FDD/HDD media route"
        VERBATIM)

    add_custom_target(verify-core-debug-completion-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_core_debug_boundary.cmake"
        COMMENT "Verifying independent Core debug boundary"
        VERBATIM)

    add_custom_target(verify-vm-machine-owner
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_vm_machine_owner.cmake"
        COMMENT "Verifying VM machine executor ownership"
        VERBATIM)
    list(APPEND PROJECT_CURRENT_SPECIALIZED_VERIFIER_TARGETS
        verify-vm-machine-owner)

    add_custom_target(verify-fpu-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_fpu_boundary.cmake"
        COMMENT "Verifying Core-owned FPU boundary"
        VERBATIM)

    add_custom_target(verify-core-cpu-pic-authority
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_core_cpu_pic_authority.cmake"
        COMMENT "Verifying Core-owned CPU/PIC lifecycle authority"
        VERBATIM)

    add_custom_target(verify-core-display-authority
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_core_display_authority.cmake"
        COMMENT "Verifying Core-owned display and port authority"
        VERBATIM)

    add_custom_target(verify-core-dma-rtc-authority
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_core_dma_rtc_authority.cmake"
        COMMENT "Verifying Core-owned DMA and RTC/CMOS/NMI authority"
        VERBATIM)

    add_custom_target(verify-core-controller-authority
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_core_controller_authority.cmake"
        COMMENT "Verifying Core-owned FDC/HDC controller authority"
        VERBATIM)

    add_custom_target(verify-task-transition-construction
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_task_transition_construction.cmake"
        COMMENT "Verifying task-transition construction closure"
        VERBATIM)

    add_custom_target(verify-real-exception-final-construction
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_real_exception_final_construction.cmake"
        COMMENT "Verifying real exception final-delivery construction"
        VERBATIM)

    add_custom_target(verify-instruction-timing-inventory
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_instruction_timing_inventory.cmake"
        COMMENT "Verifying four-profile instruction timing inventory"
        VERBATIM)

    add_custom_target(verify-timing-source-inventory
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_timing_source_inventory.cmake"
        COMMENT "Verifying four-profile timing source inventory"
        VERBATIM)

    add_custom_target(verify-cpu-timing-seam
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_cpu_timing_seam.cmake"
        COMMENT "Verifying single CPU timing selection/publication seam"
        VERBATIM)

    add_custom_target(verify-successful-sentinel-matrix
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_successful_sentinel_matrix.cmake"
        COMMENT "Verifying successful-sentinel matrix"
        VERBATIM)
    add_custom_target(verify-physical-timebase-inventory
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_physical_timebase_inventory.cmake"
        COMMENT "Verifying four-profile physical-timebase inventory"
        VERBATIM)
    add_custom_target(verify-physical-eligibility-boundary
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_physical_eligibility_boundary.cmake"
        COMMENT "Verifying physical-eligibility boundary"
        VERBATIM)
    add_custom_target(verify-residual-form-context-ledger
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_residual_form_context_ledger.cmake"
        COMMENT "Verifying residual form/context ledger"
        VERBATIM)
    add_custom_target(verify-jcc-target-lexeme
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_jcc_target_lexeme.cmake"
        COMMENT "Verifying Jcc target-lexeme boundary"
        VERBATIM)
    add_custom_target(verify-80286-appendix-b-context
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_80286_appendix_b_context.cmake"
        COMMENT "Verifying 80286 Appendix-B context"
        VERBATIM)
    add_custom_target(verify-80286-lsl-architecture-reconciliation
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_80286_lsl_architecture_reconciliation.cmake"
        COMMENT "Verifying 80286 LSL architecture reconciliation"
        VERBATIM)
    add_custom_target(verify-80386-lsl-granularity-capture
        COMMAND "${CMAKE_COMMAND}" -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_80386_lsl_granularity_capture.cmake"
        COMMENT "Verifying 80386 LSL granularity capture"
        VERBATIM)
endif()

set(PROJECT_CURRENT_SPECIALIZED_VERIFIER_CANDIDATES
    verify-test-type-vocabulary
    verify-strict-cpu-smoke-coverage
    verify-cpu-fixture-lifecycle
    verify-fixture-shapes
    verify-strict-declaration-uniqueness
    verify-legacy-profile-metadata
    verify-task-transition-construction
    verify-real-exception-final-construction
    verify-instruction-timing-inventory
    verify-timing-source-inventory
    verify-cpu-timing-seam
    verify-successful-sentinel-matrix
    verify-physical-timebase-inventory
    verify-physical-eligibility-boundary
    verify-residual-form-context-ledger
    verify-jcc-target-lexeme
    verify-80286-appendix-b-context
    verify-80286-lsl-architecture-reconciliation
    verify-80386-lsl-granularity-capture
    verify-documentation-governance
    verify-dependency-dag
    verify-live-machine-authority
    verify-facade-ownership
    verify-executor-closure
    verify-public-raw-borrow-closure
    verify-session-readiness
    verify-product-session-manager
    verify-c-facade-headers
    verify-bounded-formatting
    verify-vm-provider-composition
    verify-ram-reconfigure-closure
    verify-static-source-checks
    verify-debugger-boundary
    verify-collaborator-plan-boundary
    verify-current-artifact-target
    verify-fdc-state-machine-boundary
    verify-console-adapter-closure
    verify-core-vm-pcat-ownership
    verify-boot-failure-portal-closure
    verify-cmos-rtc-boundary
    verify-firmware-capability
    verify-dma-core-cycle-boundary
    verify-media-sole-route
    verify-core-debug-completion-boundary
    verify-vm-machine-owner
    verify-unit-test-registration
    verify-integration-ini-boundary
    verify-product-artifact-roots
    verify-unit-aggregate
    verify-fpu-boundary
    verify-core-cpu-pic-authority
    verify-core-display-authority
    verify-core-dma-rtc-authority
    verify-core-controller-authority)
if(REPOSITORY_TEST_CANDIDATES)
    # Independent test runs validate the complete staged matrix separately.
    list(REMOVE_ITEM PROJECT_CURRENT_SPECIALIZED_VERIFIER_CANDIDATES verify-product-artifact-roots)
endif()
set(PROJECT_CURRENT_SPECIALIZED_VERIFIER_TARGETS)
foreach(target IN LISTS PROJECT_CURRENT_SPECIALIZED_VERIFIER_CANDIDATES)
    if(TARGET ${target})
        list(APPEND PROJECT_CURRENT_SPECIALIZED_VERIFIER_TARGETS ${target})
    endif()
endforeach()
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/current-specialized-verifier-targets.txt"
    CONTENT "$<JOIN:${PROJECT_CURRENT_SPECIALIZED_VERIFIER_TARGETS},\n>\n")
add_custom_target(verify-unit-separation
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
        -DPROJECT_SPECIALIZED_TARGETS_FILE:FILEPATH=${CMAKE_BINARY_DIR}/current-specialized-verifier-targets.txt
        -DPROJECT_GATE_DEPENDENCIES_FILE:FILEPATH=${CMAKE_BINARY_DIR}/unit-dependencies.txt
        -DPROJECT_CTEST_TEST_FILE:FILEPATH=${CMAKE_BINARY_DIR}/CTestTestfile.cmake
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_unit_test_separation.cmake"
    COMMENT "Verifying current smoke and specialized gate separation"
    VERBATIM)
list(APPEND PROJECT_CURRENT_SPECIALIZED_VERIFIER_TARGETS
    verify-unit-separation)
add_custom_target(verify-current-specialized-gates
    COMMENT "Running current specialized verification gates"
    VERBATIM)
add_dependencies(verify-current-specialized-gates
    ${PROJECT_CURRENT_SPECIALIZED_VERIFIER_TARGETS})
get_property(project_unit_test_dependencies TARGET build-unit-tests
    PROPERTY MANUALLY_ADDED_DEPENDENCIES)
get_property(project_current_specialized_dependencies
    TARGET verify-current-specialized-gates
    PROPERTY MANUALLY_ADDED_DEPENDENCIES)
string(REPLACE ";" "\n" project_unit_test_dependencies
    "${project_unit_test_dependencies}")
string(REPLACE ";" "\n" project_current_specialized_dependencies
    "${project_current_specialized_dependencies}")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/unit-dependencies.txt"
    CONTENT "[unit]\n${project_unit_test_dependencies}\n[specialized]\n${project_current_specialized_dependencies}\n")

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(ibmpc-machine-test-runtime-executor-state PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-machine-test-media-direct-readonly PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(app-default-test-nxvm-core-executor-storage PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(x86-core-soft-test-machine-executor-run PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(ibmpc-hardware-test-board-base-machine-cpu-pic-lifecycle PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

# owner-test strict classification promotes only non-strict unit executables whose complete
# direct C source set is project-owned test code. Targets that compile even one
# production source remain outside this cohort for S3 ownership separation.
set(PROJECT_OWNER_TEST_STRICT_TARGETS)
foreach(project_owner_test_target IN LISTS PROJECT_ALL_TEST_TARGETS)
    get_target_property(project_owner_test_options ${project_owner_test_target} COMPILE_OPTIONS)
    set(project_owner_test_already_strict TRUE)
    foreach(project_owner_test_flag IN ITEMS -Wall -Wextra -Wpedantic -Werror)
        list(FIND project_owner_test_options "${project_owner_test_flag}" project_owner_test_flag_index)
        if(project_owner_test_flag_index EQUAL -1)
            set(project_owner_test_already_strict FALSE)
        endif()
    endforeach()
    if(project_owner_test_already_strict)
        continue()
    endif()
    get_target_property(project_owner_test_sources ${project_owner_test_target} SOURCES)
    get_target_property(project_owner_test_source_dir ${project_owner_test_target} SOURCE_DIR)
    set(project_owner_test_has_c_source FALSE)
    set(project_owner_test_all_test_sources TRUE)
    foreach(project_owner_test_source IN LISTS project_owner_test_sources)
        if(IS_ABSOLUTE "${project_owner_test_source}")
            set(project_owner_test_source_path "${project_owner_test_source}")
        else()
            get_filename_component(project_owner_test_source_path
                "${project_owner_test_source}" ABSOLUTE
                BASE_DIR "${project_owner_test_source_dir}")
        endif()
        if(NOT project_owner_test_source_path MATCHES "\\.c$" OR
                NOT EXISTS "${project_owner_test_source_path}")
            continue()
        endif()
        set(project_owner_test_has_c_source TRUE)
        file(RELATIVE_PATH project_owner_test_relative_source
            "${CMAKE_SOURCE_DIR}" "${project_owner_test_source_path}")
        if(NOT project_owner_test_relative_source MATCHES "^test/")
            set(project_owner_test_all_test_sources FALSE)
        endif()
    endforeach()
    if(project_owner_test_has_c_source AND project_owner_test_all_test_sources)
        list(APPEND PROJECT_OWNER_TEST_STRICT_TARGETS ${project_owner_test_target})
    endif()
endforeach()
list(LENGTH PROJECT_OWNER_TEST_STRICT_TARGETS project_owner_test_pure_count)
if(project_owner_test_pure_count EQUAL 0)
    message(FATAL_ERROR
        "owner-test strict classification has no owner-test targets to compile strictly.")
endif()
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    foreach(project_owner_test_target IN LISTS PROJECT_OWNER_TEST_STRICT_TARGETS)
        target_compile_options(${project_owner_test_target} PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endforeach()
endif()
string(REPLACE ";" "\n" project_owner_test_target_contents
    "${PROJECT_OWNER_TEST_STRICT_TARGETS}")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/owner-test-strict-targets.txt"
    CONTENT "${project_owner_test_target_contents}\n")

# safe-production strict classification promotes only production targets whose complete direct source
# surface is independently owned by the target and clean in the S1 audit.
# Their strictness remains target-local and never substitutes for a linked
# production dependency.
set(PROJECT_SAFE_PRODUCTION_STRICT_ENTRIES)
set(PROJECT_SAFE_PRODUCTION_STRICT_TARGETS)
foreach(project_safe_production_entry IN LISTS PROJECT_SAFE_PRODUCTION_STRICT_ENTRIES)
    string(REPLACE "|" ";" project_safe_production_fields "${project_safe_production_entry}")
    list(GET project_safe_production_fields 0 project_safe_production_target)
    list(GET project_safe_production_fields 1 project_safe_production_source)
    get_target_property(project_safe_production_sources ${project_safe_production_target} SOURCES)
    get_target_property(project_safe_production_source_dir ${project_safe_production_target} SOURCE_DIR)
    set(project_safe_production_normalized_sources)
    foreach(project_safe_production_current_source IN LISTS project_safe_production_sources)
        if(IS_ABSOLUTE "${project_safe_production_current_source}")
            set(project_safe_production_absolute_source "${project_safe_production_current_source}")
        else()
            get_filename_component(project_safe_production_absolute_source
                "${project_safe_production_current_source}" ABSOLUTE
                BASE_DIR "${project_safe_production_source_dir}")
        endif()
        file(RELATIVE_PATH project_safe_production_relative_source
            "${CMAKE_SOURCE_DIR}" "${project_safe_production_absolute_source}")
        list(APPEND project_safe_production_normalized_sources
            "${project_safe_production_relative_source}")
    endforeach()
    list(LENGTH project_safe_production_sources project_safe_production_source_count)
    list(FIND project_safe_production_normalized_sources "${project_safe_production_source}"
        project_safe_production_source_index)
    if(NOT project_safe_production_source_count EQUAL 1 OR
            project_safe_production_source_index EQUAL -1)
        message(FATAL_ERROR
            "safe-production strict classification requires ${project_safe_production_target} to compile only ${project_safe_production_source} directly.")
    endif()
    list(APPEND PROJECT_SAFE_PRODUCTION_STRICT_TARGETS
        "${project_safe_production_target}")
endforeach()
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    foreach(project_safe_production_target IN LISTS PROJECT_SAFE_PRODUCTION_STRICT_TARGETS)
        target_compile_options(${project_safe_production_target} PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endforeach()
endif()
string(REPLACE ";" "\n" project_safe_production_entry_contents
    "${PROJECT_SAFE_PRODUCTION_STRICT_ENTRIES}")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/safe-production-strict-entries.txt"
    CONTENT "${project_safe_production_entry_contents}\n")

# The consolidated Product compiles under its package's strict options.
# The direct-command matrix verifies that no formerly deferred entry remains.
set(PROJECT_RESIDUAL_DIRECT_ENTRIES)
string(REPLACE ";" "\n" project_residual_direct_residual_contents
    "${PROJECT_RESIDUAL_DIRECT_ENTRIES}")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/residual-direct-entries.txt"
    CONTENT "${project_residual_direct_residual_contents}\n")

# Direct compilation owns a direct-command matrix for every production library/current
# artifact and every unit executable.  A linked strict library never
# substitutes for the direct compile command of a smoke source.
set(PROJECT_DIRECT_COMPILATION_PRODUCTION_TARGETS
    ibmpc-machine-backend
    ibmpc-product
    ibmpc-hardware-board-base
    x86-core-soft
    x86-core-soft-cpu
    emulator-machine
    x86-debug-xasm32
    x86-debug-product
    app-${NXVM_APP_NAME}-machine
    ibmpc-machine-media
    emulator-session
    app-${NXVM_APP_NAME}-binding
    app-${NXVM_APP_NAME}-entry
    ibmpc-machine-backend-exact
    ibmpc-machine
    x86-core-base)
foreach(product_dependency IN ITEMS app-default-service x86-core-whp)
    if(TARGET ${product_dependency})
        list(APPEND PROJECT_DIRECT_COMPILATION_PRODUCTION_TARGETS ${product_dependency})
    endif()
endforeach()
set(PROJECT_DIRECT_COMPILATION_TARGETS
    ${PROJECT_DIRECT_COMPILATION_PRODUCTION_TARGETS}
    ${PROJECT_ALL_TEST_TARGETS})
list(REMOVE_DUPLICATES PROJECT_DIRECT_COMPILATION_TARGETS)

set(PROJECT_DIRECT_COMPILATION_MATRIX)
set(PROJECT_STRICT_DIRECT_TARGETS)
foreach(project_direct_compilation_target IN LISTS PROJECT_DIRECT_COMPILATION_TARGETS)
    if(NOT TARGET ${project_direct_compilation_target})
        message(FATAL_ERROR "Direct-compilation target is missing: ${project_direct_compilation_target}")
    endif()
    get_target_property(project_direct_compilation_alias ${project_direct_compilation_target} ALIASED_TARGET)
    if(project_direct_compilation_alias)
        set(project_direct_compilation_target ${project_direct_compilation_alias})
    endif()
    get_target_property(project_direct_compilation_target_sources ${project_direct_compilation_target} SOURCES)
    get_target_property(project_direct_compilation_target_source_dir ${project_direct_compilation_target} SOURCE_DIR)
    get_target_property(project_direct_compilation_target_options ${project_direct_compilation_target} COMPILE_OPTIONS)
    set(project_direct_compilation_target_strict TRUE)
    foreach(project_direct_compilation_required_flag IN ITEMS -Wall -Wextra -Wpedantic -Werror)
        list(FIND project_direct_compilation_target_options "${project_direct_compilation_required_flag}"
            project_direct_compilation_flag_index)
        if(project_direct_compilation_flag_index EQUAL -1)
            set(project_direct_compilation_target_strict FALSE)
        endif()
    endforeach()
    foreach(project_direct_compilation_source IN LISTS project_direct_compilation_target_sources)
        if(IS_ABSOLUTE "${project_direct_compilation_source}")
            set(project_direct_compilation_source_path "${project_direct_compilation_source}")
        else()
            get_filename_component(project_direct_compilation_source_path
                "${project_direct_compilation_source}" ABSOLUTE
                BASE_DIR "${project_direct_compilation_target_source_dir}")
        endif()
        get_source_file_property(project_direct_compilation_source_generated
            "${project_direct_compilation_source_path}"
            DIRECTORY "${project_direct_compilation_target_source_dir}" GENERATED)
        if(NOT project_direct_compilation_source_path MATCHES "\\.c$" OR
                (NOT EXISTS "${project_direct_compilation_source_path}" AND
                NOT project_direct_compilation_source_generated))
            continue()
        endif()
        file(RELATIVE_PATH project_direct_compilation_source
            "${CMAKE_SOURCE_DIR}" "${project_direct_compilation_source_path}")
        get_source_file_property(project_direct_compilation_source_options
            "${project_direct_compilation_source_path}" DIRECTORY "${project_direct_compilation_target_source_dir}"
            COMPILE_OPTIONS)
        set(project_direct_compilation_compile_options ${project_direct_compilation_target_options}
            ${project_direct_compilation_source_options})
        set(project_direct_compilation_source_strict TRUE)
        foreach(project_direct_compilation_required_flag IN ITEMS -Wall -Wextra -Wpedantic -Werror)
            list(FIND project_direct_compilation_compile_options "${project_direct_compilation_required_flag}"
                project_direct_compilation_flag_index)
            if(project_direct_compilation_flag_index EQUAL -1)
                set(project_direct_compilation_source_strict FALSE)
            endif()
        endforeach()
        if(project_direct_compilation_source_strict)
            set(project_direct_compilation_status retained-strict)
            set(project_direct_compilation_reason target-and-source-strict-options)
        elseif(project_direct_compilation_source MATCHES "^src/")
            set(project_direct_compilation_status deferred)
            set(project_direct_compilation_reason inherited-or-mixed-production-warning-admission)
        else()
            set(project_direct_compilation_status deferred)
            set(project_direct_compilation_reason owner-test-warning-remediation-admission)
        endif()
        list(APPEND PROJECT_DIRECT_COMPILATION_MATRIX
            "${project_direct_compilation_target}|${project_direct_compilation_source}|${project_direct_compilation_status}|${project_direct_compilation_reason}")
    endforeach()
    if(project_direct_compilation_target_strict)
        list(APPEND PROJECT_STRICT_DIRECT_TARGETS ${project_direct_compilation_target})
    endif()
endforeach()

# Target-local strict declarations must be unique. Repeating one option produces
# the same compiler command twice and hides a configuration construction error.
get_property(project_strict_declaration_configured_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
set(PROJECT_STRICT_DECLARATION_MATRIX)
foreach(project_strict_declaration_target IN LISTS project_strict_declaration_configured_targets)
    get_target_property(project_strict_declaration_options ${project_strict_declaration_target} COMPILE_OPTIONS)
    foreach(project_strict_declaration_option IN ITEMS -Wall -Wextra -Wpedantic -Werror)
        set(project_strict_declaration_option_count 0)
        foreach(project_strict_declaration_current_option IN LISTS project_strict_declaration_options)
            if(project_strict_declaration_current_option STREQUAL project_strict_declaration_option)
                list(APPEND PROJECT_STRICT_DECLARATION_MATRIX
                    "${project_strict_declaration_target}|${project_strict_declaration_option}")
                math(EXPR project_strict_declaration_option_count
                    "${project_strict_declaration_option_count} + 1")
            endif()
        endforeach()
        if(project_strict_declaration_option_count GREATER 1)
            message(FATAL_ERROR
                "Duplicate target-local strict option ${project_strict_declaration_option} on ${project_strict_declaration_target}")
        endif()
    endforeach()
endforeach()
string(REPLACE ";" "\n" project_strict_declaration_contents
    "${PROJECT_STRICT_DECLARATION_MATRIX}")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/strict-declaration-matrix.txt"
    CONTENT "${project_strict_declaration_contents}\n")
add_custom_target(verify-strict-declaration-uniqueness
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_STRICT_DECLARATION_MATRIX:FILEPATH=${CMAKE_BINARY_DIR}/strict-declaration-matrix.txt
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_strict_declaration_uniqueness.cmake"
    COMMENT "Verifying strict declaration uniqueness"
    VERBATIM)
list(LENGTH PROJECT_DIRECT_COMPILATION_MATRIX project_direct_compilation_matrix_count)
if(project_direct_compilation_matrix_count EQUAL 0)
    message(FATAL_ERROR "Direct-compilation matrix is empty.")
endif()
string(REPLACE ";" "\n" project_direct_compilation_matrix_contents
    "${PROJECT_DIRECT_COMPILATION_MATRIX}")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/direct-compilation-matrix.txt"
    CONTENT "${project_direct_compilation_matrix_contents}\n")

if(CMAKE_GENERATOR MATCHES "Ninja")
    set(matrix_dependencies ${PROJECT_STRICT_DIRECT_TARGETS})
    if(REPOSITORY_QUALIFICATION_DIR)
        # Complete the strict graph before freezing product hashes. The later
        # command audit reads Ninja metadata and must never relink a receiver.
        add_custom_target(build-strict-matrix DEPENDS ${matrix_dependencies})
        add_dependencies(build-integration-tests build-strict-matrix)
        set(matrix_dependencies)
    endif()
    add_custom_target(verify-direct-compilation-matrix
        COMMAND "${CMAKE_COMMAND}"
            -DPROJECT_DIRECT_COMPILATION_MATRIX_FILE:FILEPATH=${CMAKE_BINARY_DIR}/direct-compilation-matrix.txt
            -DPROJECT_DIRECT_COMPILATION_NINJA:FILEPATH=${CMAKE_MAKE_PROGRAM}
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_direct_compilation_matrix.cmake"
        DEPENDS ${matrix_dependencies}
        COMMENT "Verifying direct strict-compilation matrix"
        VERBATIM)
    add_dependencies(verify-current-specialized-gates
        verify-direct-compilation-matrix)
endif()

# Deferred direct ownership consumes only Direct compilation's deferred direct commands. It makes the ownership
# boundary explicit before a later S can promote any target to strict GCC
# compilation; a linked strict library is never an ownership classification.
set(PROJECT_DEFERRED_DIRECT_OWNERSHIP_MATRIX)
foreach(project_direct_compilation_entry IN LISTS PROJECT_DIRECT_COMPILATION_MATRIX)
    string(REPLACE "|" ";" project_deferred_direct_fields "${project_direct_compilation_entry}")
    list(GET project_deferred_direct_fields 0 project_deferred_direct_target)
    list(GET project_deferred_direct_fields 1 project_deferred_direct_source)
    list(GET project_deferred_direct_fields 2 project_deferred_direct_status)
    list(FIND PROJECT_OWNER_TEST_STRICT_TARGETS
        "${project_deferred_direct_target}" project_owner_test_target_index)
    list(FIND PROJECT_SAFE_PRODUCTION_STRICT_TARGETS
        "${project_deferred_direct_target}" project_safe_production_target_index)
    if(project_deferred_direct_status STREQUAL "retained-strict" AND
            NOT project_owner_test_target_index EQUAL -1 AND
            project_deferred_direct_source MATCHES "^test/")
        set(project_deferred_direct_class project-owned-owner-test)
        set(project_deferred_direct_mechanism owner-test-strict-cohort)
    elseif(project_deferred_direct_status STREQUAL "retained-strict" AND
            NOT project_safe_production_target_index EQUAL -1)
        set(project_deferred_direct_class safely-separable-production)
        set(project_deferred_direct_mechanism safe-production-strict-cohort)
    elseif(NOT project_deferred_direct_status STREQUAL "deferred")
        continue()
    elseif(project_deferred_direct_source MATCHES "^test/")
        set(project_deferred_direct_class project-owned-owner-test)
        set(project_deferred_direct_mechanism owner-test-strict-cohort)
    elseif(project_deferred_direct_target MATCHES "^(app-[a-z0-9]+|ibmpc-(hardware|machine|machine-backend)|x86-core-(soft|base|whp))-test-" OR
           project_deferred_direct_target MATCHES "-smoke$")
        set(project_deferred_direct_class embedded-production-test)
        set(project_deferred_direct_mechanism production-owner-warning-remediation)
    else()
        set(project_deferred_direct_class mixed-or-inherited-production)
        set(project_deferred_direct_mechanism ownership-separation-and-warning-remediation)
    endif()
    list(APPEND PROJECT_DEFERRED_DIRECT_OWNERSHIP_MATRIX
        "${project_deferred_direct_target}|${project_deferred_direct_source}|${project_deferred_direct_class}|${project_deferred_direct_mechanism}")
endforeach()
string(REPLACE ";" "\n" project_deferred_direct_ownership_contents
    "${PROJECT_DEFERRED_DIRECT_OWNERSHIP_MATRIX}")
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/deferred-direct-ownership-matrix.txt"
    CONTENT "${project_deferred_direct_ownership_contents}\n")
file(WRITE "${CMAKE_BINARY_DIR}/invalid-deferred-direct-ownership-matrix.txt"
    "duplicate|test/duplicate.c|project-owned-owner-test|owner-test-strict-cohort\n"
    "duplicate|test/duplicate.c|project-owned-owner-test|owner-test-strict-cohort\n")
add_custom_target(verify-deferred-direct-ownership
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_DIRECT_COMPILATION_MATRIX_FILE:FILEPATH=${CMAKE_BINARY_DIR}/direct-compilation-matrix.txt
        -DPROJECT_DEFERRED_DIRECT_OWNERSHIP_MATRIX_FILE:FILEPATH=${CMAKE_BINARY_DIR}/deferred-direct-ownership-matrix.txt
        -DPROJECT_OWNER_TEST_STRICT_TARGETS_FILE:FILEPATH=${CMAKE_BINARY_DIR}/owner-test-strict-targets.txt
        -DPROJECT_SAFE_PRODUCTION_STRICT_ENTRIES_FILE:FILEPATH=${CMAKE_BINARY_DIR}/safe-production-strict-entries.txt
        -DPROJECT_RESIDUAL_DIRECT_ENTRIES_FILE:FILEPATH=${CMAKE_BINARY_DIR}/residual-direct-entries.txt
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_deferred_direct_ownership.cmake"
    COMMENT "Verifying Deferred direct-compilation ownership"
    VERBATIM)
add_custom_target(verify-deferred-direct-ownership-selftest
    COMMAND "${CMAKE_COMMAND}"
        -DPROJECT_DEFERRED_DIRECT_OWNERSHIP_VERIFIER:FILEPATH=${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_deferred_direct_ownership.cmake
        -DPROJECT_DIRECT_COMPILATION_MATRIX_FILE:FILEPATH=${CMAKE_BINARY_DIR}/direct-compilation-matrix.txt
        -DPROJECT_OWNER_TEST_STRICT_TARGETS_FILE:FILEPATH=${CMAKE_BINARY_DIR}/owner-test-strict-targets.txt
        -DPROJECT_SAFE_PRODUCTION_STRICT_ENTRIES_FILE:FILEPATH=${CMAKE_BINARY_DIR}/safe-production-strict-entries.txt
        -DPROJECT_RESIDUAL_DIRECT_ENTRIES_FILE:FILEPATH=${CMAKE_BINARY_DIR}/residual-direct-entries.txt
        -DPROJECT_INVALID_DEFERRED_DIRECT_OWNERSHIP_MATRIX_FILE:FILEPATH=${CMAKE_BINARY_DIR}/invalid-deferred-direct-ownership-matrix.txt
        -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/verify_deferred_direct_ownership_selftest.cmake"
    COMMENT "Self-testing Deferred direct-compilation ownership verification"
    VERBATIM)
if(CMAKE_GENERATOR MATCHES "Ninja")
    add_custom_target(audit-deferred-direct-warnings
        COMMAND "${CMAKE_COMMAND}"
            -DPROJECT_DEFERRED_DIRECT_OWNERSHIP_MATRIX_FILE:FILEPATH=${CMAKE_BINARY_DIR}/deferred-direct-ownership-matrix.txt
            -DPROJECT_DIRECT_COMPILATION_NINJA:FILEPATH=${CMAKE_MAKE_PROGRAM}
            -DPROJECT_DIRECT_COMPILATION_SOURCE_DIR:PATH=${CMAKE_SOURCE_DIR}
            -DPROJECT_DEFERRED_DIRECT_WARNING_BASELINE_FILE:FILEPATH=${CMAKE_BINARY_DIR}/deferred-direct-warning-baseline.txt
            -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/audit_deferred_direct_warnings.cmake"
        COMMENT "Auditing Deferred direct-compilation warnings"
        VERBATIM)
endif()
add_dependencies(verify-current-specialized-gates
    verify-deferred-direct-ownership
    verify-deferred-direct-ownership-selftest)


test_fixture_object(pc-fixture-support
    test/ibmpc-hardware/board-base/support/composition_fixture.c
    app-default-test-nxvm-pcat-topology)
test_fixture_object(pc-fixture-kbc
    test/ibmpc-hardware/board-base/support/kbc_state_fixture.c
    app-default-test-nxvm-pcat-topology)
test_fixture_object(pc-fixture-at-state
    test/ibmpc-hardware/board-at/support/state_fixture.c
    app-default-test-nxvm-pcat-topology)

test_fixture_object(pc-fixture-cmos
    test/ibmpc-hardware/board-base/support/cmos_fixture.c
    app-default-test-nxvm-cmos-rtc-port)
test_fixture_object(pc-fixture-controller
    test/ibmpc-hardware/board-base/support/controller_fixture.c
    app-default-test-integration-hdd-nxvm-hdc-hdd-boot)
test_fixture_object(pc-fixture-board-video
    test/ibmpc-hardware/board-base/support/video_topology_fixture.c
    app-5170-test-machine-video-topology)
