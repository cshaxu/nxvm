cmake_minimum_required(VERSION 3.23)
# Exercise the real verifier with the two CTest name encodings.
set(root "${CMAKE_CURRENT_BINARY_DIR}/registration-formats")
file(MAKE_DIRECTORY "${root}/test/x86-core-soft")
file(WRITE "${root}/targets" "board\nx86-core-soft-inventory-80186\n")
file(WRITE "${root}/auxiliary" "aux\n")
foreach(pkg IN ITEMS nxvm-hardware nxvm-machine nxvm-product)
    file(MAKE_DIRECTORY "${root}/test/${pkg}")
    file(WRITE "${root}/test/${pkg}/CTestTestfile.cmake" "")
endforeach()

function(check profile expected)
    file(WRITE "${root}/test/x86-core-soft/CTestTestfile.cmake"
        "add_test(${left}x86-core-soft.cpu/inventory-80186${right} \"cmake.exe\" \"-DRUNNER=x86-core-soft-inventory-${profile}.exe\" \"-DINVENTORY=db\" \"-P\" \"test/decoder_inventory.cmake\")\n")
    execute_process(COMMAND "${CMAKE_COMMAND}"
        "-DPROJECT_UNIT_TEST_CURRENT_TARGETS_FILE=${root}/targets"
        "-DPROJECT_UNIT_TEST_AUXILIARY_TESTS_FILE=${root}/auxiliary"
        "-DPROJECT_UNIT_TEST_CTEST_FILE=${root}/CTestTestfile.cmake"
        -P "${CMAKE_CURRENT_LIST_DIR}/../verify_unit_test_registration.cmake"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(expected STREQUAL "pass")
        if(NOT result EQUAL 0 OR NOT output MATCHES "TEST-NO-DUAL-REGISTRATION:OK:3")
            message(FATAL_ERROR "Valid registration rejected: ${error}")
        endif()
    elseif(result EQUAL 0 OR NOT error MATCHES "${expected}")
        message(FATAL_ERROR "Expected ${expected}, got ${result}: ${error}")
    endif()
endfunction()

foreach(format IN ITEMS bracket quoted)
    if(format STREQUAL bracket)
        set(left "[=[")
        set(right "]=]")
    else()
        set(left "\"")
        set(right "\"")
    endif()
    set(aux "add_test(${left}unit.aux${right} \"aux.exe\")\n")
    set(board "add_test(${left}nxvm-hardware.board${right} \"board.exe\")\n")
    file(WRITE "${root}/CTestTestfile.cmake" "${aux}${board}")
    check(80186 pass)
    check(80386 "does not match CPU")
    file(APPEND "${root}/CTestTestfile.cmake" "${board}")
    check(80186 "more than one CTest route")
    file(WRITE "${root}/CTestTestfile.cmake" "${aux}")
    check(80186 "lacks a CTest route")
endforeach()
