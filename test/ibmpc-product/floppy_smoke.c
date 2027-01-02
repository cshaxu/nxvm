#include "ibmpc-product/floppy_interface.h"
#include "lib/types/text_interface.h"

#include "../emulator/machine/input_probe_interface.h"

static lib_u32 ibmpc_product_test_calls;

static lib_bool ibmpc_product_test_media(void *machine,
    const char *path, lib_storage_medium_mode mode)
{
    (void)machine;
    ++ibmpc_product_test_calls;
    return path != LIB_NULL && mode == LIB_STORAGE_MEDIUM_DIRECT &&
        lib_text_compare(path, "mounted.img") == 0;
}

lib_i32 main(void)
{
    emulator_machine *machine = emulator_machine_test_stopped((emulator_machine_driver){
        .set_removable_media = ibmpc_product_test_media });
    const char *values[] = {"InSeRt", "DiReCt", "mounted.img"};
    emulator_product_monitor_arguments arguments = {3u, values};
    emulator_session_command_result result = {0};
    ibmpc_product_command_extension_submit submit = ibmpc_product_floppy.submit;

    if (ibmpc_product_floppy.help.count != IBMPC_PRODUCT_FLOPPY_HELP_COUNT ||
        lib_text_compare(ibmpc_product_floppy.help.rows[0].key, "floppy insert <mode> <image>") != 0 ||
        lib_text_compare(ibmpc_product_floppy.help.rows[1].key, "floppy eject") != 0)
        return 1;
    if (submit(LIB_NULL, machine, EMULATOR_SESSION_MACHINE_STOPPED,
            "other", &arguments, &result) || ibmpc_product_test_calls || result.arm_prompt)
        return 2;
    if (!submit(LIB_NULL, machine, EMULATOR_SESSION_MACHINE_STOPPED,
            "floppy", &arguments, &result) || ibmpc_product_test_calls != 1u || !result.arm_prompt ||
        lib_text_compare(result.text, "Floppy inserted.\r\n") != 0)
        return 3;
    values[2] = "missing.img";
    if (!submit(LIB_NULL, machine, EMULATOR_SESSION_MACHINE_PAUSED,
            "floppy", &arguments, &result) || ibmpc_product_test_calls != 2u ||
        lib_text_compare(result.text, "Cannot insert floppy.\r\n") != 0)
        return 4;
    values[0] = "eject";
    arguments.count = 1u;
    if (!submit(LIB_NULL, machine, EMULATOR_SESSION_MACHINE_INIT,
            "floppy", &arguments, &result) || ibmpc_product_test_calls != 3u ||
        lib_text_compare(result.text, "Cannot eject floppy.\r\n") != 0)
        return 5;
    return emulator_machine_destroy(machine) != LIB_STATUS_OK;
}
