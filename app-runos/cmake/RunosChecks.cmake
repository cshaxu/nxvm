function(runos_add_governance_test)
    add_test(NAME runos.governance
        COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../tools/check.cmake")
    set_tests_properties(runos.governance PROPERTIES LABELS "runos;governance")
endfunction()
