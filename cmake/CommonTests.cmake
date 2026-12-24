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
    shared-app-utils-tests
    shared-x86-nxvm-tests
    x86-nxvm-product-tests
    x86-nxvm-timing-tests
    x86-core-soft-tests
    x86-nxvm-board-tests)

add_executable(core-machine-cpu-fault-diagnostic-smoke
    test/x86-nxvm/board-base/composition/cpu_fault_diagnostic_smoke.c
)
target_link_libraries(core-machine-cpu-fault-diagnostic-smoke PRIVATE
    x86-nxvm-board-base-observable
)

add_custom_target(build-common-units DEPENDS ${PROJECT_SHARED_CORPUS_TEST_TARGETS}
    core-machine-cpu-fault-diagnostic-smoke)
add_custom_target(build-common-integrations DEPENDS shared-lib-tests shared-kvm-tests)
get_property(base_tests DIRECTORY test/x86-core-base PROPERTY BUILDSYSTEM_TARGETS)
add_dependencies(build-common-units ${base_tests} ${X86_NXVM_X86_TEST_TARGETS})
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
    add_executable(x86-nxvm-board-contract-whp $<TARGET_OBJECTS:x86-nxvm-board-contract-object>)
    x86_core_select_machine(x86-nxvm-board-contract-whp x86-core-whp)
    target_link_libraries(x86-nxvm-board-contract-whp PRIVATE x86-nxvm-machine)
    owner_test(x86-nxvm integration.x86-nxvm-board-contract-whp x86-nxvm-board-contract-whp)
    owner_properties(integration.x86-nxvm-board-contract-whp PROPERTIES
        LABELS "integration;x86-nxvm" TIMEOUT 30)
    add_dependencies(build-common-integrations x86-nxvm-board-contract-whp)
    add_dependencies(build-common-units x86-nxvm-board-contract x86-nxvm-board-contract-whp)
    shared_register_machine_link_check(x86-core-soft x86-nxvm-board-contract)
    shared_register_machine_link_check(x86-core-whp x86-nxvm-board-contract-whp)
endif()

if(REPOSITORY_COMMON_ONLY)
    owner_test(x86-nxvm unit.core-machine-cpu-fault-diagnostic-smoke core-machine-cpu-fault-diagnostic-smoke)
    owner_properties(unit.core-machine-cpu-fault-diagnostic-smoke PROPERTIES
        LABELS "unit;x86-nxvm" TIMEOUT 30)
endif()

# Component diagnostics use the same targets and flags as the aggregate.
foreach(owner IN ITEMS lib kvm emulator x86-debug ibmpc-product app-utils)
    add_custom_target(check-package-${owner} DEPENDS shared-${owner}-tests)
endforeach()
add_custom_target(check-package-x86-core-base DEPENDS ${base_tests})
add_custom_target(check-package-x86-core-soft DEPENDS x86-core-soft-tests)
add_custom_target(check-package-x86-nxvm DEPENDS shared-x86-nxvm-tests
    x86-nxvm-timing-tests core-machine-cpu-fault-diagnostic-smoke)
if(REPOSITORY_BUILD_WHP)
    add_dependencies(check-package-x86-nxvm x86-nxvm-board-contract-whp)
    add_dependencies(check-package-x86-core-soft x86-nxvm-board-contract)
    add_custom_target(check-package-x86-core-whp DEPENDS x86-core-whp-machine-contract
        ${whp_smoke_targets} x86-nxvm-board-contract-whp)
endif()
