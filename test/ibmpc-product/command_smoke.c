#include "ibmpc-product/command_interface.h"
#include "emulator/session/session_interface.h"
#include "command_fixture.h"

static lib_i32 ibmpc_product_test_check_commands(ibmpc_product_command_context *command, emulator_session_command_provider provider)
{
    emulator_session_command_result result = {0};

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_STOPPED,
        "start", &result);
    if (result.request != EMULATOR_SESSION_REQUEST_START) return 4;
    provider.note_runtime(provider.context, EMULATOR_SESSION_MACHINE_STOPPED,
        EMULATOR_SESSION_MACHINE_RUNNING, &result);
    if (lib_text_find_substring(result.text, "Machine started.") == LIB_NULL) return 5;

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_PAUSED,
        "resume", &result);
    if (result.request != EMULATOR_SESSION_REQUEST_RESUME || ibmpc_product_test_extension_submissions != 0u)
        return 6;

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_PAUSED,
        "info", &result);
    if (lib_text_find_substring(result.text, "Fixture information.") == LIB_NULL)
        return 7;

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_PAUSED,
        "save \"state file.bin\"", &result);
    if (lib_text_find_substring(result.text, "Fixture saved snapshot.") == LIB_NULL ||
        !result.arm_prompt || ibmpc_product_test_snapshot_submissions != 1u)
        return 8;

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_STOPPED,
        "load \"state file.bin\"", &result);
    if (lib_text_find_substring(result.text, "Fixture loaded snapshot.") == LIB_NULL ||
        !result.arm_prompt || ibmpc_product_test_snapshot_submissions != 2u)
        return 13;

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_ERROR,
        "save \"state file.bin\"", &result);
    if (lib_text_find_substring(result.text,
            "Machine has failed; exit and restart the program.") == LIB_NULL ||
        !result.arm_prompt || ibmpc_product_test_snapshot_submissions != 2u)
        return 17;

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_PAUSED,
        "floppy insert direct \"disk image.img\"", &result);
    if (lib_text_find_substring(result.text, "Fixture floppy extension.") == LIB_NULL)
        return 9;
    if (ibmpc_product_test_extension_submissions != 2u)
        return 10;

    provider.reject_line(provider.context, &result);
    if (!result.arm_prompt || lib_text_compare(result.prompt, "> ") != 0) return 36;
    command->debug_active = LIB_TRUE;
    command->debug_prompt[0] = ':';
    provider.reject_line(provider.context, &result);
    if (!result.arm_prompt || lib_text_compare(result.prompt, ":") != 0 ||
        lib_text_find_substring(result.text, "Command is too long.") == LIB_NULL) return 37;
    return 0;
}

lib_i32 main(void)
{
    ibmpc_product_command_context command = {
        .machine = (emulator_machine *)&command,
        .extensions = ibmpc_product_test_commands(&command)
    };
    emulator_product_monitor_provider monitor = { .context = &command };
    emulator_session_command_provider provider = { .context = &monitor };
    if (ibmpc_product_command_initialize(&command, &monitor, &provider) != LIB_STATUS_OK) return 16;
    lib_i32 status = ibmpc_product_test_check_commands(&command, provider);
    ibmpc_product_command_dispose(&command);
    return status;
}
