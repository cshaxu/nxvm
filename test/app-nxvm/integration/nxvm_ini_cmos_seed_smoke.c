#include "../../x86-nxvm/machine/support/session_checks.h"
#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include <stdio.h>

#include "test/x86-nxvm/board-base/composition/composition_fixture.h"
#include "test/x86-nxvm/setup/session_ini.h"
#include VM_PRODUCT_BINDING_HEADER

static lib_i32 vm_ini_cmos_seed_matches(const char *directory,
    const char *file_name, lib_u8 index, lib_u8 expected)
{
    integration_ini_session ini_session;
    lib_u8 observed;

    if (integration_ini_session_open(directory, file_name, &ini_session) !=
        LIB_STATUS_OK) return 0;
    const test_x86_nxvm_session_view view = test_x86_nxvm_session_observe(ini_session.session);
    test_x86_nxvm_write_port_after_run(view.core,
        0x0070u, index);
    observed = (lib_u8)test_x86_nxvm_read_port_after_run(
        view.core, 0x0071u);
    integration_ini_session_close(&ini_session);
    return observed == expected;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    if (argc != 3) return 1;
    if (!lib_text_compare(vm_app_machine.name, "compaq-deskpro-386-model-40")) {
        if (!vm_ini_cmos_seed_matches(argv[1], argv[2], 0x31u, 0x04u) ||
            !vm_ini_cmos_seed_matches(argv[1], argv[2], 0x33u, 0x80u) ||
            !vm_ini_cmos_seed_matches(argv[1], argv[2], 0x2eu, 0x01u) ||
            !vm_ini_cmos_seed_matches(argv[1], argv[2], 0x2fu, 0x69u)) return 1;
    } else if (!lib_text_compare(vm_app_machine.name, "ibm-5170-model-339")) {
        if (!vm_ini_cmos_seed_matches(argv[1], argv[2], 0x12u, 0x00u) ||
            !vm_ini_cmos_seed_matches(argv[1], argv[2], 0x2fu, 0x43u)) return 1;
    } else return 1;
    printf("NXVM:INI-CMOS-SEED:OK\n");
    return 0;
}
