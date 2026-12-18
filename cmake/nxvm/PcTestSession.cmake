add_library(nxvm-test-session STATIC
    test/x86-nxvm/machine/support/emulator_machine_fixture.c
    test/x86-nxvm/machine/support/guest_input.c
    test/x86-nxvm/machine/support/nxvm_presentation_capture.c
    test/x86-nxvm/machine/support/session_overlay.c
    test/x86-nxvm/machine/support/session_checks.c
    test/x86-nxvm/machine/support/session_plan.c)
target_link_libraries(nxvm-test-session PUBLIC x86-nxvm-machine)
if(MSVC)
    target_compile_options(nxvm-test-session PRIVATE /UNDEBUG)
else()
    target_compile_options(nxvm-test-session PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
endif()
