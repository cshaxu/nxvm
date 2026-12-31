#include "lib/types/text_interface.h"
#include "test/ibmpc-machine/backend/setup/cmos_seed_interface.h"
#include VM_PRODUCT_BINDING_HEADER
#include <stdio.h>

lib_i32 main(lib_i32 argc, char **argv)
{
    if (argc != 3 || lib_text_compare(vm_app_machine.name, "ibm-5170-model-339") ||
        !ibmpc_machine_test_backend_setup_ini_session_cmos_matches(argv[1], argv[2], 0x12u, 0x00u) ||
        !ibmpc_machine_test_backend_setup_ini_session_cmos_matches(argv[1], argv[2], 0x2fu, 0x43u)) return 1;
    printf("NXVM:INI-CMOS-SEED:OK\n");
    return 0;
}
