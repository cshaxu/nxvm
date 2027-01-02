add_compile_options(${MYNES_TEST_ASSERTIONS})

add_library(app-nes-test-core-machine-fixture STATIC machine_fixture.c)
target_link_libraries(app-nes-test-core-machine-fixture PRIVATE app-nes-core-hardware)

add_executable(app-nes-test-core-machine machine_smoke.c)
target_link_libraries(app-nes-test-core-machine PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.machine-smoke COMMAND app-nes-test-core-machine)

add_executable(app-nes-test-core-opcode-profile opcode_profile.c)
target_link_libraries(app-nes-test-core-opcode-profile PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.opcode-profile COMMAND app-nes-test-core-opcode-profile)

add_executable(app-nes-test-core-addressing addressing_smoke.c)
target_link_libraries(app-nes-test-core-addressing PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.addressing-smoke COMMAND app-nes-test-core-addressing)

add_executable(app-nes-test-core-alu alu_smoke.c)
target_link_libraries(app-nes-test-core-alu PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.alu-smoke COMMAND app-nes-test-core-alu)

add_executable(app-nes-test-core-rmw rmw_smoke.c)
target_link_libraries(app-nes-test-core-rmw PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.rmw-smoke COMMAND app-nes-test-core-rmw)

add_executable(app-nes-test-core-control control_smoke.c)
target_link_libraries(app-nes-test-core-control PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.control-smoke COMMAND app-nes-test-core-control)

add_executable(app-nes-test-core-decode-ledger decode_ledger_smoke.c)
target_link_libraries(app-nes-test-core-decode-ledger PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.decode-ledger-smoke COMMAND app-nes-test-core-decode-ledger)

add_executable(app-nes-test-core-cycle-ledger cycle_ledger_smoke.c)
target_link_libraries(app-nes-test-core-cycle-ledger PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.cycle-ledger-smoke COMMAND app-nes-test-core-cycle-ledger)

add_executable(app-nes-test-core-alu-exhaustive alu_exhaustive_smoke.c)
target_link_libraries(app-nes-test-core-alu-exhaustive PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.alu-exhaustive-smoke COMMAND app-nes-test-core-alu-exhaustive)

add_executable(app-nes-test-core-interrupt interrupt_smoke.c)
target_link_libraries(app-nes-test-core-interrupt PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.interrupt-smoke COMMAND app-nes-test-core-interrupt)

add_executable(app-nes-test-core-reset reset_smoke.c)
target_link_libraries(app-nes-test-core-reset PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.reset-smoke COMMAND app-nes-test-core-reset)

add_executable(app-nes-test-core-branch branch_smoke.c)
target_link_libraries(app-nes-test-core-branch PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.branch-smoke COMMAND app-nes-test-core-branch)

add_executable(app-nes-test-core-stack-control stack_control_smoke.c)
target_link_libraries(app-nes-test-core-stack-control PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.stack-control-smoke COMMAND app-nes-test-core-stack-control)

add_executable(app-nes-test-core-bus bus_smoke.c)
target_link_libraries(app-nes-test-core-bus PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.bus-smoke COMMAND app-nes-test-core-bus)

add_executable(app-nes-test-core-apu apu_smoke.c)
target_link_libraries(app-nes-test-core-apu PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.apu-smoke COMMAND app-nes-test-core-apu)

add_executable(app-nes-test-core-shift-semantics shift_semantics_smoke.c)
target_link_libraries(app-nes-test-core-shift-semantics PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.shift-semantics-smoke COMMAND app-nes-test-core-shift-semantics)

add_executable(app-nes-test-core-logic-compare logic_compare_smoke.c)
target_link_libraries(app-nes-test-core-logic-compare PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.logic-compare-smoke COMMAND app-nes-test-core-logic-compare)

add_executable(app-nes-test-core-register-semantics register_semantics_smoke.c)
target_link_libraries(app-nes-test-core-register-semantics PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.register-semantics-smoke COMMAND app-nes-test-core-register-semantics)

add_executable(app-nes-test-core-store-addressing store_addressing_smoke.c)
target_link_libraries(app-nes-test-core-store-addressing PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.store-addressing-smoke COMMAND app-nes-test-core-store-addressing)

