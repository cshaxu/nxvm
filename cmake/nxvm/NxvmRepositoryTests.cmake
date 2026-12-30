if(WIN32)
    owner_test(repository repository.windows-receipts "${REPOSITORY_TEST_NODE}" "${CMAKE_SOURCE_DIR}/test/tools/verify_windows.js")
    owner_test(repository repository.registration-formats "${CMAKE_COMMAND}" -P "${CMAKE_SOURCE_DIR}/cmake/nxvm/tests/verify_registration_formats.cmake")
    owner_properties(repository.windows-receipts repository.registration-formats
        PROPERTIES LABELS "unit;repository" TIMEOUT 30)
endif()

owner_test(ibmpc-hardware ibmpc-hardware.cpu-bus-boundary-negative "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DWORK=${REPOSITORY_TEST_WORK}/cpu-bus-boundary-negative"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/cpu_bus_boundary_negative.cmake")
owner_properties(ibmpc-hardware.cpu-bus-boundary-negative PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 600)
owner_test(ibmpc-hardware unit.fdc-boundary-negative "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DWORK=${REPOSITORY_TEST_WORK}/fdc-boundary-negative"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/fdc_boundary_negative.cmake")
owner_properties(unit.fdc-boundary-negative PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
owner_test(ibmpc-hardware ibmpc-hardware.test-route-partition "${CMAKE_COMMAND}"
    "-DTEST_DIRECTORY=${CMAKE_BINARY_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/verify_test_route_partition.cmake")
owner_test(ibmpc-hardware ibmpc-hardware.test-route-partition-negative "${CMAKE_COMMAND}"
    "-DWORK=${REPOSITORY_TEST_WORK}/route-partition-probe"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/verify_test_route_partition_negative.cmake")
owner_test(ibmpc-hardware ibmpc-hardware.app-test-support-boundary "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/verify_app_test_support_boundary.cmake")
owner_test(ibmpc-hardware ibmpc-hardware.dependency-dag-negative "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DWORK=${REPOSITORY_TEST_WORK}/dependency-dag-negative"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/dependency_dag_negative.cmake")
owner_properties(ibmpc-hardware.test-route-partition
    ibmpc-hardware.test-route-partition-negative ibmpc-hardware.app-test-support-boundary
    PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
owner_properties(ibmpc-hardware.dependency-dag-negative
    PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
