#include "lib/types/memory_interface.h"
#include "ibmpc-product/entry_interface.h"
#include "command_fixture.h"

static lib_u32 ibmpc_product_test_hotkey_submissions;

static lib_bool ibmpc_product_test_fixture_hotkey(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *identifier,
    emulator_session_command_result *out_result)
{
    if (context != machine || state != EMULATOR_SESSION_MACHINE_RUNNING ||
        lib_text_compare(identifier, "fixture-action") != 0) return LIB_FALSE;
    ++ibmpc_product_test_hotkey_submissions;
    out_result->request = EMULATOR_SESSION_REQUEST_PAUSE;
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
    if (provider.open) return 40;
    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_STOPPED, "help", &result);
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

static lib_i32 ibmpc_product_test_check_delivery(const kvm_base_hotkey_registry *registry,
    emulator_session_command_provider provider)
{
    static const lib_key keys[] = { 'I', 'F', 'M', 'P', 'D', 'T', 'W' };
    const lib_u8 chord = LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT;
    emulator_session_command_result result = {0};
    if (!provider.handle_window_close ||
        provider.handle_window_close(provider.context) != EMULATOR_SESSION_REQUEST_PAUSE) return 33;
    if (provider.handle_hotkey(provider.context, EMULATOR_SESSION_MACHINE_PAUSED, LIB_NULL, &result)) return 18;
    if (registry->count != sizeof(keys) / sizeof(keys[0])) return 20;
    for (lib_u32 i = 0; i < registry->count; ++i) {
        const kvm_base_hotkey_registration *binding = &registry->entries[i];
        if (binding->key != keys[i] || binding->modifiers != chord) return 26;
    }
    const kvm_base_hotkey_registration *fullscreen = &registry->entries[1];
    if (!fullscreen->on_release ||
        lib_text_compare((const char *)fullscreen->identifier, KVM_TYPES_TOGGLE_FULLSCREEN) != 0) return 26;
    const kvm_base_hotkey_registration *action = &registry->entries[6];
    if (action->on_release || !provider.handle_hotkey(provider.context, EMULATOR_SESSION_MACHINE_RUNNING,
            action->identifier, &result) || result.request != EMULATOR_SESSION_REQUEST_PAUSE ||
        ibmpc_product_test_hotkey_submissions != 1u) return 20;
    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_PAUSED, "info", &result);
    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_PAUSED, "save \"state file.bin\"", &result);
    if (ibmpc_product_test_extension_submissions != 1u || ibmpc_product_test_snapshot_submissions != 1u) return 38;
    return 0;
}

static lib_i32 ibmpc_product_test_check_help(emulator_session_command_provider provider)
{
    emulator_session_command_result result = {0};

    provider.submit_line(provider.context, EMULATOR_SESSION_MACHINE_STOPPED, "help", &result);
    if (!ibmpc_product_test_check_hotkey_order(result.text) ||
        lib_text_find_substring(result.text, "fixture action") == LIB_NULL ||
        lib_text_find_substring(result.text, "fixture App input") == LIB_NULL) return 23;
    if (provider.open) return 40;
    if (lib_text_find_substring(result.text,
            "Control your virtual machine:") == LIB_NULL ||
        !ibmpc_product_test_check_hotkey_order(result.text) ||
        lib_text_find_substring(result.text, "fixture information") == LIB_NULL ||
        lib_text_find_substring(result.text, "fixture media command") == LIB_NULL ||
        lib_text_find_substring(result.text, "save <file>") == LIB_NULL)
        return 2;
    if (lib_text_compare((const char *)result.prompt, "> ") != 0)
        return 12;
    const char *quit = lib_text_find_substring(result.text, "  exit           quit");
    const char *info = lib_text_find_substring(result.text, "fixture information");
    const char *hotkeys = lib_text_find_substring(result.text, "While the machine is running");
    if (!quit || !hotkeys || quit >= info || info >= hotkeys)
        return 3;
    return 0;
}

lib_i32 main(void)
{
    static const ibmpc_product_hotkey hotkeys[] = {
        {{"Ctrl+Alt+W", "fixture action"},
            {'W', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "fixture-action", LIB_FALSE}},
        {.help = {"Ctrl+Alt+O", "fixture App input"}}
    };
    ibmpc_product_context product = {0};
    emulator_session_command_provider provider = {0};
    const ibmpc_product_extensions extensions = {
        .command = ibmpc_product_test_commands(&product),
        .hotkey = {
            .context = &product,
            .hotkeys = hotkeys,
            .hotkey_count = sizeof(hotkeys) / sizeof(hotkeys[0]),
            .submit_hotkey = ibmpc_product_test_fixture_hotkey
        }
    };
    lib_i32 status = ibmpc_product_test_check_optional_extensions(&extensions);

    if (!status) status = ibmpc_product_test_check_registration(extensions);
    if (status) return status;
    if (ibmpc_product_initialize(&product, (emulator_machine *)&product,
            &extensions, &provider) != LIB_STATUS_OK) return 16;
    status = ibmpc_product_test_check_delivery(&product.hotkey.registry, provider);
    if (!status) status = ibmpc_product_test_check_help(provider);
    ibmpc_product_dispose(&product);
    return status;
}
