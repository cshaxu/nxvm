foreach(variant IN ITEMS backend bad-abi old-layout no-query)
    set(target exe-nxvm-test-integration-${variant})
    add_library(${target} MODULE backend.c)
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
add_executable(exe-nxvm-test-integration-error-process error_process.c)
add_dependencies(build-integration-tests exe-nxvm exe-nxvm-test-integration-error-process)
nxvm_private_desktop(image)
add_test(NAME host.integration/loader COMMAND "${CMAKE_COMMAND}"
    "-DLAUNCHER=${image}"
    "-DERROR_PROCESS=$<TARGET_FILE:exe-nxvm-test-integration-error-process>"
    "-DHOST=$<TARGET_FILE:exe-nxvm>"
    "-DBACKEND=$<TARGET_FILE:exe-nxvm-test-integration-backend>"
    "-DBAD_ABI=$<TARGET_FILE:exe-nxvm-test-integration-bad-abi>"
    "-DOLD_LAYOUT=$<TARGET_FILE:exe-nxvm-test-integration-old-layout>"
    "-DNO_QUERY=$<TARGET_FILE:exe-nxvm-test-integration-no-query>"
    "-DWORK=${REPOSITORY_TEST_WORK}/host-loader"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify.cmake")
set_tests_properties(host.integration/loader PROPERTIES LABELS "host;integration" TIMEOUT 60)