add_executable(app-nes-test-core-memory-increment-semantics memory_increment_semantics_smoke.c)
target_link_libraries(app-nes-test-core-memory-increment-semantics PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.memory-increment-semantics-smoke COMMAND app-nes-test-core-memory-increment-semantics)

add_executable(app-nes-test-core-load-semantics load_semantics_smoke.c)
target_link_libraries(app-nes-test-core-load-semantics PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.load-semantics-smoke COMMAND app-nes-test-core-load-semantics)

add_executable(app-nes-test-core-status-instruction status_instruction_smoke.c)
target_link_libraries(app-nes-test-core-status-instruction PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.status-instruction-smoke COMMAND app-nes-test-core-status-instruction)

add_executable(app-nes-test-core-indirect-wrap indirect_wrap_smoke.c)
target_link_libraries(app-nes-test-core-indirect-wrap PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.indirect-wrap-smoke COMMAND app-nes-test-core-indirect-wrap)

add_executable(app-nes-test-core-run-step-equivalence run_step_equivalence_smoke.c)
target_link_libraries(app-nes-test-core-run-step-equivalence PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.run-step-equivalence-smoke COMMAND app-nes-test-core-run-step-equivalence)

add_executable(app-nes-test-core-cartridge-contract cartridge_contract_smoke.c)
target_link_libraries(app-nes-test-core-cartridge-contract PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.cartridge-contract-smoke COMMAND app-nes-test-core-cartridge-contract)

add_executable(app-nes-test-core-mapper1 mapper1_smoke.c)
target_link_libraries(app-nes-test-core-mapper1 PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.mapper1-smoke COMMAND app-nes-test-core-mapper1)

add_executable(app-nes-test-core-mapper2 mapper2_smoke.c)
target_link_libraries(app-nes-test-core-mapper2 PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.mapper2-smoke COMMAND app-nes-test-core-mapper2)

add_executable(app-nes-test-core-mapper3 mapper3_smoke.c)
target_link_libraries(app-nes-test-core-mapper3 PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.mapper3-smoke COMMAND app-nes-test-core-mapper3)

add_executable(app-nes-test-core-mapper4 mapper4_smoke.c)
target_link_libraries(app-nes-test-core-mapper4 PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.mapper4-smoke COMMAND app-nes-test-core-mapper4)

add_executable(app-nes-test-core-ppu ppu_smoke.c)
target_link_libraries(app-nes-test-core-ppu PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.ppu-smoke COMMAND app-nes-test-core-ppu)

add_executable(app-nes-test-core-dma dma_smoke.c)
target_link_libraries(app-nes-test-core-dma PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.dma-smoke COMMAND app-nes-test-core-dma)

add_executable(app-nes-test-core-controller controller_smoke.c)
target_link_libraries(app-nes-test-core-controller PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.controller-smoke COMMAND app-nes-test-core-controller)

add_executable(app-nes-test-core-snapshot snapshot_smoke.c)
target_link_libraries(app-nes-test-core-snapshot PRIVATE app-nes-core-hardware)
add_test(NAME mynes.core.snapshot-smoke COMMAND app-nes-test-core-snapshot)
add_test(NAME mynes.core.snapshot-fields
    COMMAND ${CMAKE_COMMAND} -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/verify_snapshot_fields.cmake)

add_executable(app-nes-test-core-mapper-mapping mapper_mapping_smoke.c)
target_link_libraries(app-nes-test-core-mapper-mapping PRIVATE app-nes-core-hardware)
app_nes_enable_strict_warnings(app-nes-test-core-mapper-mapping)
add_test(NAME mynes.core.mapper-mapping-smoke COMMAND app-nes-test-core-mapper-mapping)

get_property(unit_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(target IN LISTS unit_targets)
    get_target_property(kind ${target} TYPE)
    if(kind STREQUAL "EXECUTABLE")
        lib_test_disk_policy(${target})
    endif()
endforeach()
get_property(MYNES_CORE_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_CORE_UNIT_TESTS} PROPERTIES LABELS "unit;app-nes")
