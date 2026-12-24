if(WIN32)
    owner_test(repository repository.windows-receipts "${REPOSITORY_TEST_NODE}" "${CMAKE_SOURCE_DIR}/test/tools/verify_windows.js")
    owner_test(repository repository.registration-formats "${CMAKE_COMMAND}" -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/tests/verify_registration_formats.cmake")
    owner_properties(repository.windows-receipts repository.registration-formats
        PROPERTIES LABELS "unit;repository" TIMEOUT 30)
endif()

owner_test(nxvm-hardware nxvm-hardware.cpu-bus-boundary-negative "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/cpu-bus-boundary-negative"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/cpu_bus_boundary_negative.cmake")
owner_properties(nxvm-hardware.cpu-bus-boundary-negative PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 600)
owner_test(nxvm-hardware unit.fdc-boundary-negative "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/fdc-boundary-negative"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/fdc_boundary_negative.cmake")
owner_properties(unit.fdc-boundary-negative PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
owner_test(nxvm-hardware nxvm-hardware.test-route-partition "${CMAKE_COMMAND}"
    "-DTEST_DIRECTORY=${CMAKE_BINARY_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/verify_test_route_partition.cmake")
owner_test(nxvm-hardware nxvm-hardware.test-route-partition-negative "${CMAKE_COMMAND}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/route-partition-probe"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/verify_test_route_partition_negative.cmake")
owner_test(nxvm-hardware nxvm-hardware.app-test-support-boundary "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/verify_app_test_support_boundary.cmake")
owner_test(nxvm-hardware nxvm-hardware.dependency-dag-negative "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/dependency-dag-negative"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/dependency_dag_negative.cmake")
owner_properties(nxvm-hardware.test-route-partition
    nxvm-hardware.test-route-partition-negative nxvm-hardware.app-test-support-boundary
    PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
owner_properties(nxvm-hardware.dependency-dag-negative
    PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
