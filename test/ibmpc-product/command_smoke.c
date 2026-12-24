#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "kvm/types/event_interface.h"
#include "ibmpc-product/entry_interface.h"

static lib_u32 ibmpc_product_test_extension_submissions;
static lib_u32 ibmpc_product_test_snapshot_submissions;
static lib_u32 ibmpc_product_test_hotkey_submissions;

static lib_bool ibmpc_product_test_fixture_hotkey(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *identifier,
    emulator_session_command_result *out)
{
    if (context != machine || state != EMULATOR_SESSION_MACHINE_RUNNING ||
        lib_text_compare(identifier, "fixture-action") != 0) return LIB_FALSE;
    ++ibmpc_product_test_hotkey_submissions;
    out->request = EMULATOR_SESSION_REQUEST_PAUSE;
    return LIB_TRUE;
}

static lib_bool ibmpc_product_test_capture_input(void *context, const kvm_types_input_event *event)
{
    *(kvm_types_input_event *)context = *event;
    return LIB_TRUE;
}

static lib_bool ibmpc_product_test_check_hotkey_order(const char *text)
{
    for (const char *key = "IFMPDT"; *key; ++key) {
        text = lib_text_find_substring(text, "  Ctrl+Alt+");
        if (text == LIB_NULL) return LIB_FALSE;
        text += sizeof("  Ctrl+Alt+") - 1u;
        if (*text++ != *key) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool ibmpc_product_test_check_chords(const kvm_base_hotkey_registry *registry)
{
    kvm_base_hotkey_matcher matcher;
    kvm_types_input_event key = { .type = KVM_TYPES_EVENT_KEY,
        .data.key = { .key = LIB_KEY_ENTER, .scan_code = 0x1c, .pressed = LIB_TRUE,
            .modifiers = LIB_KEY_MODIFIER_ALT } };
    kvm_base_hotkey_matcher_initialize(&matcher, registry);
    kvm_types_input_event received = {0};
    lib_bool ok = kvm_base_hotkey_matcher_submit(&matcher, &key, ibmpc_product_test_capture_input, &received, LIB_TRUE) &&
        received.type == KVM_TYPES_EVENT_KEY && received.data.key.key == LIB_KEY_ENTER;
    key.data.key.key = 'F';
    key.data.key.scan_code = 0x21;
    key.data.key.modifiers |= LIB_KEY_MODIFIER_CONTROL;
    ok = ok && kvm_base_hotkey_matcher_submit(&matcher, &key, ibmpc_product_test_capture_input, &received, LIB_TRUE) &&
        received.type == KVM_TYPES_EVENT_KEY && received.data.key.key == LIB_KEY_ENTER;
    key.data.key.pressed = LIB_FALSE;
    ok = ok && kvm_base_hotkey_matcher_submit(&matcher, &key, ibmpc_product_test_capture_input, &received, LIB_TRUE) &&
        received.type == KVM_TYPES_EVENT_HOTKEY &&
        lib_text_compare((const char *)received.data.hotkey.identifier, KVM_TYPES_TOGGLE_FULLSCREEN) == 0;
    kvm_base_hotkey_matcher_discard(&matcher);
    return ok;
}

static lib_bool ibmpc_product_test_fixture_dispatch_hotkey(void *context, const kvm_types_input_event *event)
{
    const emulator_session_command_provider *provider = context;
    emulator_session_command_result result = {0};

    return event->type == KVM_TYPES_EVENT_HOTKEY &&
        provider->handle_hotkey(provider->context, EMULATOR_SESSION_MACHINE_RUNNING,
            event->data.hotkey.identifier, &result) &&
        result.request == EMULATOR_SESSION_REQUEST_PAUSE;
}

static lib_bool ibmpc_product_test_fixture_extension(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out)
{
    (void)context;
    (void)machine;
    (void)state;
    ++ibmpc_product_test_extension_submissions;
    if (lib_text_compare(name, "info") == 0 && arguments->count == 0u)
        (void)lib_c_snprintf((char *)out->text, sizeof(out->text),
            "Fixture information.\r\n");
    else if (lib_text_compare(name, "floppy") == 0 && arguments->count == 3u &&
        lib_text_compare(arguments->values[0], "insert") == 0 &&
        lib_text_compare(arguments->values[1], "direct") == 0 &&
        lib_text_compare(arguments->values[2], "disk image.img") == 0)
        (void)lib_c_snprintf((char *)out->text, sizeof(out->text),
            "Fixture floppy extension.\r\n");
    else
        return LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool ibmpc_product_test_fixture_snapshot(void *context, emulator_machine *machine,
    emulator_product_monitor_command command, emulator_session_machine_state state,
    const emulator_product_monitor_arguments *arguments, emulator_session_command_result *out)
{
    (void)context;
    (void)machine;
    (void)state;
    ++ibmpc_product_test_snapshot_submissions;
    if (arguments->count != 1u || lib_text_compare(arguments->values[0], "state file.bin") != 0)
        return LIB_FALSE;
    if (command == EMULATOR_PRODUCT_MONITOR_COMMAND_SAVE)
        (void)lib_c_snprintf((char *)out->text, sizeof(out->text),
            "Fixture saved snapshot.\r\n");
    else if (command == EMULATOR_PRODUCT_MONITOR_COMMAND_LOAD)
        (void)lib_c_snprintf((char *)out->text, sizeof(out->text),
            "Fixture loaded snapshot.\r\n");
    else return LIB_FALSE;
    out->arm_prompt = LIB_TRUE;
    return LIB_TRUE;
}

static lib_i32 ibmpc_product_test_check_optional_extensions(const ibmpc_product_extensions *extensions)
{
    ibmpc_product_context unsupported = {0};
    emulator_session_command_provider provider = {0};
    emulator_session_command_result result = {0};
    ibmpc_product_extensions conflicting = *extensions;

    conflicting.hotkey.submit_hotkey = LIB_NULL;
    if (ibmpc_product_initialize(&unsupported, (emulator_machine *)&unsupported,
            &conflicting, &provider) != LIB_STATUS_INVALID_ARGUMENT || provider.context != LIB_NULL)
        return 34;
    conflicting.hotkey.hotkeys = &extensions->hotkey.hotkeys[1];
    conflicting.hotkey.hotkey_count = 1u;
    if (ibmpc_product_initialize(&unsupported, (emulator_machine *)&unsupported,
            &conflicting, &provider) != LIB_STATUS_OK) return 35;
    ibmpc_product_dispose(&unsupported);
    if (ibmpc_product_initialize(&unsupported,
            (emulator_machine *)&unsupported,
            LIB_NULL, &provider) != LIB_STATUS_OK) return 14;
    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_STOPPED,
        "load \"state file.bin\"", &result);
    if (lib_text_find_substring(result.text, "Feature not implemented.") == LIB_NULL ||
        !result.arm_prompt) return 15;
    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_STOPPED,
        "floppy eject", &result);
    if (lib_text_find_substring(result.text, "Unknown command.") == LIB_NULL) return 36;
    provider.open(provider.context, &result);
    if (lib_text_find_substring(result.text, "floppy") != LIB_NULL ||
        lib_text_find_substring(result.text, "Ctrl+Alt+W") != LIB_NULL ||
        lib_text_find_substring(result.text, "Ctrl+Alt+O") != LIB_NULL) return 19;
    ibmpc_product_dispose(&unsupported);
    return 0;
}

static lib_i32 ibmpc_product_test_check_registration(ibmpc_product_extensions conflicting)
{
    ibmpc_product_context unsupported = {0};
    emulator_session_command_provider provider = {0};
    ibmpc_product_hotkey conflict = conflicting.hotkey.hotkeys[0];

    conflicting.hotkey.hotkeys = &conflict;
    conflicting.hotkey.hotkey_count = 1u;
    conflict.registration.key = 'D';
    if (ibmpc_product_initialize(&unsupported, (emulator_machine *)&unsupported,
            &conflicting, &provider) != LIB_STATUS_INVALID_STATE) return 21;
    conflict.registration = (kvm_base_hotkey_registration){
        'W', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "pause-toggle", LIB_FALSE};
    if (ibmpc_product_initialize(&unsupported, (emulator_machine *)&unsupported,
            &conflicting, &provider) != LIB_STATUS_INVALID_STATE) return 22;
    lib_memory_set(conflict.registration.identifier, 'X', sizeof(conflict.registration.identifier));
    if (ibmpc_product_initialize(&unsupported, (emulator_machine *)&unsupported,
            &conflicting, &provider) != LIB_STATUS_INVALID_ARGUMENT) return 31;
    conflict.registration.identifier[0] = 0;
    if (ibmpc_product_initialize(&unsupported, (emulator_machine *)&unsupported,
            &conflicting, &provider) != LIB_STATUS_INVALID_ARGUMENT) return 32;
    return 0;
}

static lib_i32 ibmpc_product_test_check_delivery(ibmpc_product_context *command, emulator_session_command_provider provider)
{
    kvm_base_hotkey_matcher matcher;

    if (!provider.handle_window_close ||
        provider.handle_window_close(provider.context) != EMULATOR_SESSION_REQUEST_PAUSE) return 33;
    kvm_base_hotkey_matcher_initialize(&matcher, &command->hotkey.registry);
    const lib_bool delivered = kvm_base_hotkey_matcher_submit(&matcher,
        &(kvm_types_input_event){.type = KVM_TYPES_EVENT_KEY, .data.key = {.key = 'W',
            .modifiers = LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, .pressed = LIB_TRUE}},
        ibmpc_product_test_fixture_dispatch_hotkey, &provider, LIB_TRUE);
    kvm_base_hotkey_matcher_discard(&matcher);
    if (!delivered || ibmpc_product_test_hotkey_submissions != 1u || command->hotkey.registry.count != 7u) return 20;
    return 0;
}

static lib_i32 ibmpc_product_test_check_help(ibmpc_product_context *command, emulator_session_command_provider provider)
{
    emulator_session_command_result result = {0};

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_STOPPED, "help", &result);
    if (!ibmpc_product_test_check_hotkey_order(result.text) ||
        lib_text_find_substring(result.text, "fixture action") == LIB_NULL ||
        lib_text_find_substring(result.text, "fixture App input") == LIB_NULL) return 23;
    if (!ibmpc_product_test_check_chords(&command->hotkey.registry)) return 26;
    provider.open(provider.context, &result);
    if (lib_text_find_substring(result.text,
            "Control your virtual machine:") == LIB_NULL ||
        !ibmpc_product_test_check_hotkey_order(result.text) ||
        lib_text_find_substring(result.text, "fixture information") == LIB_NULL ||
        lib_text_find_substring(result.text, "fixture media command") == LIB_NULL ||
        lib_text_find_substring(result.text, "save <file>") == LIB_NULL)
        return 2;
    if (lib_text_compare((const char *)result.prompt, "> ") != 0)
        return 12;
    if (lib_text_find_substring(result.text, "  exit           quit") >=
            lib_text_find_substring(result.text, "fixture information") ||
        lib_text_find_substring(result.text, "fixture information") >=
            lib_text_find_substring(result.text, "While the machine is running"))
        return 3;
    return 0;
}

