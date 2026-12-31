add_executable(exe-nxvm-test-config config.c ../../src/exe-nxvm/config.c)
target_link_libraries(exe-nxvm-test-config PRIVATE lib-ini lib-base lib-storage)
add_test(NAME host.config COMMAND "${CMAKE_COMMAND}"
    "-DPROBE=$<TARGET_FILE:exe-nxvm-test-config>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_config.cmake")
set_tests_properties(host.config PROPERTIES LABELS "host;unit" TIMEOUT 30)
add_dependencies(build-unit-tests exe-nxvm-test-config)

add_executable(exe-nxvm-test-presentation presentation.c ../../src/exe-nxvm/product.c)
target_link_libraries(exe-nxvm-test-presentation PRIVATE emulator-product)
add_test(NAME host.presentation COMMAND exe-nxvm-test-presentation)
set_tests_properties(host.presentation PROPERTIES LABELS "host;unit" TIMEOUT 30)
add_dependencies(build-unit-tests exe-nxvm-test-presentation)

foreach(variant IN ITEMS backend bad-abi old-layout no-query)
    set(target exe-nxvm-test-integration-${variant})
    add_library(${target} MODULE integration/backend.c)
    set_target_properties(${target} PROPERTIES PREFIX "")
    target_link_libraries(${target} PRIVATE lib-types)
    if(variant STREQUAL "backend")
        target_link_libraries(${target} PRIVATE exe-nxvm-services)
    else()
        string(MAKE_C_IDENTIFIER "${variant}" symbol)
        string(TOUPPER "${symbol}" symbol)
        target_compile_definitions(${target} PRIVATE EXE_NXVM_TEST_${symbol})
    endif()
    add_dependencies(build-integration-tests ${target})
endforeach()
add_dependencies(build-integration-tests exe-nxvm)
add_test(NAME host.integration/loader COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:exe-nxvm>"
    "-DBACKEND=$<TARGET_FILE:exe-nxvm-test-integration-backend>"
    "-DBAD_ABI=$<TARGET_FILE:exe-nxvm-test-integration-bad-abi>"
    "-DOLD_LAYOUT=$<TARGET_FILE:exe-nxvm-test-integration-old-layout>"
    "-DNO_QUERY=$<TARGET_FILE:exe-nxvm-test-integration-no-query>"
    "-DWORK=${REPOSITORY_TEST_WORK}/host-loader"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/verify.cmake")
set_tests_properties(host.integration/loader PROPERTIES LABELS "host;integration" TIMEOUT 60)
