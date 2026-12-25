add_compile_options(${MYNES_TEST_ASSERTIONS})

add_library(app-mynes-test-core-machine-fixture STATIC machine_fixture.c)
target_link_libraries(app-mynes-test-core-machine-fixture PRIVATE app-mynes-core-hardware)

add_executable(app-mynes-test-core-machine machine_smoke.c)
target_link_libraries(app-mynes-test-core-machine PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.machine-smoke COMMAND app-mynes-test-core-machine)

add_executable(app-mynes-test-core-opcode-profile opcode_profile.c)
target_link_libraries(app-mynes-test-core-opcode-profile PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.opcode-profile COMMAND app-mynes-test-core-opcode-profile)

add_executable(app-mynes-test-core-addressing addressing_smoke.c)
target_link_libraries(app-mynes-test-core-addressing PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.addressing-smoke COMMAND app-mynes-test-core-addressing)

add_executable(app-mynes-test-core-alu alu_smoke.c)
target_link_libraries(app-mynes-test-core-alu PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.alu-smoke COMMAND app-mynes-test-core-alu)

add_executable(app-mynes-test-core-rmw rmw_smoke.c)
target_link_libraries(app-mynes-test-core-rmw PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.rmw-smoke COMMAND app-mynes-test-core-rmw)

add_executable(app-mynes-test-core-control control_smoke.c)
target_link_libraries(app-mynes-test-core-control PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.control-smoke COMMAND app-mynes-test-core-control)

add_executable(app-mynes-test-core-decode-ledger decode_ledger_smoke.c)
target_link_libraries(app-mynes-test-core-decode-ledger PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.decode-ledger-smoke COMMAND app-mynes-test-core-decode-ledger)

add_executable(app-mynes-test-core-cycle-ledger cycle_ledger_smoke.c)
target_link_libraries(app-mynes-test-core-cycle-ledger PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.cycle-ledger-smoke COMMAND app-mynes-test-core-cycle-ledger)

add_executable(app-mynes-test-core-alu-exhaustive alu_exhaustive_smoke.c)
target_link_libraries(app-mynes-test-core-alu-exhaustive PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.alu-exhaustive-smoke COMMAND app-mynes-test-core-alu-exhaustive)

add_executable(app-mynes-test-core-interrupt interrupt_smoke.c)
target_link_libraries(app-mynes-test-core-interrupt PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.interrupt-smoke COMMAND app-mynes-test-core-interrupt)

add_executable(app-mynes-test-core-reset reset_smoke.c)
target_link_libraries(app-mynes-test-core-reset PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.reset-smoke COMMAND app-mynes-test-core-reset)

add_executable(app-mynes-test-core-branch branch_smoke.c)
target_link_libraries(app-mynes-test-core-branch PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.branch-smoke COMMAND app-mynes-test-core-branch)

add_executable(app-mynes-test-core-stack-control stack_control_smoke.c)
target_link_libraries(app-mynes-test-core-stack-control PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.stack-control-smoke COMMAND app-mynes-test-core-stack-control)

add_executable(app-mynes-test-core-bus bus_smoke.c)
target_link_libraries(app-mynes-test-core-bus PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.bus-smoke COMMAND app-mynes-test-core-bus)

add_executable(app-mynes-test-core-apu apu_smoke.c)
target_link_libraries(app-mynes-test-core-apu PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.apu-smoke COMMAND app-mynes-test-core-apu)

add_executable(app-mynes-test-core-shift-semantics shift_semantics_smoke.c)
target_link_libraries(app-mynes-test-core-shift-semantics PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.shift-semantics-smoke COMMAND app-mynes-test-core-shift-semantics)

add_executable(app-mynes-test-core-logic-compare logic_compare_smoke.c)
target_link_libraries(app-mynes-test-core-logic-compare PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.logic-compare-smoke COMMAND app-mynes-test-core-logic-compare)

add_executable(app-mynes-test-core-register-semantics register_semantics_smoke.c)
target_link_libraries(app-mynes-test-core-register-semantics PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.register-semantics-smoke COMMAND app-mynes-test-core-register-semantics)

