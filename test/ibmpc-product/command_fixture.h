#ifndef IBMPC_PRODUCT_TEST_COMMAND_FIXTURE_H
#define IBMPC_PRODUCT_TEST_COMMAND_FIXTURE_H

#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-product/command_extensions_interface.h"

static lib_u32 ibmpc_product_test_extension_submissions;
static lib_u32 ibmpc_product_test_snapshot_submissions;

static lib_bool ibmpc_product_test_fixture_extension(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result)
{
    if (context != machine) return LIB_FALSE;
    (void)state;
    ++ibmpc_product_test_extension_submissions;
    if (lib_text_compare(name, "info") == 0 && arguments->count == 0u)
        (void)lib_c_snprintf((char *)out_result->text, sizeof(out_result->text),
            "Fixture information.\r\n");
    else if (lib_text_compare(name, "floppy") == 0 && arguments->count == 3u &&
        lib_text_compare(arguments->values[0], "insert") == 0 &&
        lib_text_compare(arguments->values[1], "direct") == 0 &&
        lib_text_compare(arguments->values[2], "disk image.img") == 0)
        (void)lib_c_snprintf((char *)out_result->text, sizeof(out_result->text),
            "Fixture floppy extension.\r\n");
    else
        return LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool ibmpc_product_test_fixture_snapshot(void *context, emulator_machine *machine,
    emulator_product_monitor_command command, emulator_session_machine_state state,
    const emulator_product_monitor_arguments *arguments, emulator_session_command_result *out_result)
{
    if (context != machine) return LIB_FALSE;
    (void)state;
    ++ibmpc_product_test_snapshot_submissions;
    if (arguments->count != 1u || lib_text_compare(arguments->values[0], "state file.bin") != 0)
        return LIB_FALSE;
    if (command == EMULATOR_PRODUCT_MONITOR_COMMAND_SAVE)
        (void)lib_c_snprintf((char *)out_result->text, sizeof(out_result->text),
            "Fixture saved snapshot.\r\n");
    else if (command == EMULATOR_PRODUCT_MONITOR_COMMAND_LOAD)
        (void)lib_c_snprintf((char *)out_result->text, sizeof(out_result->text),
            "Fixture loaded snapshot.\r\n");
    else return LIB_FALSE;
    out_result->arm_prompt = LIB_TRUE;
    return LIB_TRUE;
}

static ibmpc_product_command_extensions ibmpc_product_test_commands(void *context)
{
    static const emulator_product_help_row help_rows[] = {
        {"info", "fixture information"},
        {"floppy eject", "fixture media command"}};
    return (ibmpc_product_command_extensions){
        .context = context,
        .submit = ibmpc_product_test_fixture_extension,
        .submit_snapshot = ibmpc_product_test_fixture_snapshot,
        .help = {help_rows, sizeof(help_rows) / sizeof(help_rows[0])}
    };
}

#endif
