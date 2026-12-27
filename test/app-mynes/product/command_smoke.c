#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "product/command_interface.h"
#include "emulator/product/monitor_interface.h"

static lib_i32 app_mynes_test_product_command_output_compare(const char *actual, const char *expected)
{
    lib_size length = lib_text_length(expected);

    if (length == 0u || expected[length - 1u] != '\n') return -1;
    --length;
    return lib_memory_compare(actual, expected, length) != 0 ||
        lib_text_compare(actual + length, "\r\n") != 0;
}

static lib_i32 app_mynes_test_product_command_monitor_output_compare(const char *actual,
    const char *expected)
{
    lib_size length = lib_text_length(expected);

    return length == 0u || expected[length - 1u] != '\n' ||
        lib_memory_compare(actual, expected, length - 1u) != 0 ||
        lib_text_compare(actual + length - 1u, "\r\n") != 0;
}

static lib_bool app_mynes_test_product_command_contains(const char *text, const char *needle)
{
    lib_size needle_length = lib_text_length(needle);

    while (*text != '\0') {
        if (lib_memory_compare(text, needle, needle_length) == 0) return LIB_TRUE;
        ++text;
    }
    return needle_length == 0u;
}

static void app_mynes_test_product_verify_stopped_startup(void)
{
    for (lib_u32 present = 0u; present < 2u; ++present) {
        app_mynes_product_command_context context;
        emulator_session_command_result result;
        app_mynes_product_command_initialize(&context, LIB_NULL, present != 0u);
        emulator_product_monitor_provider_open(&context.monitor, &result);
        lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_NONE && result.arm_prompt);
    }
}

