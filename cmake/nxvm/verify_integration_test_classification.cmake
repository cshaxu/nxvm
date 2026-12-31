if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/cmake/nxvm/NxvmProduct.cmake" cmake_source)

foreach(required
    "set(PROJECT_INTEGRATION_FDD_TARGETS"
    "set(PROJECT_INTEGRATION_FDD_HDD_TARGETS"
    "set(PROJECT_INTEGRATION_TEST_TARGETS"
    "foreach(target IN LISTS PROJECT_INTEGRATION_FDD_TARGETS)")
    string(FIND "${cmake_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Current media smoke classification is incomplete: ${required}")
    endif()
endforeach()

foreach(required
    [=[${PROJECT_INTEGRATION_FDD_TARGETS}]=]
    [=[${PROJECT_INTEGRATION_FDD_HDD_TARGETS}]=]
    [=[foreach(target IN LISTS PROJECT_INTEGRATION_FDD_HDD_TARGETS)]=])
    string(FIND "${cmake_source}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Current media smoke registration is not derived: ${required}")
    endif()
endforeach()

foreach(forbidden
    "foreach(target IN ITEMS app-default-test-integration-dos-nxvm-dos-prompt"
    "project_add_test(app-default-test-nxvm-machine")
    string(FIND "${cmake_source}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "Current media smoke registration is duplicated: ${forbidden}")
    endif()
endforeach()

message("CURRENT-MEDIA-SMOKE-CLASSIFICATION:OK")