static lib_i32 ibmpc_product_test_check_commands(ibmpc_product_context *command, emulator_session_command_provider provider)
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
    if (provider.handle_hotkey(provider.context, EMULATOR_SESSION_MACHINE_PAUSED,
            LIB_NULL, &result)) return 18;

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
    command->command.debug_active = LIB_TRUE;
    command->command.debug_prompt[0] = ':';
    provider.reject_line(provider.context, &result);
    if (!result.arm_prompt || lib_text_compare(result.prompt, ":") != 0 ||
        lib_text_find_substring(result.text, "Command is too long.") == LIB_NULL) return 37;
    return 0;
}

lib_i32 main(void)
{
    static const emulator_product_help_row help_rows[] = {
        {"info", "fixture information"},
        {"floppy eject", "fixture media command"}};
    static const ibmpc_product_hotkey hotkeys[] = {
        {{"Ctrl+Alt+W", "fixture action"},
            {'W', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "fixture-action", LIB_FALSE}},
        {.help = {"Ctrl+Alt+O", "fixture App input"}}
    };
    ibmpc_product_context command = {0};
    emulator_session_command_provider provider = {0};
    const ibmpc_product_extensions extensions = {
        .command = {
            .context = &command,
            .submit = ibmpc_product_test_fixture_extension,
            .submit_snapshot = ibmpc_product_test_fixture_snapshot,
            .help = {help_rows, sizeof(help_rows) / sizeof(help_rows[0])}
        },
        .hotkey = {
            .context = &command,
            .hotkeys = hotkeys,
            .hotkey_count = sizeof(hotkeys) / sizeof(hotkeys[0]),
            .submit_hotkey = ibmpc_product_test_fixture_hotkey
        }
    };
    lib_i32 status = ibmpc_product_test_check_optional_extensions(&extensions);

    if (!status) status = ibmpc_product_test_check_registration(extensions);
    if (status) return status;
    if (ibmpc_product_initialize(&command, (emulator_machine *)&command,
            &extensions, &provider) != LIB_STATUS_OK) return 16;
    status = ibmpc_product_test_check_delivery(&command, provider);
    if (!status) status = ibmpc_product_test_check_help(&command, provider);
    if (!status) status = ibmpc_product_test_check_commands(&command, provider);
    ibmpc_product_dispose(&command);
    if (!status) lib_c_printf("X86 Product command policy: OK\n");
    return status;
}
