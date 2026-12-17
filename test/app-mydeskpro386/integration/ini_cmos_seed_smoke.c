#include "test/x86-nxvm/setup/cmos_seed_interface.h"
#include VM_PRODUCT_BINDING_HEADER
#include <stdio.h>

lib_i32 main(lib_i32 argc, char **argv)
{
    if (argc != 3 || lib_text_compare(vm_app_machine.name, "compaq-deskpro-386-model-40") ||
        !integration_ini_session_cmos_matches(argv[1], argv[2], 0x31u, 0x04u) ||
        !integration_ini_session_cmos_matches(argv[1], argv[2], 0x33u, 0x80u) ||
        !integration_ini_session_cmos_matches(argv[1], argv[2], 0x2eu, 0x01u) ||
        !integration_ini_session_cmos_matches(argv[1], argv[2], 0x2fu, 0x69u)) return 1;
    printf("NXVM:INI-CMOS-SEED:OK\n");
    return 0;
}
