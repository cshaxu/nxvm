#include "ibmpc-product/floppy_interface.h"
#include "lib/base/text_interface.h"
#include "lib/storage/mode_interface.h"
#include "lib/types/file_interface.h"

static const char *ibmpc_product_floppy_change(emulator_machine *machine,
    emulator_session_machine_state state,
    const emulator_product_monitor_arguments *arguments)
{
    lib_storage_medium_mode mode;
    const char *const *values = arguments->values;

    if (state == EMULATOR_SESSION_MACHINE_ERROR)
        return "Machine has failed; exit and restart the program.";
    if (state == EMULATOR_SESSION_MACHINE_RUNNING)
        return "Cannot change floppy media now.";
    if (arguments->count == 1u && lib_base_text_ascii_equal(values[0], "eject")) {
        return emulator_machine_set_removable_media(machine, LIB_NULL,
                LIB_STORAGE_MEDIUM_OVERLAY) ? "Floppy ejected." : "Cannot eject floppy.";
    }
    if (arguments->count != 3u || !lib_base_text_ascii_equal(values[0], "insert") ||
        *values[2] == '\0') goto usage;
    if (!lib_storage_mode_parse(values[1], LIB_TRUE, &mode)) goto usage;
    return emulator_machine_set_removable_media(machine, values[2], mode) ?
        "Floppy inserted." : "Cannot insert floppy.";
usage:
    return "Usage: floppy insert <readonly|direct|overlay> <image> | eject";
}

static lib_bool ibmpc_product_floppy_submit(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result)
{
    (void)context;
    if (!lib_base_text_ascii_equal(name, "floppy")) return LIB_FALSE;
    (void)lib_c_snprintf(out_result->text, sizeof(out_result->text), "%s\r\n",
        ibmpc_product_floppy_change(machine, state, arguments));
    out_result->arm_prompt = LIB_TRUE;
    return LIB_TRUE;
}

static const emulator_product_help_row ibmpc_product_floppy_help[] = {
    {"floppy insert <mode> <image>", "insert drive A media while stopped/paused"},
    {"floppy eject", "eject drive A media while stopped/paused"}
};

_Static_assert(sizeof(ibmpc_product_floppy_help) / sizeof(ibmpc_product_floppy_help[0]) ==
    IBMPC_PRODUCT_FLOPPY_HELP_COUNT, "drive A help count");

const ibmpc_product_command_extensions ibmpc_product_floppy = {
    .submit = ibmpc_product_floppy_submit,
    .help = {ibmpc_product_floppy_help,
        IBMPC_PRODUCT_FLOPPY_HELP_COUNT}
};
