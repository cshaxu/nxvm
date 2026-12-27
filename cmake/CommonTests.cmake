include("${CMAKE_CURRENT_LIST_DIR}/nxvm/NxvmTimingTests.cmake")
if(NOT REPOSITORY_PRODUCTS_ONLY)
    include("${CMAKE_CURRENT_LIST_DIR}/nxvm/NxvmRepositoryTests.cmake")
endif()

set(PROJECT_SHARED_CORPUS_TEST_TARGETS
    shared-lib-tests
    shared-kvm-tests
    shared-emulator-tests
    shared-x86-debug-tests
    shared-ibmpc-product-tests
    shared-nxvm-hardware-tests
    shared-nxvm-machine-tests
    shared-nxvm-product-tests
    nxvm-hardware-timing-tests
    x86-core-soft-tests
    nxvm-hardware-board-tests)

add_executable(nxvm-hardware-test-board-base-composition-cpu-fault-diagnostic-observable
    test/nxvm-hardware/board-base/composition/cpu_fault_diagnostic_smoke.c
)
target_link_libraries(nxvm-hardware-test-board-base-composition-cpu-fault-diagnostic-observable PRIVATE
    nxvm-hardware-board-base-observable
)

add_custom_target(build-common-units DEPENDS ${PROJECT_SHARED_CORPUS_TEST_TARGETS}
    nxvm-hardware-test-board-base-composition-cpu-fault-diagnostic-observable)
add_custom_target(build-common-integrations)
get_property(base_tests DIRECTORY test/x86-core-base PROPERTY BUILDSYSTEM_TARGETS)
add_dependencies(build-common-units ${base_tests} ${NXVM_X86_TEST_TARGETS})
if(REPOSITORY_BUILD_WHP)
    add_dependencies(build-common-units x86-core-whp-machine-contract)
    get_directory_property(whp_smoke_targets DIRECTORY test/x86-core-whp
        DEFINITION SHARED_X86_CORE_WHP_TEST_TARGETS)
    foreach(whp_test IN LISTS whp_smoke_targets)
        if(whp_test MATCHES "^x86-core-whp-test-integration-")
            add_dependencies(build-common-integrations ${whp_test})
        else()
            add_dependencies(build-common-units ${whp_test})
        endif()
    endforeach()
    add_executable(nxvm-machine-test-runtime-backend-contract-whp $<TARGET_OBJECTS:nxvm-machine-test-runtime-backend-contract>)
    x86_core_select_machine(nxvm-machine-test-runtime-backend-contract-whp x86-core-whp)
    target_link_libraries(nxvm-machine-test-runtime-backend-contract-whp PRIVATE nxvm-machine)
    owner_test(nxvm-machine nxvm-machine.integration/backend_contract_whp nxvm-machine-test-runtime-backend-contract-whp)
    owner_properties(nxvm-machine.integration/backend_contract_whp PROPERTIES
        LABELS "integration;nxvm-machine" TIMEOUT 30)
    add_dependencies(build-common-integrations nxvm-machine-test-runtime-backend-contract-whp)
    add_dependencies(build-common-units nxvm-machine-test-runtime-backend-contract-soft nxvm-machine-test-runtime-backend-contract-whp)
    shared_register_machine_link_check(x86-core-soft nxvm-machine-test-runtime-backend-contract-soft)
    shared_register_machine_link_check(x86-core-whp nxvm-machine-test-runtime-backend-contract-whp)
endif()

if(REPOSITORY_COMMON_ONLY)
    owner_test(nxvm-hardware nxvm-hardware.board-base/composition/cpu_fault_diagnostic_observable nxvm-hardware-test-board-base-composition-cpu-fault-diagnostic-observable)
    owner_properties(nxvm-hardware.board-base/composition/cpu_fault_diagnostic_observable PROPERTIES
        LABELS "unit;nxvm-hardware" TIMEOUT 30)
endif()

# Component diagnostics use the same targets and flags as the aggregate.
foreach(owner IN ITEMS lib kvm emulator x86-debug ibmpc-product)
    add_custom_target(check-package-${owner} DEPENDS shared-${owner}-tests)
endforeach()
include("${CMAKE_CURRENT_LIST_DIR}/HostTests.cmake")
add_custom_target(check-package-x86-core-base DEPENDS ${base_tests})
add_custom_target(check-package-x86-core-soft DEPENDS x86-core-soft-tests)
add_custom_target(check-package-nxvm-machine DEPENDS shared-nxvm-machine-tests)
add_custom_target(check-package-nxvm-product DEPENDS shared-nxvm-product-tests)
add_custom_target(check-package-nxvm-hardware DEPENDS shared-nxvm-hardware-tests
    nxvm-hardware-timing-tests nxvm-hardware-test-board-base-composition-cpu-fault-diagnostic-observable)
if(REPOSITORY_BUILD_WHP)
    add_dependencies(check-package-nxvm-machine nxvm-machine-test-runtime-backend-contract-whp)
    add_dependencies(check-package-x86-core-soft nxvm-machine-test-runtime-backend-contract-soft)
    add_custom_target(check-package-x86-core-whp DEPENDS x86-core-whp-machine-contract
        ${whp_smoke_targets} nxvm-machine-test-runtime-backend-contract-whp)
endif()
