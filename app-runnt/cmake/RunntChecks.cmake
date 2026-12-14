function(runnt_add_governance_test)
    add_test(NAME runnt.governance
        COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../tools/check.cmake")
    set_tests_properties(runnt.governance PROPERTIES LABELS "runnt;governance")
endfunction()
