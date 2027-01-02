set(x86-debug_test_disk_write NONE)

macro(x86_debug_test_fixtures)
    list(APPEND test_fixture_scripts ../lib/storage/close_probe.cmake ../emulator/machine/input_probe.cmake)
    lib_test_fixture(../emulator/machine/input_probe_interface.h emulator/machine "product/linear_smoke[.]c$")
    lib_test_fixture(../lib/types/guard_interface.h lib/types "xasm32/xasm32_bounds_smoke[.]c$")
    lib_test_fixture(../lib/storage/close_probe_interface.h lib/storage "product/machine_smoke[.]c$")
    lib_test_fixture(../lib/types/allocation_interface.h lib/types "product/(output_smoke|allocation_probe)[.]c$")
endmacro()
