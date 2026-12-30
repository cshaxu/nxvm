add_library(nxvm-test-session STATIC
    test/ibmpc-machine/runtime/support/emulator_machine_fixture.c
    test/ibmpc-machine/runtime/support/guest_input.c
    test/ibmpc-machine/runtime/support/session_overlay.c
    test/ibmpc-machine/runtime/support/session_checks.c
    test/ibmpc-machine/runtime/support/session_plan.c)
add_library(nxvm-test-capture STATIC
    test/ibmpc-machine/runtime/support/nxvm_presentation_capture.c)
foreach(fixture IN ITEMS nxvm-test-session nxvm-test-capture)
    target_link_libraries(${fixture} PUBLIC ibmpc-machine)
    if(MSVC)
        target_compile_options(${fixture} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${fixture} PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
    endif()
endforeach()
