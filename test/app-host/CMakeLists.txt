add_executable(app-host-test-config config.c ../../src/app-host/config.c)
target_link_libraries(app-host-test-config PRIVATE lib-ini lib-base lib-storage)
add_test(NAME host.config COMMAND app-host-test-config)
set_tests_properties(host.config PROPERTIES LABELS "host;unit" TIMEOUT 30)
add_dependencies(build-unit-tests app-host-test-config)

foreach(variant IN ITEMS backend bad-abi no-query)
    set(target app-host-test-integration-${variant})
    add_library(${target} MODULE integration/backend.c)
    set_target_properties(${target} PROPERTIES PREFIX "")
    target_link_libraries(${target} PRIVATE lib-types)
    if(NOT variant STREQUAL "backend")
        string(MAKE_C_IDENTIFIER "${variant}" symbol)
        string(TOUPPER "${symbol}" symbol)
        target_compile_definitions(${target} PRIVATE APP_HOST_TEST_${symbol})
    endif()
    add_dependencies(build-integration-tests ${target})
endforeach()
add_dependencies(build-integration-tests app-host)
add_test(NAME host.integration/loader COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:app-host>"
    "-DBACKEND=$<TARGET_FILE:app-host-test-integration-backend>"
    "-DBAD_ABI=$<TARGET_FILE:app-host-test-integration-bad-abi>"
    "-DNO_QUERY=$<TARGET_FILE:app-host-test-integration-no-query>"
    "-DWORK=${REPOSITORY_TEST_WORK}/host-loader"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/verify.cmake")
set_tests_properties(host.integration/loader PROPERTIES LABELS "host;integration" TIMEOUT 60)
