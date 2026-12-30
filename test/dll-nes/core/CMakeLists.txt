add_compile_options(${MYNES_TEST_ASSERTIONS})

add_library(dll-nes-test-core-machine-fixture STATIC machine_fixture.c)
target_link_libraries(dll-nes-test-core-machine-fixture PRIVATE dll-nes-core-hardware)

add_executable(dll-nes-test-core-machine machine_smoke.c)
target_link_libraries(dll-nes-test-core-machine PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.machine-smoke COMMAND dll-nes-test-core-machine)

add_executable(dll-nes-test-core-opcode-profile opcode_profile.c)
target_link_libraries(dll-nes-test-core-opcode-profile PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.opcode-profile COMMAND dll-nes-test-core-opcode-profile)

add_executable(dll-nes-test-core-addressing addressing_smoke.c)
target_link_libraries(dll-nes-test-core-addressing PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.addressing-smoke COMMAND dll-nes-test-core-addressing)

add_executable(dll-nes-test-core-alu alu_smoke.c)
target_link_libraries(dll-nes-test-core-alu PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.alu-smoke COMMAND dll-nes-test-core-alu)

add_executable(dll-nes-test-core-rmw rmw_smoke.c)
target_link_libraries(dll-nes-test-core-rmw PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.rmw-smoke COMMAND dll-nes-test-core-rmw)

add_executable(dll-nes-test-core-control control_smoke.c)
target_link_libraries(dll-nes-test-core-control PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.control-smoke COMMAND dll-nes-test-core-control)

add_executable(dll-nes-test-core-decode-ledger decode_ledger_smoke.c)
target_link_libraries(dll-nes-test-core-decode-ledger PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.decode-ledger-smoke COMMAND dll-nes-test-core-decode-ledger)

add_executable(dll-nes-test-core-cycle-ledger cycle_ledger_smoke.c)
target_link_libraries(dll-nes-test-core-cycle-ledger PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.cycle-ledger-smoke COMMAND dll-nes-test-core-cycle-ledger)

add_executable(dll-nes-test-core-alu-exhaustive alu_exhaustive_smoke.c)
target_link_libraries(dll-nes-test-core-alu-exhaustive PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.alu-exhaustive-smoke COMMAND dll-nes-test-core-alu-exhaustive)

add_executable(dll-nes-test-core-interrupt interrupt_smoke.c)
target_link_libraries(dll-nes-test-core-interrupt PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.interrupt-smoke COMMAND dll-nes-test-core-interrupt)

add_executable(dll-nes-test-core-reset reset_smoke.c)
target_link_libraries(dll-nes-test-core-reset PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.reset-smoke COMMAND dll-nes-test-core-reset)

add_executable(dll-nes-test-core-branch branch_smoke.c)
target_link_libraries(dll-nes-test-core-branch PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.branch-smoke COMMAND dll-nes-test-core-branch)

add_executable(dll-nes-test-core-stack-control stack_control_smoke.c)
target_link_libraries(dll-nes-test-core-stack-control PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.stack-control-smoke COMMAND dll-nes-test-core-stack-control)

add_executable(dll-nes-test-core-bus bus_smoke.c)
target_link_libraries(dll-nes-test-core-bus PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.bus-smoke COMMAND dll-nes-test-core-bus)

add_executable(dll-nes-test-core-apu apu_smoke.c)
target_link_libraries(dll-nes-test-core-apu PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.apu-smoke COMMAND dll-nes-test-core-apu)

add_executable(dll-nes-test-core-shift-semantics shift_semantics_smoke.c)
target_link_libraries(dll-nes-test-core-shift-semantics PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.shift-semantics-smoke COMMAND dll-nes-test-core-shift-semantics)

add_executable(dll-nes-test-core-logic-compare logic_compare_smoke.c)
target_link_libraries(dll-nes-test-core-logic-compare PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.logic-compare-smoke COMMAND dll-nes-test-core-logic-compare)

add_executable(dll-nes-test-core-register-semantics register_semantics_smoke.c)
target_link_libraries(dll-nes-test-core-register-semantics PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.register-semantics-smoke COMMAND dll-nes-test-core-register-semantics)

