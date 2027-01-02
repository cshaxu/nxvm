#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "ibmpc-product/command_interface.h"

#include "../emulator/machine/input_probe_interface.h"

#include "../x86-debug/product/observe_probe_interface.h"
#include "ibmpc-product/command.c"

int main(void)
{
    ibmpc_product_command_context command = {.debug_active = LIB_TRUE};
    emulator_session_command_result out;
    static const struct {
        emulator_session_machine_state completed;
        x86_debug_machine_state expected;
    } states[] = {
        {EMULATOR_SESSION_MACHINE_RUNNING, X86_DEBUG_MACHINE_RUNNING},
        {EMULATOR_SESSION_MACHINE_STOPPED, X86_DEBUG_MACHINE_STOPPED},
        {EMULATOR_SESSION_MACHINE_ERROR, X86_DEBUG_MACHINE_FAULT},
        {EMULATOR_SESSION_MACHINE_RESET_COMPLETED, X86_DEBUG_MACHINE_RESET}
    };
    const lib_status failures[] = {LIB_STATUS_NO_MEMORY, LIB_STATUS_IO_ERROR};
    emulator_product_monitor_provider monitor = {.context = &command};
    const x86_debug_result failure = {.text = "Debug result", .prompt = "-",
        .prompt_ready = LIB_TRUE, .keep_active = LIB_TRUE};
    for (lib_size index = 0u; index < sizeof(failures) / sizeof(failures[0]); ++index) {
        out = (emulator_session_command_result){.request = EMULATOR_SESSION_REQUEST_RESUME};
        ibmpc_product_command_copy_debug(&command, EMULATOR_SESSION_MACHINE_PAUSED,
            &failure, failures[index], &out);
        lib_test_assert(out.text[0] == '\0' && out.arm_prompt && out.request == EMULATOR_SESSION_REQUEST_NONE);
        lib_test_assert(lib_text_compare(out.detail, "Debug result") == 0 && lib_text_compare(out.prompt, "-") == 0);
    }
    command.machine = emulator_machine_test_stopped((emulator_machine_driver){0});
    lib_test_assert(x86_debug_create(&command.debug) == LIB_STATUS_OK);
    lib_test_assert(x86_debug_open(command.debug, command.machine) == LIB_STATUS_OK);
    ibmpc_product_command_submit_line(&monitor, EMULATOR_SESSION_MACHINE_PAUSED, "?", &out);
    lib_test_assert(out.arm_prompt && lib_text_find_substring(out.detail, "assemble"));
    ibmpc_product_command_note_runtime(&monitor,
        EMULATOR_SESSION_MACHINE_RUNNING, EMULATOR_SESSION_MACHINE_PAUSED, &out);
    lib_test_assert(lib_text_compare(out.text, "Machine paused.\r\n") == 0);
    lib_test_assert(x86_debug_product_test_observed_state == X86_DEBUG_MACHINE_PAUSED && out.arm_prompt &&
        lib_text_compare(out.prompt, "-") == 0);
    command.debug_prompt[0] = ':';
    for (lib_size index = 0u; index < sizeof(states) / sizeof(states[0]); ++index) {
        ibmpc_product_command_note_runtime(&monitor,
            EMULATOR_SESSION_MACHINE_PAUSED, states[index].completed, &out);
        lib_test_assert(x86_debug_product_test_observed_state == states[index].expected && out.arm_prompt &&
            lib_text_compare(out.prompt, ":") == 0);
    }
    ibmpc_product_command_note_runtime(&monitor,
        EMULATOR_SESSION_MACHINE_RUNNING, EMULATOR_SESSION_MACHINE_RUNNING, &out);
    lib_test_assert(!out.arm_prompt && out.prompt[0] == '\0');
    x86_debug_destroy(command.debug);
    lib_test_assert(emulator_machine_destroy(command.machine) == LIB_STATUS_OK);
    return 0;
}