add_executable(app-mynes-test-core-store-addressing store_addressing_smoke.c)
target_link_libraries(app-mynes-test-core-store-addressing PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.store-addressing-smoke COMMAND app-mynes-test-core-store-addressing)

add_executable(app-mynes-test-core-memory-increment-semantics memory_increment_semantics_smoke.c)
target_link_libraries(app-mynes-test-core-memory-increment-semantics PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.memory-increment-semantics-smoke COMMAND app-mynes-test-core-memory-increment-semantics)

add_executable(app-mynes-test-core-load-semantics load_semantics_smoke.c)
target_link_libraries(app-mynes-test-core-load-semantics PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.load-semantics-smoke COMMAND app-mynes-test-core-load-semantics)

add_executable(app-mynes-test-core-status-instruction status_instruction_smoke.c)
target_link_libraries(app-mynes-test-core-status-instruction PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.status-instruction-smoke COMMAND app-mynes-test-core-status-instruction)

add_executable(app-mynes-test-core-indirect-wrap indirect_wrap_smoke.c)
target_link_libraries(app-mynes-test-core-indirect-wrap PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.indirect-wrap-smoke COMMAND app-mynes-test-core-indirect-wrap)

add_executable(app-mynes-test-core-run-step-equivalence run_step_equivalence_smoke.c)
target_link_libraries(app-mynes-test-core-run-step-equivalence PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.run-step-equivalence-smoke COMMAND app-mynes-test-core-run-step-equivalence)

add_executable(app-mynes-test-core-cartridge-contract cartridge_contract_smoke.c)
target_link_libraries(app-mynes-test-core-cartridge-contract PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.cartridge-contract-smoke COMMAND app-mynes-test-core-cartridge-contract)

add_executable(app-mynes-test-core-mapper1 mapper1_smoke.c)
target_link_libraries(app-mynes-test-core-mapper1 PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.mapper1-smoke COMMAND app-mynes-test-core-mapper1)

add_executable(app-mynes-test-core-mapper2 mapper2_smoke.c)
target_link_libraries(app-mynes-test-core-mapper2 PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.mapper2-smoke COMMAND app-mynes-test-core-mapper2)

add_executable(app-mynes-test-core-mapper3 mapper3_smoke.c)
target_link_libraries(app-mynes-test-core-mapper3 PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.mapper3-smoke COMMAND app-mynes-test-core-mapper3)

add_executable(app-mynes-test-core-mapper4 mapper4_smoke.c)
target_link_libraries(app-mynes-test-core-mapper4 PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.mapper4-smoke COMMAND app-mynes-test-core-mapper4)

add_executable(app-mynes-test-core-ppu ppu_smoke.c)
target_link_libraries(app-mynes-test-core-ppu PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.ppu-smoke COMMAND app-mynes-test-core-ppu)

add_executable(app-mynes-test-core-dma dma_smoke.c)
target_link_libraries(app-mynes-test-core-dma PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.dma-smoke COMMAND app-mynes-test-core-dma)

add_executable(app-mynes-test-core-controller controller_smoke.c)
target_link_libraries(app-mynes-test-core-controller PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.controller-smoke COMMAND app-mynes-test-core-controller)

add_executable(app-mynes-test-core-snapshot snapshot_smoke.c)
target_link_libraries(app-mynes-test-core-snapshot PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.snapshot-smoke COMMAND app-mynes-test-core-snapshot)
add_test(NAME mynes.core.snapshot-fields
    COMMAND ${CMAKE_COMMAND} -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/verify_snapshot_fields.cmake)

add_executable(app-mynes-test-core-mapper-mapping mapper_mapping_smoke.c)
target_link_libraries(app-mynes-test-core-mapper-mapping PRIVATE app-mynes-core-hardware)
app_mynes_enable_strict_warnings(app-mynes-test-core-mapper-mapping)
add_test(NAME mynes.core.mapper-mapping-smoke COMMAND app-mynes-test-core-mapper-mapping)

get_property(MYNES_CORE_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_CORE_UNIT_TESTS} PROPERTIES LABELS "unit;app-mynes")
