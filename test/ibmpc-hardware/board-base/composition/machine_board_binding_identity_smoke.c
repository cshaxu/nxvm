#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "../board_binding_fixture_interface.h"

lib_i32 main(void)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .ticks_per_instruction = 1u
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_attachment expected;
    lib_bool failed;
    if (ibmpc_hardware_test_board_base_binding_create(&config, &machine, &expected) != LIB_STATUS_OK) return 1;
    failed = expected.context == LIB_NULL || expected.context == machine;
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("%s\n", "BOARD-BINDING-IDENTITY:OK");
    return 0;
}
