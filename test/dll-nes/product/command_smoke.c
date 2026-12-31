#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "product/command_interface.h"
#include "emulator/product/monitor_interface.h"

static void dll_nes_test_product_verify_debug_commands(void)
{
    static const char *const rejected[] = {"set mem.count 2", "set disasm.count 3"};
    dll_nes_product_command_context context;
    emulator_session_command_result result;

    /* Only handle presence is required. Rejected syntax never requests machine work. */
    dll_nes_product_command_initialize(&context, (emulator_machine *)&context, LIB_TRUE);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_PAUSED, "debug", &result);
    lib_test_assert(context.debug_active);
    for (lib_size i = 0; i < sizeof(rejected) / sizeof(rejected[0]); ++i) {
        dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_PAUSED, rejected[i], &result);
        lib_test_assert(lib_text_compare(result.text, "Unknown debug command; enter debug help.") == 0);
        lib_test_assert(result.arm_prompt && !result.exit_requested && result.request == EMULATOR_SESSION_REQUEST_NONE);
        lib_test_assert(lib_text_compare(result.prompt, "-") == 0);
    }
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_RUNNING, "q", &result);
    lib_test_assert(!context.debug_active);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_RUNNING, "debug", &result);
    lib_test_assert(lib_text_compare(result.text, "Pause with a cartridge before debugging.\r\n") == 0);
}

static void dll_nes_test_product_verify_stopped_startup(void)
{
    for (lib_u32 present = 0u; present < 2u; ++present) {
        dll_nes_product_command_context context;
        emulator_session_command_result result;
        dll_nes_product_command_initialize(&context, LIB_NULL, present != 0u);
        emulator_product_monitor_provider_open(&context.monitor, &result);
        lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_NONE && result.arm_prompt);
    }
}

