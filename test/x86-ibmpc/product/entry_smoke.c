#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "kvm/base/hotkey_interface.h"
#include "emulator/product/composition_interface.h"
#include "x86-ibmpc/product/entry_interface.h"

struct fixture_product { lib_bool live; };

static struct fixture_product fixture;
static lib_u32 failure;
static lib_u32 created;
static lib_u32 destroyed;
static lib_u32 disposed, title_calls, status_calls;
static const char *received_banner;
static const emulator_product_help_row fixture_hotkey = {"Ctrl+Alt+W", "fixture hotkey"};

static lib_status fixture_bind(void *machine, emulator_machine *emulator)
{
    (void)machine;
    (void)emulator;
    return LIB_STATUS_OK;
}

static lib_status fixture_destroy(void *machine)
{
    (void)machine;
    ++destroyed;
    return LIB_STATUS_OK;
}

lib_bool emulator_session_enqueue_presentation_event(void *context,
    const emulator_presentation_event *event)
{
    (void)context;
    (void)event;
    return LIB_TRUE;
}

lib_status x86_ibmpc_product_command_provider_initialize(x86_ibmpc_product_command_context *command,
    emulator_machine *machine,
    const x86_ibmpc_product_command_extensions *extensions,
    emulator_session_command_provider *provider)
{
    (void)machine;
    (void)extensions;
    (void)provider;
    command->monitor.hotkeys = (emulator_product_help_map){&fixture_hotkey, 1u};
    command->hotkey_registry.count = 1u;
    command->hotkey_registry.entries[0].key = 'W';
    if (failure == 3u) return LIB_STATUS_INTERNAL_ERROR;
    if (failure == 4u) return LIB_STATUS_INVALID_STATE;
    return LIB_STATUS_OK;
}

lib_bool emulator_session_run(emulator_session *session)
{
    (void)session;
    return LIB_TRUE;
}

static emulator_session_machine_state app_mapping(void *context, emulator_machine_state state)
{
    (void)context;
    (void)state;
    return EMULATOR_SESSION_MACHINE_ERROR;
}

static lib_bool pc_mapping(const emulator_product_machine *machine)
{
    static const emulator_session_machine_state expected[] = {
        [EMULATOR_MACHINE_STOPPED] = EMULATOR_SESSION_MACHINE_STOPPED,
        [EMULATOR_MACHINE_STARTING] = EMULATOR_SESSION_MACHINE_INIT,
        [EMULATOR_MACHINE_RUNNING] = EMULATOR_SESSION_MACHINE_RUNNING,
        [EMULATOR_MACHINE_PAUSED] = EMULATOR_SESSION_MACHINE_PAUSED,
        [EMULATOR_MACHINE_ERROR] = EMULATOR_SESSION_MACHINE_ERROR,
        [EMULATOR_MACHINE_RESET_COMPLETED] = EMULATOR_SESSION_MACHINE_RESET_COMPLETED
    };
    if (!machine->map_state || machine->state_context) return LIB_FALSE;
    for (lib_size i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i)
        if (machine->map_state(machine->state_context, (emulator_machine_state)i) != expected[i])
            return LIB_FALSE;
    return LIB_TRUE;
}

lib_i32 emulator_product_run(const emulator_product_definition *definition)
{
    struct fixture_product product = {0};
    emulator_session_options session_options = {0};
    const kvm_session_options *kvm = &session_options.presentation.kvm;

    if (definition == LIB_NULL || definition->configure == LIB_NULL) return 1;
    if (lib_text_compare(definition->build_timestamp, "fixture") != 0) return 1;
    if (!pc_mapping(&definition->machine)) return 1;
    received_banner = definition->banner;
    ++created;
    if (failure == 1u) {
        ++destroyed;
        return 1;
    }
    if (failure == 2u || failure == 5u) return 1;
    fixture.live = LIB_TRUE;
    if (definition->configure(definition->context, (emulator_machine *)&product,
            &session_options) != LIB_STATUS_OK) {
        fixture.live = LIB_FALSE;
        return 1;
    }
    fixture.live = LIB_FALSE;
    return failure == 6u || !session_options.console_control || !kvm->window.keep_mouse_capture_on_unfocus ||
        kvm->window.content_policy != KVM_WINDOW_CONTENT_ADAPTIVE ||
        kvm->display != KVM_SESSION_WINDOW || !kvm->full_screen ||
        kvm->window.component.hotkeys.count != 1u || kvm->window.component.hotkeys.entries[0].key != 'W' ||
        kvm->console.hotkeys.count != 1u || kvm->console.hotkeys.entries[0].key != 'W' ? 1 : 0;
}

void x86_ibmpc_product_command_dispose(x86_ibmpc_product_command_context *command)
{ (void)command; ++disposed; }

lib_i32 main(void)
{
    const x86_ibmpc_product_definition definition = {
        .name = "PC",
        .banner = "PC",
        .build_timestamp = "fixture",
        .machine = {.machine = &fixture, .bind = fixture_bind,
            .destroy = fixture_destroy, .map_state = app_mapping, .state_context = &fixture},
        .ui = {.console_control = LIB_TRUE, .kvm = {
            .window = {.keep_mouse_capture_on_unfocus = LIB_TRUE,
                .content_policy = KVM_WINDOW_CONTENT_ADAPTIVE},
            .display = KVM_SESSION_WINDOW, .full_screen = LIB_TRUE}}
    };
    x86_ibmpc_product_definition invalid = definition;
    lib_u32 index;

    invalid.banner = LIB_NULL;
    if (x86_ibmpc_product_run(LIB_NULL) != 1 || x86_ibmpc_product_run(&invalid) != 1) return 1;
    for (index = 0u; index <= 8u; ++index) {
        failure = index;
        fixture.live = LIB_FALSE;
        created = destroyed = disposed = title_calls = status_calls = 0u;
        received_banner = LIB_NULL;
        if (x86_ibmpc_product_run(&definition) != (index == 0u ? 0 : 1)) return 2;
        if (created != 1u) return 3;
        if (destroyed != (index == 1u)) return 4;
        if (fixture.live) return 5;
        if (received_banner != definition.banner) return 6;
        if (disposed != 1u) return 7;
        if (index == 7u && (title_calls != 1u || status_calls != 0u)) return 8;
        if (index == 8u && (title_calls != 1u || status_calls != 1u)) return 9;
    }
    return 0;
}
lib_status emulator_product_monitor_format_window_titles(const char *name,
    char *out_running, lib_size running_capacity, char *out_paused,
    lib_size paused_capacity)
{
    ++title_calls;
    if (lib_text_compare(name, "PC") != 0 || out_running == LIB_NULL ||
        out_paused == LIB_NULL || running_capacity == 0u || paused_capacity == 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (failure == 7u) return LIB_STATUS_LIMIT_EXCEEDED;
    out_running[0] = out_paused[0] = '\0';
    return LIB_STATUS_OK;
}

lib_status emulator_product_monitor_format_window_status(const char *name,
    emulator_product_help_map hotkeys, char *out_text, lib_size capacity)
{
    ++status_calls;
    if (lib_text_compare(name, "PC") != 0 || out_text == LIB_NULL ||
        capacity == 0u || hotkeys.rows != &fixture_hotkey || hotkeys.count != 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (failure == 8u) return LIB_STATUS_LIMIT_EXCEEDED;
    out_text[0] = '\0';
    return LIB_STATUS_OK;
}
