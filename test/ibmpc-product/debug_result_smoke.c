#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "ibmpc-product/command_interface.h"

static lib_status ibmpc_product_test_result_status;
static lib_bool ibmpc_product_test_result_ready;
static x86_debug_machine_state ibmpc_product_test_observed_state;

static lib_status ibmpc_product_test_result_value(x86_debug_result *out_result)
{
    *out_result = (x86_debug_result){.text = "Debug result", .prompt = "-",
        .prompt_ready = ibmpc_product_test_result_ready, .keep_active = LIB_TRUE};
    return ibmpc_product_test_result_status;
}

static lib_status ibmpc_product_test_submit(x86_debug *debug, const char *line, x86_debug_result *out_result)
{ (void)debug; (void)line; return ibmpc_product_test_result_value(out_result); }
static lib_status ibmpc_product_test_observe(x86_debug *debug, x86_debug_machine_state state,
    lib_status status, x86_debug_result *out_result)
{
    (void)debug;
    lib_test_assert(status == LIB_STATUS_OK);
    ibmpc_product_test_observed_state = state;
    return ibmpc_product_test_result_value(out_result);
}

#define x86_debug_submit_line ibmpc_product_test_submit
#define x86_debug_observe_machine ibmpc_product_test_observe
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
    ibmpc_product_test_result_ready = LIB_TRUE;
    for (lib_size index = 0u; index < sizeof(failures) / sizeof(failures[0]); ++index) {
        ibmpc_product_test_result_status = failures[index];
        for (lib_u32 runtime = 0u; runtime < 2u; ++runtime) {
            out = (emulator_session_command_result){.request = EMULATOR_SESSION_REQUEST_RESUME};
            if (runtime)
                ibmpc_product_command_note_runtime(&monitor,
                    EMULATOR_SESSION_MACHINE_RUNNING, EMULATOR_SESSION_MACHINE_PAUSED, &out);
            else
                ibmpc_product_command_submit_line(&monitor,
                    EMULATOR_SESSION_MACHINE_PAUSED, "r", &out);
            lib_test_assert(out.text[0] == '\0' && out.arm_prompt &&
                out.request == EMULATOR_SESSION_REQUEST_NONE);
            lib_test_assert(lib_text_compare(out.detail, "Debug result") == 0 &&
                lib_text_compare(out.prompt, "-") == 0);
        }
    }
    ibmpc_product_test_result_status = LIB_STATUS_OK;
    ibmpc_product_test_result_ready = LIB_FALSE;
    ibmpc_product_command_note_runtime(&monitor,
        EMULATOR_SESSION_MACHINE_RUNNING, EMULATOR_SESSION_MACHINE_PAUSED, &out);
    lib_test_assert(lib_text_compare(out.text, "Machine paused.\r\n") == 0);
    lib_test_assert(ibmpc_product_test_observed_state == X86_DEBUG_MACHINE_PAUSED && out.arm_prompt &&
        lib_text_compare(out.prompt, "-") == 0);
    command.debug_prompt[0] = ':';
    for (lib_size index = 0u; index < sizeof(states) / sizeof(states[0]); ++index) {
        ibmpc_product_command_note_runtime(&monitor,
            EMULATOR_SESSION_MACHINE_PAUSED, states[index].completed, &out);
        lib_test_assert(ibmpc_product_test_observed_state == states[index].expected && out.arm_prompt &&
            lib_text_compare(out.prompt, ":") == 0);
    }
    ibmpc_product_command_note_runtime(&monitor,
        EMULATOR_SESSION_MACHINE_RUNNING, EMULATOR_SESSION_MACHINE_RUNNING, &out);
    lib_test_assert(!out.arm_prompt && out.prompt[0] == '\0');
    return 0;
}
