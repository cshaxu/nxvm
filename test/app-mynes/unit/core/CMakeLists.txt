add_compile_options(${MYNES_TEST_ASSERTIONS})

add_library(mynes-core-machine-fixture STATIC machine_fixture.c)
target_link_libraries(mynes-core-machine-fixture PRIVATE app-mynes-core-hardware)

add_executable(mynes-core-machine-smoke machine_smoke.c)
target_link_libraries(mynes-core-machine-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.machine-smoke COMMAND mynes-core-machine-smoke)

add_executable(mynes-core-opcode-profile opcode_profile.c)
target_link_libraries(mynes-core-opcode-profile PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.opcode-profile COMMAND mynes-core-opcode-profile)

add_executable(mynes-core-addressing-smoke addressing_smoke.c)
target_link_libraries(mynes-core-addressing-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.addressing-smoke COMMAND mynes-core-addressing-smoke)

add_executable(mynes-core-alu-smoke alu_smoke.c)
target_link_libraries(mynes-core-alu-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.alu-smoke COMMAND mynes-core-alu-smoke)

add_executable(mynes-core-rmw-smoke rmw_smoke.c)
target_link_libraries(mynes-core-rmw-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.rmw-smoke COMMAND mynes-core-rmw-smoke)

add_executable(mynes-core-control-smoke control_smoke.c)
target_link_libraries(mynes-core-control-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.control-smoke COMMAND mynes-core-control-smoke)

add_executable(mynes-core-decode-ledger-smoke decode_ledger_smoke.c)
target_link_libraries(mynes-core-decode-ledger-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.decode-ledger-smoke COMMAND mynes-core-decode-ledger-smoke)

add_executable(mynes-core-cycle-ledger-smoke cycle_ledger_smoke.c)
target_link_libraries(mynes-core-cycle-ledger-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.cycle-ledger-smoke COMMAND mynes-core-cycle-ledger-smoke)

add_executable(mynes-core-alu-exhaustive-smoke alu_exhaustive_smoke.c)
target_link_libraries(mynes-core-alu-exhaustive-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.alu-exhaustive-smoke COMMAND mynes-core-alu-exhaustive-smoke)

add_executable(mynes-core-interrupt-smoke interrupt_smoke.c)
target_link_libraries(mynes-core-interrupt-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.interrupt-smoke COMMAND mynes-core-interrupt-smoke)

add_executable(mynes-core-reset-smoke reset_smoke.c)
target_link_libraries(mynes-core-reset-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.reset-smoke COMMAND mynes-core-reset-smoke)

add_executable(mynes-core-branch-smoke branch_smoke.c)
target_link_libraries(mynes-core-branch-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.branch-smoke COMMAND mynes-core-branch-smoke)

add_executable(mynes-core-stack-control-smoke stack_control_smoke.c)
target_link_libraries(mynes-core-stack-control-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.stack-control-smoke COMMAND mynes-core-stack-control-smoke)

add_executable(mynes-core-bus-smoke bus_smoke.c)
target_link_libraries(mynes-core-bus-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.bus-smoke COMMAND mynes-core-bus-smoke)

add_executable(mynes-core-apu-smoke apu_smoke.c)
target_link_libraries(mynes-core-apu-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.apu-smoke COMMAND mynes-core-apu-smoke)

add_executable(mynes-core-shift-semantics-smoke shift_semantics_smoke.c)
target_link_libraries(mynes-core-shift-semantics-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.shift-semantics-smoke COMMAND mynes-core-shift-semantics-smoke)

add_executable(mynes-core-logic-compare-smoke logic_compare_smoke.c)
target_link_libraries(mynes-core-logic-compare-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.logic-compare-smoke COMMAND mynes-core-logic-compare-smoke)

add_executable(mynes-core-register-semantics-smoke register_semantics_smoke.c)
target_link_libraries(mynes-core-register-semantics-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.register-semantics-smoke COMMAND mynes-core-register-semantics-smoke)