add_executable(dll-nes-test-core-store-addressing store_addressing_smoke.c)
target_link_libraries(dll-nes-test-core-store-addressing PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.store-addressing-smoke COMMAND dll-nes-test-core-store-addressing)

add_executable(dll-nes-test-core-memory-increment-semantics memory_increment_semantics_smoke.c)
target_link_libraries(dll-nes-test-core-memory-increment-semantics PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.memory-increment-semantics-smoke COMMAND dll-nes-test-core-memory-increment-semantics)

add_executable(dll-nes-test-core-load-semantics load_semantics_smoke.c)
target_link_libraries(dll-nes-test-core-load-semantics PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.load-semantics-smoke COMMAND dll-nes-test-core-load-semantics)

add_executable(dll-nes-test-core-status-instruction status_instruction_smoke.c)
target_link_libraries(dll-nes-test-core-status-instruction PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.status-instruction-smoke COMMAND dll-nes-test-core-status-instruction)

add_executable(dll-nes-test-core-indirect-wrap indirect_wrap_smoke.c)
target_link_libraries(dll-nes-test-core-indirect-wrap PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.indirect-wrap-smoke COMMAND dll-nes-test-core-indirect-wrap)

add_executable(dll-nes-test-core-run-step-equivalence run_step_equivalence_smoke.c)
target_link_libraries(dll-nes-test-core-run-step-equivalence PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.run-step-equivalence-smoke COMMAND dll-nes-test-core-run-step-equivalence)

add_executable(dll-nes-test-core-cartridge-contract cartridge_contract_smoke.c)
target_link_libraries(dll-nes-test-core-cartridge-contract PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.cartridge-contract-smoke COMMAND dll-nes-test-core-cartridge-contract)

add_executable(dll-nes-test-core-mapper1 mapper1_smoke.c)
target_link_libraries(dll-nes-test-core-mapper1 PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.mapper1-smoke COMMAND dll-nes-test-core-mapper1)

add_executable(dll-nes-test-core-mapper2 mapper2_smoke.c)
target_link_libraries(dll-nes-test-core-mapper2 PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.mapper2-smoke COMMAND dll-nes-test-core-mapper2)

add_executable(dll-nes-test-core-mapper3 mapper3_smoke.c)
target_link_libraries(dll-nes-test-core-mapper3 PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.mapper3-smoke COMMAND dll-nes-test-core-mapper3)

add_executable(dll-nes-test-core-mapper4 mapper4_smoke.c)
target_link_libraries(dll-nes-test-core-mapper4 PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.mapper4-smoke COMMAND dll-nes-test-core-mapper4)

add_executable(dll-nes-test-core-ppu ppu_smoke.c)
target_link_libraries(dll-nes-test-core-ppu PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.ppu-smoke COMMAND dll-nes-test-core-ppu)

add_executable(dll-nes-test-core-dma dma_smoke.c)
target_link_libraries(dll-nes-test-core-dma PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.dma-smoke COMMAND dll-nes-test-core-dma)

add_executable(dll-nes-test-core-controller controller_smoke.c)
target_link_libraries(dll-nes-test-core-controller PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.controller-smoke COMMAND dll-nes-test-core-controller)

add_executable(dll-nes-test-core-snapshot snapshot_smoke.c)
target_link_libraries(dll-nes-test-core-snapshot PRIVATE dll-nes-core-hardware)
add_test(NAME mynes.core.snapshot-smoke COMMAND dll-nes-test-core-snapshot)
add_test(NAME mynes.core.snapshot-fields
    COMMAND ${CMAKE_COMMAND} -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/verify_snapshot_fields.cmake)

add_executable(dll-nes-test-core-mapper-mapping mapper_mapping_smoke.c)
target_link_libraries(dll-nes-test-core-mapper-mapping PRIVATE dll-nes-core-hardware)
dll_nes_enable_strict_warnings(dll-nes-test-core-mapper-mapping)
add_test(NAME mynes.core.mapper-mapping-smoke COMMAND dll-nes-test-core-mapper-mapping)

get_property(MYNES_CORE_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_CORE_UNIT_TESTS} PROPERTIES LABELS "unit;dll-nes")
