macro(x86_debug_test_fixtures)
    lib_test_fixture(../lib/types/guard_interface.h lib/types "xasm32/xasm32_bounds_smoke[.]c$")
    lib_test_fixture(../lib/storage/file_probe_interface.h lib/storage "product/machine_smoke[.]c$")
endmacro()
