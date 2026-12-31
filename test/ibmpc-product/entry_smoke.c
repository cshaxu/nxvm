#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "kvm/base/hotkey_interface.h"
#include "ibmpc-product/entry_interface.h"

struct ibmpc_product_test_fixture_product { lib_bool live; };

static struct ibmpc_product_test_fixture_product ibmpc_product_test_fixture;
static lib_u32 ibmpc_product_test_failure;
static lib_u32 ibmpc_product_test_disposed, ibmpc_product_test_provider_calls;
static lib_u32 ibmpc_product_test_extension_calls;
static const emulator_product_help_row ibmpc_product_test_fixture_hotkey = {"Ctrl+Alt+W", "fixture hotkey"};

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

void ibmpc_product_command_dispose(ibmpc_product_command_context *command)
{
    (void)command;
    ++ibmpc_product_test_disposed;
}

lib_i32 main(void)
{
    ibmpc_product_context product = {0};
    emulator_machine *machine = (emulator_machine *)&ibmpc_product_test_fixture;
    emulator_session_command_provider provider = {0};
    if (ibmpc_product_initialize(LIB_NULL, machine, LIB_NULL, &provider) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_product_initialize(&product, LIB_NULL, LIB_NULL, &provider) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_product_initialize(&product, machine, LIB_NULL, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT)
        return 1;
    for (lib_u32 index = 0; index < 4u; ++index) {
        const ibmpc_product_extensions extensions = {
            .command.context = &ibmpc_product_test_fixture, .hotkey.context = &ibmpc_product_test_fixture};
        ibmpc_product_test_extension_calls = index != 0;
        ibmpc_product_test_failure = index >= 2u ? index + 1u : 0u;
        provider = (emulator_session_command_provider){0};
        lib_status status = ibmpc_product_initialize(&product, machine, index ? &extensions : LIB_NULL, &provider);
        if (status != (index == 2u ? LIB_STATUS_INTERNAL_ERROR :
            index == 3u ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK)) return 2;
        if (index < 2u) {
            if (provider.context != &product.monitor || provider.open ||
                provider.handle_window_close(provider.context) != EMULATOR_SESSION_REQUEST_PAUSE ||
                product.hotkey.registry.entries[0].key != 'W') return 3;
        } else if (provider.context) return 4;
        ibmpc_product_dispose(&product);
    }
    return ibmpc_product_test_disposed == 4u && ibmpc_product_test_provider_calls == 4u ? 0 : 5;
}