int main(void)
{
    static const lib_u8 pause_toggle[] = "pause-toggle";
    static const lib_u8 unknown_hotkey[] = "unknown";
    app_mynes_product_command_context context;
    app_mynes_product_command_context startup_context;
    app_mynes_product_command_context loaded_context;
    app_mynes_product_command_context start_context;
    emulator_session_command_result result;
    char path_line[11u + 1025u];

    app_mynes_test_product_verify_stopped_startup();
    app_mynes_product_command_initialize(&startup_context, 0, LIB_TRUE);
    emulator_product_monitor_provider_open(&startup_context.monitor, &result);
    app_mynes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_INIT,
        EMULATOR_SESSION_MACHINE_STOPPED, &result);
    app_mynes_product_command_submit_line(&startup_context, EMULATOR_SESSION_MACHINE_STOPPED,
        "reset", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_RESET && !result.arm_prompt);
    app_mynes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_STOPPED,
        EMULATOR_SESSION_MACHINE_INIT, &result);
    lib_test_assert(result.text[0] == '\0' && !result.arm_prompt);
    app_mynes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_STOPPED,
        EMULATOR_SESSION_MACHINE_RESET_COMPLETED, &result);
    lib_test_assert(result.text[0] != '\0' && result.arm_prompt);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine reset and paused.\n") == 0);
    app_mynes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_RUNNING, &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine resumed.\n") == 0);
    app_mynes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_RUNNING,
        EMULATOR_SESSION_MACHINE_PAUSED, &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine paused.\n") == 0);
    app_mynes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_STOPPED, &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine stopped.\n") == 0);
    app_mynes_product_command_note_runtime(&startup_context, EMULATOR_SESSION_MACHINE_RUNNING,
        EMULATOR_SESSION_MACHINE_ERROR, &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine error.\n") == 0);
    app_mynes_product_command_initialize(&start_context, 0, LIB_TRUE);
    app_mynes_product_command_note_runtime(&start_context, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_RUNNING, &result);
    lib_test_assert(result.text[0] != '\0' && result.arm_prompt);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine resumed.\n") == 0);
    app_mynes_product_command_initialize(&context, 0, 0);
    emulator_product_monitor_provider_open(&context.monitor, &result);
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "Control your virtual machine:") &&
        result.arm_prompt);
    lib_test_assert(lib_text_length(result.text) >= 2u &&
        lib_memory_compare(result.text + lib_text_length(result.text) - 2u,
            "\r\n", 2u) == 0);
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "speed [standard|turbo]"));
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "start          cold-reset"));
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "debug          enter debugger"));
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "save <file>    save a running or paused machine"));
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "load <file>    load a snapshot while stopped"));
    lib_test_assert(!app_mynes_test_product_command_contains(result.text, "mem <addr> [count]"));
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "exit           quit"));
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "  Enter") &&
        app_mynes_test_product_command_contains(result.text, "Start"));
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "  Shift") &&
        app_mynes_test_product_command_contains(result.text, "Select"));
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "  Esc") &&
        app_mynes_test_product_command_contains(result.text, "Pause or Resume"));
    lib_test_assert(lib_text_compare(result.prompt, "> ") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "", &result);
    lib_test_assert(result.text[0] == '\0' && result.arm_prompt &&
        lib_text_compare(result.prompt, "> ") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "start", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Insert a cartridge before starting.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "save", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Usage: save <file>\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "save state.mns", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine is stopped; use start before save.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_PAUSED, "load", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Usage: load <file>\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_RUNNING, "load state.mns", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine is running; stop it before load.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_PAUSED, "load state.mns", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine is paused; stop it before load.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "debug", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text,
        "Pause with a cartridge before debugging.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "debug regs", &result);
    lib_test_assert(app_mynes_test_product_command_monitor_output_compare(result.text, "Unknown command.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "regs", &result);
    lib_test_assert(app_mynes_test_product_command_monitor_output_compare(result.text, "Unknown command.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "reset", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Insert a cartridge before reset.\n") == 0);
    app_mynes_product_command_initialize(&loaded_context, 0, LIB_TRUE);
    lib_test_assert(app_mynes_product_command_handle_window_close(&loaded_context) == EMULATOR_SESSION_REQUEST_PAUSE);
    lib_test_assert(app_mynes_product_command_handle_hotkey(&loaded_context, EMULATOR_SESSION_MACHINE_PAUSED,
        pause_toggle, &result));
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_NONE);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Debugger request failed.\n") == 0);
    lib_test_assert(app_mynes_product_command_handle_hotkey(&loaded_context, EMULATOR_SESSION_MACHINE_RUNNING,
        pause_toggle, &result));
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_PAUSE);
    lib_test_assert(app_mynes_product_command_handle_hotkey(&loaded_context, EMULATOR_SESSION_MACHINE_STOPPED,
        pause_toggle, &result));
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine is stopped; use start or reset.\n") == 0);
    lib_test_assert(app_mynes_product_command_handle_hotkey(&loaded_context, EMULATOR_SESSION_MACHINE_ERROR,
        pause_toggle, &result));
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text,
        "Machine has failed; exit and restart the program.\n") == 0);
    lib_test_assert(!app_mynes_product_command_handle_hotkey(&loaded_context, EMULATOR_SESSION_MACHINE_RUNNING,
        unknown_hotkey, &result));
    app_mynes_product_command_submit_line(&loaded_context, EMULATOR_SESSION_MACHINE_STOPPED, "start", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_START && !result.arm_prompt);
    app_mynes_product_command_submit_line(&loaded_context, EMULATOR_SESSION_MACHINE_STOPPED, "help", &result);
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "Control your virtual machine:"));
    app_mynes_product_command_note_runtime(&loaded_context, EMULATOR_SESSION_MACHINE_STOPPED,
        EMULATOR_SESSION_MACHINE_RESET_COMPLETED, &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine reset and paused.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_RUNNING, "pause", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_PAUSE && !result.arm_prompt);
    app_mynes_product_command_note_runtime(&context, EMULATOR_SESSION_MACHINE_RUNNING,
        EMULATOR_SESSION_MACHINE_PAUSED, &result);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_PAUSED, "stop", &result);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_STOP && !result.arm_prompt);
    app_mynes_product_command_note_runtime(&context, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_STOPPED, &result);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "pause", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine is stopped; use start or reset.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "stop", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine is stopped; use start or reset.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_ERROR, "start", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Machine has failed; exit and restart the program.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_ERROR, "help", &result);
    lib_test_assert(app_mynes_test_product_command_contains(result.text, "While the machine is running:"));
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "rom insert requires one ASCII file path.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert \"\"", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "rom insert requires one ASCII file path.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert demo.nes extra", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "rom insert requires one ASCII file path.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert \"demo game.nes\"", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Cartridge insertion failed.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert \x80", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "rom insert requires one ASCII file path.\n") == 0);
    lib_memory_copy(path_line, "rom insert ", 11u);
    lib_memory_set(path_line + 11u, 'a', 1012u);
    path_line[11u + 1012u] = '\0';
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, path_line, &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Cartridge insertion failed.\n") == 0);
    path_line[11u + 1012u] = 'a';
    path_line[11u + 1013u] = '\0';
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, path_line, &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "Command is too long.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom insert a\n", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "rom insert requires one ASCII file path.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom eject extra", &result);
    lib_test_assert(app_mynes_test_product_command_output_compare(result.text, "rom eject accepts no arguments.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "rom", &result);
    lib_test_assert(app_mynes_test_product_command_monitor_output_compare(result.text, "Unknown command.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "set mem.count 65536", &result);
    lib_test_assert(app_mynes_test_product_command_monitor_output_compare(result.text, "Unknown command.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "set disasm.count 0x10000", &result);
    lib_test_assert(app_mynes_test_product_command_monitor_output_compare(result.text, "Unknown command.\n") == 0);
    emulator_product_monitor_provider_reject_line(&context.monitor, &result);
    lib_test_assert(app_mynes_test_product_command_monitor_output_compare(result.text, "Command is too long.\n") == 0);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "exit", &result);
    lib_test_assert(result.exit_requested && !result.arm_prompt);
    app_mynes_product_command_submit_line(&context, EMULATOR_SESSION_MACHINE_STOPPED, "unknown", &result);
    lib_test_assert(app_mynes_test_product_command_monitor_output_compare(result.text, "Unknown command.\n") == 0);
    return 0;
}
