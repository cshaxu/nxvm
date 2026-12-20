add_library(nxvm-test-session STATIC
    test/x86-nxvm/machine/support/emulator_machine_fixture.c
    test/x86-nxvm/machine/support/guest_input.c
    test/x86-nxvm/machine/support/session_overlay.c
    test/x86-nxvm/machine/support/session_checks.c
    test/x86-nxvm/machine/support/session_plan.c)
add_library(nxvm-test-capture STATIC
    test/x86-nxvm/machine/support/nxvm_presentation_capture.c)
foreach(fixture IN ITEMS nxvm-test-session nxvm-test-capture)
    target_link_libraries(${fixture} PUBLIC x86-nxvm-machine)
    if(MSVC)
        target_compile_options(${fixture} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${fixture} PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
    endif()
endforeach()
