set(ibmpc-product_test_disk_write NONE)

macro(ibmpc_product_test_fixtures)
    list(APPEND test_fixture_scripts ../emulator/machine/input_probe.cmake)
    lib_test_fixture(../x86-debug/product/allocation_probe_interface.h x86-debug/product "entry_smoke[.]c$")
    lib_test_fixture(../x86-debug/product/observe_probe_interface.h x86-debug/product "debug_result_smoke[.]c$")
    lib_test_fixture(../emulator/machine/input_probe_interface.h emulator/machine "(floppy|hotkey|debug_result|command|entry|entry_policy)_smoke[.]c$")
endmacro()
