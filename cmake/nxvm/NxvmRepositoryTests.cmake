if(WIN32)
    owner_test(repository repository.windows-receipts node "${CMAKE_SOURCE_DIR}/test/tools/verify_windows.js")
    owner_properties(repository.windows-receipts
        PROPERTIES LABELS "unit;repository" TIMEOUT 30)
endif()

owner_test(repository repository.test-route-partition "${CMAKE_COMMAND}"
    "-DTEST_DIRECTORY=${CMAKE_BINARY_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/verify_test_route_partition.cmake")
owner_test(repository repository.app-test-support-boundary "${CMAKE_COMMAND}"
    "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/tests/verify_app_test_support_boundary.cmake")
owner_properties(repository.test-route-partition repository.app-test-support-boundary
    PROPERTIES LABELS "gate;repository" TIMEOUT 30)
