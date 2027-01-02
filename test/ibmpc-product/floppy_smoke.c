#include "ibmpc-product/floppy_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"

#include "../emulator/machine/input_probe_interface.h"

static lib_u32 ibmpc_product_test_calls;
static lib_storage_medium_mode ibmpc_product_test_mode;
static lib_bool ibmpc_product_test_eject;

static lib_bool ibmpc_product_test_media(void *machine,
    const char *path, lib_storage_medium_mode mode)
{
    (void)machine;
    ++ibmpc_product_test_calls;
    ibmpc_product_test_mode = mode;
    return path ? lib_text_compare(path, "mounted.img") == 0 : ibmpc_product_test_eject;
}

static void ibmpc_product_test_rejected(emulator_machine *machine,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    const char *message)
{
    emulator_session_command_result result = {0};
    lib_test_assert(ibmpc_product_floppy.submit(LIB_NULL, machine, state, "floppy", arguments, &result));
    lib_test_assert(result.arm_prompt && lib_text_compare(result.text, message) == 0);
    lib_test_assert(!ibmpc_product_test_calls);
}

lib_i32 main(void)
{
    emulator_machine *machine = emulator_machine_test_stopped((emulator_machine_driver){
        .set_removable_media = ibmpc_product_test_media });
    const char *values[] = {"InSeRt", "DiReCt", "mounted.img", "extra"};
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
    const char *usage = "Usage: floppy insert <readonly|direct|overlay> <image> | eject\r\n";
    const char *eject[] = {"EJECT", "extra"};
    emulator_product_monitor_arguments eject_args = {1u, eject};
    const emulator_product_monitor_arguments *changes[] = {&arguments, &eject_args};
    for (lib_size i = 0; i < 2u; ++i) {
        ibmpc_product_test_rejected(machine, EMULATOR_SESSION_MACHINE_ERROR, changes[i],
            "Machine has failed; exit and restart the program.\r\n");
        ibmpc_product_test_rejected(machine, EMULATOR_SESSION_MACHINE_RUNNING, changes[i],
            "Cannot change floppy media now.\r\n");
    }
    eject_args.count = 2u;
    ibmpc_product_test_rejected(machine, EMULATOR_SESSION_MACHINE_PAUSED, &eject_args, usage);
    eject_args.count = 1u;
    arguments.count = 4u;
    ibmpc_product_test_rejected(machine, EMULATOR_SESSION_MACHINE_PAUSED, &arguments, usage);
    arguments.count = 3u;
    values[2] = "";
    ibmpc_product_test_rejected(machine, EMULATOR_SESSION_MACHINE_PAUSED, &arguments, usage);
    values[2] = "mounted.img";
    values[1] = "invalid";
    ibmpc_product_test_rejected(machine, EMULATOR_SESSION_MACHINE_PAUSED, &arguments, usage);

    const char *modes[] = {"READONLY", "overlay", "DiReCt"};
    const lib_storage_medium_mode expected[] = {
        LIB_STORAGE_MEDIUM_READONLY, LIB_STORAGE_MEDIUM_OVERLAY, LIB_STORAGE_MEDIUM_DIRECT };
    for (lib_size i = 0; i < 3u; ++i) {
        values[1] = modes[i];
        if (!submit(LIB_NULL, machine, EMULATOR_SESSION_MACHINE_STOPPED,
                "FlOpPy", &arguments, &result) || ibmpc_product_test_calls != i + 1u || !result.arm_prompt ||
            ibmpc_product_test_mode != expected[i] || lib_text_compare(result.text, "Floppy inserted.\r\n") != 0)
            return 3;
    }
    values[2] = "missing.img";
    if (!submit(LIB_NULL, machine, EMULATOR_SESSION_MACHINE_PAUSED,
            "floppy", &arguments, &result) || ibmpc_product_test_calls != 4u ||
        lib_text_compare(result.text, "Cannot insert floppy.\r\n") != 0)
        return 4;
    if (!submit(LIB_NULL, machine, EMULATOR_SESSION_MACHINE_INIT,
            "floppy", &eject_args, &result) || ibmpc_product_test_calls != 5u ||
        lib_text_compare(result.text, "Cannot eject floppy.\r\n") != 0)
        return 5;
    ibmpc_product_test_eject = LIB_TRUE;
    if (!submit(LIB_NULL, machine, EMULATOR_SESSION_MACHINE_PAUSED,
            "FLOPPY", &eject_args, &result) || ibmpc_product_test_calls != 6u ||
        ibmpc_product_test_mode != LIB_STORAGE_MEDIUM_OVERLAY ||
        lib_text_compare(result.text, "Floppy ejected.\r\n") != 0)
        return 6;
    return emulator_machine_destroy(machine) != LIB_STATUS_OK;
}
