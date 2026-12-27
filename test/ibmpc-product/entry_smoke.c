#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "kvm/base/hotkey_interface.h"
#include "emulator/product/composition_interface.h"
#include "ibmpc-product/entry_interface.h"

struct ibmpc_product_test_fixture_product { lib_bool live; };

static struct ibmpc_product_test_fixture_product ibmpc_product_test_fixture;
static lib_u32 ibmpc_product_test_failure;
static lib_u32 ibmpc_product_test_created;
static lib_u32 ibmpc_product_test_destroyed;
static lib_u32 ibmpc_product_test_disposed, ibmpc_product_test_title_calls, ibmpc_product_test_status_calls;
static lib_u32 ibmpc_product_test_extension_calls, ibmpc_product_test_provider_calls;
static const char *ibmpc_product_test_received_banner;
static const emulator_product_machine *ibmpc_product_test_expected_machine;
static const emulator_product_help_row ibmpc_product_test_fixture_hotkey = {"Ctrl+Alt+W", "fixture hotkey"};

static lib_status ibmpc_product_test_fixture_bind(void *machine, emulator_machine *emulator)
{
    (void)machine;
    (void)emulator;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_product_test_fixture_destroy(void *machine)
{
    (void)machine;
    ++ibmpc_product_test_destroyed;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_product_test_fixture_extensions(const emulator_product_machine *machine,
    ibmpc_product_extensions *out_extensions)
{
    ++ibmpc_product_test_extension_calls;
    if (machine != ibmpc_product_test_expected_machine || machine->machine != &ibmpc_product_test_fixture || ibmpc_product_test_failure == 5u) return LIB_STATUS_INVALID_ARGUMENT;
    out_extensions->command.context = &ibmpc_product_test_fixture;
    out_extensions->hotkey.context = &ibmpc_product_test_fixture;
    return LIB_STATUS_OK;
}

lib_bool ibmpc_product_hotkey_dispatch(ibmpc_product_hotkey_context *hotkey,
    emulator_product_monitor_provider *monitor, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out_result)
{
    (void)state;
    (void)identifier;
    (void)out_result;
    return hotkey->registry.count == 1u && monitor->hotkeys.rows == &ibmpc_product_test_fixture_hotkey;
}

lib_status ibmpc_product_hotkey_configure(ibmpc_product_hotkey_context *hotkey,
    emulator_product_monitor_provider *monitor)
{
    ++ibmpc_product_test_provider_calls;
    if (hotkey->machine != (emulator_machine *)&ibmpc_product_test_fixture ||
        hotkey->extensions.context != (ibmpc_product_test_extension_calls ? &ibmpc_product_test_fixture : LIB_NULL))
        return LIB_STATUS_INVALID_ARGUMENT;
    monitor->hotkeys = (emulator_product_help_map){&ibmpc_product_test_fixture_hotkey, 1u};
    hotkey->registry.count = 1u;
    hotkey->registry.entries[0].key = 'W';
    return ibmpc_product_test_failure == 3u ? LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK;
}

lib_status ibmpc_product_command_initialize(ibmpc_product_command_context *command,
    emulator_product_monitor_provider *monitor, emulator_session_command_provider *provider)
{
    emulator_session_command_result out;
    if (monitor->context != command || provider->context != monitor ||
        command->machine != (emulator_machine *)&ibmpc_product_test_fixture ||
        command->extensions.context != (ibmpc_product_test_extension_calls ? &ibmpc_product_test_fixture : LIB_NULL) ||
        !provider->handle_hotkey || !provider->handle_window_close ||
        !provider->handle_hotkey(provider->context, EMULATOR_SESSION_MACHINE_RUNNING,
            (const lib_u8 *)"fixture", &out))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (ibmpc_product_test_failure == 4u) return LIB_STATUS_INVALID_STATE;
    return LIB_STATUS_OK;
}

lib_i32 emulator_product_run(const emulator_product_definition *definition)
{
    lib_status status;
    lib_i32 result;
    emulator_session_options session_options = {0};
    const kvm_session_options *kvm = &session_options.presentation.kvm;

    if (definition == LIB_NULL || !definition->configure || !definition->unconfigure) return 2;
    if (lib_text_compare(definition->build_timestamp, "fixture") != 0) return 1;
    if (definition->machine.machine != &ibmpc_product_test_fixture || definition->machine.bind != ibmpc_product_test_fixture_bind ||
        definition->machine.destroy != ibmpc_product_test_fixture_destroy) return 1;
    ibmpc_product_test_received_banner = definition->banner;
    ++ibmpc_product_test_created;
    if (ibmpc_product_test_failure == 1u) {
        definition->machine.destroy(definition->machine.machine);
        return 1;
    }
    if (ibmpc_product_test_failure == 2u) return 1;
    ibmpc_product_test_fixture.live = LIB_TRUE;
    status = definition->configure(definition->context, (emulator_machine *)&ibmpc_product_test_fixture,
        &session_options);
    result = status != LIB_STATUS_OK || ibmpc_product_test_failure == 6u || !session_options.command.context ||
        !session_options.console_control || !kvm->window.keep_mouse_capture_on_unfocus ||
        kvm->window.content_policy != KVM_TYPES_WINDOW_CONTENT_ADAPTIVE ||
        kvm->display != KVM_TYPES_SESSION_WINDOW || !kvm->window.full_screen ||
        kvm->window.component.hotkeys.count != 1u || kvm->window.component.hotkeys.entries[0].key != 'W' ||
        kvm->console.hotkeys.count != 1u || kvm->console.hotkeys.entries[0].key != 'W' ? 1 : 0;
    if (ibmpc_product_test_disposed) return 2;
    definition->unconfigure(definition->context);
    ibmpc_product_test_fixture.live = LIB_FALSE;
    return ibmpc_product_test_disposed == 1u ? result : 2;
}

void ibmpc_product_command_dispose(ibmpc_product_command_context *command)
{ (void)command; ++ibmpc_product_test_disposed; }

lib_i32 main(void)
{
    const ibmpc_product_definition definition = {
        .name = "PC",
        .banner = "PC",
        .build_timestamp = "fixture",
        .machine = {.machine = &ibmpc_product_test_fixture, .bind = ibmpc_product_test_fixture_bind,
            .destroy = ibmpc_product_test_fixture_destroy},
        .ui = {.console_control = LIB_TRUE, .kvm = {
            .window = {.full_screen = LIB_TRUE, .keep_mouse_capture_on_unfocus = LIB_TRUE,
                .content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE},
            .display = KVM_TYPES_SESSION_WINDOW}},
        .configure_extensions = ibmpc_product_test_fixture_extensions
    };
    ibmpc_product_definition invalid = definition;
    lib_u32 index;

    ibmpc_product_test_expected_machine = &definition.machine;
    invalid.banner = LIB_NULL;
    if (ibmpc_product_run(LIB_NULL) != 1 || ibmpc_product_run(&invalid) != 1) return 1;
    for (index = 0u; index <= 8u; ++index) {
        ibmpc_product_test_failure = index;
        ibmpc_product_test_fixture.live = LIB_FALSE;
        ibmpc_product_test_created = ibmpc_product_test_destroyed = ibmpc_product_test_disposed = ibmpc_product_test_title_calls = ibmpc_product_test_status_calls = 0u;
        ibmpc_product_test_extension_calls = ibmpc_product_test_provider_calls = 0u;
        ibmpc_product_test_received_banner = LIB_NULL;
        if (ibmpc_product_run(&definition) != (index == 0u ? 0 : 1)) return 2;
        if (ibmpc_product_test_created != 1u) return 3;
        if (ibmpc_product_test_destroyed != (index == 1u)) return 4;
        if (ibmpc_product_test_fixture.live) return 5;
        if (ibmpc_product_test_received_banner != definition.banner) return 6;
        if (ibmpc_product_test_disposed != (index != 1u && index != 2u) || ibmpc_product_test_extension_calls != ibmpc_product_test_disposed) return 7;
        if (ibmpc_product_test_provider_calls != (index == 5u ? 0u : ibmpc_product_test_extension_calls)) return 10;
        if (index == 7u && (ibmpc_product_test_title_calls != 1u || ibmpc_product_test_status_calls != 0u)) return 8;
        if (index == 8u && (ibmpc_product_test_title_calls != 1u || ibmpc_product_test_status_calls != 1u)) return 9;
    }
    invalid = definition;
    invalid.configure_extensions = LIB_NULL;
    ibmpc_product_test_failure = ibmpc_product_test_disposed = ibmpc_product_test_extension_calls = 0u;
    if (ibmpc_product_run(&invalid) != 0 || ibmpc_product_test_disposed != 1u || ibmpc_product_test_extension_calls) return 11;
    return 0;
}
lib_status emulator_product_monitor_format_window_titles(const char *name,
    char *out_running, lib_size running_capacity, char *out_paused,
    lib_size paused_capacity)
{
    ++ibmpc_product_test_title_calls;
    if (lib_text_compare(name, "PC") != 0 || out_running == LIB_NULL ||
        out_paused == LIB_NULL || running_capacity == 0u || paused_capacity == 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (ibmpc_product_test_failure == 7u) return LIB_STATUS_LIMIT_EXCEEDED;
    out_running[0] = out_paused[0] = '\0';
    return LIB_STATUS_OK;
}

lib_status emulator_product_monitor_format_window_status(const char *name,
    emulator_product_help_map hotkeys, char *out_text, lib_size capacity)
{
    ++ibmpc_product_test_status_calls;
    if (lib_text_compare(name, "PC") != 0 || out_text == LIB_NULL ||
        capacity == 0u || hotkeys.rows != &ibmpc_product_test_fixture_hotkey || hotkeys.count != 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (ibmpc_product_test_failure == 8u) return LIB_STATUS_LIMIT_EXCEEDED;
    out_text[0] = '\0';
    return LIB_STATUS_OK;
}