add_executable(mynes-core-store-addressing-smoke store_addressing_smoke.c)
target_link_libraries(mynes-core-store-addressing-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.store-addressing-smoke COMMAND mynes-core-store-addressing-smoke)

add_executable(mynes-core-memory-increment-semantics-smoke memory_increment_semantics_smoke.c)
target_link_libraries(mynes-core-memory-increment-semantics-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.memory-increment-semantics-smoke COMMAND mynes-core-memory-increment-semantics-smoke)

add_executable(mynes-core-load-semantics-smoke load_semantics_smoke.c)
target_link_libraries(mynes-core-load-semantics-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.load-semantics-smoke COMMAND mynes-core-load-semantics-smoke)

add_executable(mynes-core-status-instruction-smoke status_instruction_smoke.c)
target_link_libraries(mynes-core-status-instruction-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.status-instruction-smoke COMMAND mynes-core-status-instruction-smoke)

add_executable(mynes-core-indirect-wrap-smoke indirect_wrap_smoke.c)
target_link_libraries(mynes-core-indirect-wrap-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.indirect-wrap-smoke COMMAND mynes-core-indirect-wrap-smoke)

add_executable(mynes-core-run-step-equivalence-smoke run_step_equivalence_smoke.c)
target_link_libraries(mynes-core-run-step-equivalence-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.run-step-equivalence-smoke COMMAND mynes-core-run-step-equivalence-smoke)

add_executable(mynes-core-cartridge-contract-smoke cartridge_contract_smoke.c)
target_link_libraries(mynes-core-cartridge-contract-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.cartridge-contract-smoke COMMAND mynes-core-cartridge-contract-smoke)

add_executable(mynes-core-mapper1-smoke mapper1_smoke.c)
target_link_libraries(mynes-core-mapper1-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.mapper1-smoke COMMAND mynes-core-mapper1-smoke)

add_executable(mynes-core-mapper2-smoke mapper2_smoke.c)
target_link_libraries(mynes-core-mapper2-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.mapper2-smoke COMMAND mynes-core-mapper2-smoke)

add_executable(mynes-core-mapper3-smoke mapper3_smoke.c)
target_link_libraries(mynes-core-mapper3-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.mapper3-smoke COMMAND mynes-core-mapper3-smoke)

add_executable(mynes-core-mapper4-smoke mapper4_smoke.c)
target_link_libraries(mynes-core-mapper4-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.mapper4-smoke COMMAND mynes-core-mapper4-smoke)

add_executable(mynes-core-ppu-smoke ppu_smoke.c)
target_link_libraries(mynes-core-ppu-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.ppu-smoke COMMAND mynes-core-ppu-smoke)

add_executable(mynes-core-dma-smoke dma_smoke.c)
target_link_libraries(mynes-core-dma-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.dma-smoke COMMAND mynes-core-dma-smoke)

add_executable(mynes-core-controller-smoke controller_smoke.c)
target_link_libraries(mynes-core-controller-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.controller-smoke COMMAND mynes-core-controller-smoke)

add_executable(mynes-core-snapshot-smoke snapshot_smoke.c)
target_link_libraries(mynes-core-snapshot-smoke PRIVATE app-mynes-core-hardware)
add_test(NAME mynes.core.snapshot-smoke COMMAND mynes-core-snapshot-smoke)
add_test(NAME mynes.core.snapshot-fields
    COMMAND ${CMAKE_COMMAND} -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/verify_snapshot_fields.cmake)

add_executable(mynes-core-mapper-mapping-smoke mapper_mapping_smoke.c)
target_link_libraries(mynes-core-mapper-mapping-smoke PRIVATE app-mynes-core-hardware)
mynes_enable_strict_warnings(mynes-core-mapper-mapping-smoke)
add_test(NAME mynes.core.mapper-mapping-smoke COMMAND mynes-core-mapper-mapping-smoke)

get_property(MYNES_CORE_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_CORE_UNIT_TESTS} PROPERTIES LABELS "unit;app-mynes")