int main(void)
{
    dll_nes_product_command_context context;
    dll_nes_product_command_context startup_context;
    dll_nes_product_command_context loaded_context;
    dll_nes_product_command_context start_context;
    emulator_session_command_result result;
    char path_line[11u + 1025u];

    dll_nes_test_product_verify_stopped_startup();
    dll_nes_test_product_verify_debug_commands();
    dll_nes_product_command_initialize(&startup_context, 0, LIB_TRUE);
    emulator_product_monitor_provider_open(&startup_context.monitor, &result);
    dll_nes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_INIT,
        EMULATOR_SESSION_MACHINE_STOPPED, &result);
    dll_nes_product_command_submit_line(&startup_context, EMULATOR_SESSION_MACHINE_STOPPED,
        "reset", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_RESET && !result.arm_prompt);
    dll_nes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_STOPPED,
        EMULATOR_SESSION_MACHINE_INIT, &result);
    lib_test_assert(result.text[0] == '\0' && !result.arm_prompt);
    dll_nes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_STOPPED,
        EMULATOR_SESSION_MACHINE_RESET_COMPLETED, &result);
    lib_test_assert(result.text[0] != '\0' && result.arm_prompt);
    lib_test_assert(lib_text_compare(result.text, "Machine reset and paused.\r\n") == 0);
    dll_nes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_RUNNING, &result);
    lib_test_assert(lib_text_compare(result.text, "Machine resumed.\r\n") == 0);
    dll_nes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_RUNNING,
        EMULATOR_SESSION_MACHINE_PAUSED, &result);
    lib_test_assert(lib_text_compare(result.text, "Machine paused.\r\n") == 0);
    dll_nes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_STOPPED, &result);
    lib_test_assert(lib_text_compare(result.text, "Machine stopped.\r\n") == 0);
    dll_nes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_RUNNING,
        EMULATOR_SESSION_MACHINE_ERROR, &result);
    lib_test_assert(lib_text_compare(result.text, "Machine error.\r\n") == 0);
    dll_nes_product_command_initialize(&start_context, 0, LIB_TRUE);
    dll_nes_product_command_note_runtime(&start_context, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_RUNNING, &result);
    lib_test_assert(result.text[0] != '\0' && result.arm_prompt);
    lib_test_assert(lib_text_compare(result.text, "Machine resumed.\r\n") == 0);
    dll_nes_product_command_initialize(&context, 0, 0);
    emulator_product_monitor_provider_open(&context.monitor, &result);
    lib_test_assert(lib_text_find_substring(result.text, "Control your virtual machine:") &&
        result.arm_prompt);
    lib_test_assert(lib_text_length(result.text) >= 2u &&
        lib_memory_compare(result.text + lib_text_length(result.text) - 2u,
            "\r\n", 2u) == 0);
    lib_test_assert(lib_text_find_substring(result.text, "speed [standard|turbo]"));
    lib_test_assert(lib_text_find_substring(result.text, "start          cold-reset"));
    lib_test_assert(lib_text_find_substring(result.text, "debug          enter debugger"));
    lib_test_assert(lib_text_find_substring(result.text, "save <file>    save a running or paused machine"));
    lib_test_assert(lib_text_find_substring(result.text, "load <file>    load a snapshot while stopped"));
    lib_test_assert(!lib_text_find_substring(result.text, "mem <addr> [count]"));
    lib_test_assert(lib_text_find_substring(result.text, "exit           quit"));
    lib_test_assert(lib_text_find_substring(result.text, "  Enter") &&
        lib_text_find_substring(result.text, "Start"));
    lib_test_assert(lib_text_find_substring(result.text, "  Shift") &&
        lib_text_find_substring(result.text, "Select"));
    lib_test_assert(lib_text_find_substring(result.text, "  Esc") &&
        lib_text_find_substring(result.text, "Pause or Resume"));
    lib_test_assert(lib_text_compare(result.prompt, "> ") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "", &result);
    lib_test_assert(result.text[0] == '\0' && result.arm_prompt &&
        lib_text_compare(result.prompt, "> ") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "start", &result);
    lib_test_assert(lib_text_compare(result.text, "Insert a cartridge before starting.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "save", &result);
    lib_test_assert(lib_text_compare(result.text, "Usage: save <file>\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "save state.mns", &result);
    lib_test_assert(lib_text_compare(result.text, "Machine is stopped; use start before save.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_PAUSED, "load", &result);
    lib_test_assert(lib_text_compare(result.text, "Usage: load <file>\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_RUNNING, "load state.mns", &result);
    lib_test_assert(lib_text_compare(result.text, "Machine is running; stop it before load.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_PAUSED, "load state.mns", &result);
    lib_test_assert(lib_text_compare(result.text, "Machine is paused; stop it before load.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "debug", &result);
    lib_test_assert(lib_text_compare(result.text,
        "Pause with a cartridge before debugging.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "debug regs", &result);
    lib_test_assert(lib_text_compare(result.text, "Unknown command.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "regs", &result);
    lib_test_assert(lib_text_compare(result.text, "Unknown command.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "reset", &result);
    lib_test_assert(lib_text_compare(result.text, "Insert a cartridge before reset.\r\n") == 0);
    dll_nes_product_command_initialize(&loaded_context, 0, LIB_TRUE);
    lib_test_assert(dll_nes_product_command_handle_window_close(&loaded_context) == EMULATOR_SESSION_REQUEST_PAUSE);
    lib_test_assert(emulator_product_monitor_request_lifecycle(&loaded_context.monitor,
        EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME, EMULATOR_SESSION_MACHINE_PAUSED, &result));
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_NONE);
    lib_test_assert(lib_text_compare(result.text, "Debugger request failed.\r\n") == 0);
    dll_nes_product_command_submit_line(&loaded_context, EMULATOR_SESSION_MACHINE_STOPPED, "start", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_START && !result.arm_prompt);
    dll_nes_product_command_submit_line(&loaded_context, EMULATOR_SESSION_MACHINE_STOPPED, "help", &result);
    lib_test_assert(lib_text_find_substring(result.text, "Control your virtual machine:"));
    dll_nes_product_command_note_runtime(&loaded_context, EMULATOR_SESSION_MACHINE_STOPPED,
        EMULATOR_SESSION_MACHINE_RESET_COMPLETED, &result);
    lib_test_assert(lib_text_compare(result.text, "Machine reset and paused.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_RUNNING, "pause", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_PAUSE && !result.arm_prompt);
    dll_nes_product_command_note_runtime(&context, EMULATOR_SESSION_MACHINE_RUNNING,
        EMULATOR_SESSION_MACHINE_PAUSED, &result);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_PAUSED, "stop", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_STOP && !result.arm_prompt);
    dll_nes_product_command_note_runtime(&context, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_STOPPED, &result);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "pause", &result);
    lib_test_assert(lib_text_compare(result.text, "Machine is stopped; use start or reset.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "stop", &result);
    lib_test_assert(lib_text_compare(result.text, "Machine is stopped; use start or reset.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_ERROR, "start", &result);
    lib_test_assert(lib_text_compare(result.text, "Machine has failed; exit and restart the program.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_ERROR, "help", &result);
    lib_test_assert(lib_text_find_substring(result.text, "While the machine is running:"));
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert", &result);
    lib_test_assert(lib_text_compare(result.text, "rom insert requires one ASCII file path.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert \"\"", &result);
    lib_test_assert(lib_text_compare(result.text, "rom insert requires one ASCII file path.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert demo.nes extra", &result);
    lib_test_assert(lib_text_compare(result.text, "rom insert requires one ASCII file path.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert \"demo game.nes\"", &result);
    lib_test_assert(lib_text_compare(result.text, "Cartridge insertion failed.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert \x80", &result);
    lib_test_assert(lib_text_compare(result.text, "rom insert requires one ASCII file path.\r\n") == 0);
    lib_memory_copy(path_line, "rom insert ", 11u);
    lib_memory_set(path_line + 11u, 'a', 1012u);
    path_line[11u + 1012u] = '\0';
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, path_line, &result);
    lib_test_assert(lib_text_compare(result.text, "Cartridge insertion failed.\r\n") == 0);
    path_line[11u + 1012u] = 'a';
    path_line[11u + 1013u] = '\0';
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, path_line, &result);
    lib_test_assert(lib_text_compare(result.text, "Command is too long.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert a\n", &result);
    lib_test_assert(lib_text_compare(result.text, "rom insert requires one ASCII file path.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom eject extra", &result);
    lib_test_assert(lib_text_compare(result.text, "rom eject accepts no arguments.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom", &result);
    lib_test_assert(lib_text_compare(result.text, "Unknown command.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "set mem.count 65536", &result);
    lib_test_assert(lib_text_compare(result.text, "Unknown command.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "set disasm.count 0x10000", &result);
    lib_test_assert(lib_text_compare(result.text, "Unknown command.\r\n") == 0);
    emulator_product_monitor_provider_reject_line(&context.monitor, &result);
    lib_test_assert(lib_text_compare(result.text, "Command is too long.\r\n") == 0);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "exit", &result);
    lib_test_assert(result.exit_requested && !result.arm_prompt);
    dll_nes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "unknown", &result);
    lib_test_assert(lib_text_compare(result.text, "Unknown command.\r\n") == 0);
    return 0;
}
