#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "ibmpc-machine/backend/startup_interface.h"
#include "ibmpc-machine/backend/ini_interface.h"

static lib_u8 ibmpc_machine_test_backend_candidate;
static lib_u32 ibmpc_machine_test_backend_binds;
static lib_u32 ibmpc_machine_test_backend_unbinds;
static lib_u32 ibmpc_machine_test_backend_destroys;
static lib_u32 ibmpc_machine_test_backend_destroy_failures;
static lib_u32 ibmpc_machine_test_backend_runs;
static lib_u32 ibmpc_machine_test_backend_saves;
static lib_bool ibmpc_machine_test_backend_reject_bind;
static lib_bool ibmpc_machine_test_backend_reject_configuration;
static lib_bool ibmpc_machine_test_backend_reject_save;
static lib_bool ibmpc_machine_test_backend_valid;
static lib_u32 ibmpc_machine_test_backend_custom_extensions;
static const ibmpc_machine_backend_machine_binding *ibmpc_machine_test_backend_expected_binding;
static lib_u32 ibmpc_machine_test_backend_shown;
static lib_status ibmpc_machine_test_backend_configure_custom_extensions(void *context, ibmpc_machine_backend_machine *machine,
    ibmpc_product_extensions *extensions)
{
    (void)context;
    ++ibmpc_machine_test_backend_custom_extensions;
    return ibmpc_machine_backend_configure_standard_extensions(machine, extensions);
}
static lib_status ibmpc_machine_test_backend_save_configuration(void *context, ibmpc_machine_runtime_instance *machine)
{
    (void)context;
    ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid && (void *)machine == &ibmpc_machine_test_backend_candidate && ibmpc_machine_test_backend_unbinds == ibmpc_machine_test_backend_saves + 1u;
    ++ibmpc_machine_test_backend_saves;
    return ibmpc_machine_test_backend_reject_save ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
static const ibmpc_machine_backend_machine_binding ibmpc_machine_test_backend_binding = {
    .name = "fixture", .save_configuration = ibmpc_machine_test_backend_save_configuration};
static const ibmpc_machine_backend_execution ibmpc_machine_test_backend_service = {
    .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE};
static const ibmpc_machine_backend_machine_binding ibmpc_machine_test_backend_custom_binding = {
    .execution = &ibmpc_machine_test_backend_service,
    .name = "fixture", .save_configuration = ibmpc_machine_test_backend_save_configuration,
    .configure_extensions = ibmpc_machine_test_backend_configure_custom_extensions};

static lib_status ibmpc_machine_test_backend_bind_machine(void *machine, emulator_machine *emulator)
{
    ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid && machine == &ibmpc_machine_test_backend_candidate;
    if (emulator == LIB_NULL) ++ibmpc_machine_test_backend_unbinds;
    else ++ibmpc_machine_test_backend_binds;
    return ibmpc_machine_test_backend_reject_bind && emulator != LIB_NULL ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_status ibmpc_machine_test_backend_destroy_machine(void *machine)
{
    ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid && machine == &ibmpc_machine_test_backend_candidate;
    ++ibmpc_machine_test_backend_destroys;
    if (ibmpc_machine_test_backend_destroy_failures != 0u) {
        --ibmpc_machine_test_backend_destroy_failures;
        return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_backend_compose_machine(const ibmpc_machine_backend_machine_binding *selected,
    const ibmpc_machine_backend_request *request, ibmpc_machine_backend_machine *machine)
{
    (void)request;
    if (ibmpc_machine_test_backend_reject_configuration) return LIB_STATUS_IO_ERROR;
    ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid && selected == ibmpc_machine_test_backend_expected_binding;
    *machine = (ibmpc_machine_backend_machine){
        .composition = {.machine = &ibmpc_machine_test_backend_candidate,
            .driver.context = &ibmpc_machine_test_backend_candidate,
            .bind = ibmpc_machine_test_backend_bind_machine, .destroy = ibmpc_machine_test_backend_destroy_machine},
        .context = selected};
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_backend_configure_standard_extensions(ibmpc_machine_backend_machine *machine,
    ibmpc_product_extensions *extensions)
{
    ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid && machine->context == ibmpc_machine_test_backend_expected_binding &&
        machine->composition.machine == &ibmpc_machine_test_backend_candidate;
    *extensions = (ibmpc_product_extensions){.command.context = machine};
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_machine_test_backend_run(const struct exe_nxvm_host *host,
    const nxvm_backend_definition *definition)
{
    (void)host;
    emulator_product_machine machine = *definition->machine;
    ++ibmpc_machine_test_backend_runs;
    ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid &&
        definition->whp == (ibmpc_machine_test_backend_expected_binding->execution != LIB_NULL) &&
        machine.driver.context == &ibmpc_machine_test_backend_candidate &&
        machine.machine != &ibmpc_machine_test_backend_candidate;
    emulator_machine *emulator = (emulator_machine *)&ibmpc_machine_test_backend_candidate;
    lib_status status = machine.bind(machine.machine, emulator);
    if (status == LIB_STATUS_OK) {
        emulator_session_command_provider command = {0};
        kvm_base_hotkey_registry keys = {0};
        ++ibmpc_machine_test_backend_shown;
        status = definition->configure(definition->context, emulator, &command, &keys);
        ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid &&
            status == LIB_STATUS_OK && command.handle_window_close &&
            command.handle_window_close(command.context) == EMULATOR_SESSION_REQUEST_PAUSE &&
            keys.count == 6u && !command.open;
        definition->unconfigure(definition->context);
        ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid && machine.bind(machine.machine, LIB_NULL) == LIB_STATUS_OK;
    }
    const lib_status destroyed = machine.destroy(machine.machine);
    ibmpc_machine_test_backend_valid = ibmpc_machine_test_backend_valid && destroyed == (ibmpc_machine_test_backend_reject_save || ibmpc_machine_test_backend_destroy_failures != 0u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK);
    return status == LIB_STATUS_OK && destroyed == LIB_STATUS_OK ? 0 : 1;
}

lib_i32 main(void)
{
    const nxvm_backend_product product = {.run = ibmpc_machine_test_backend_run};
    const ibmpc_machine_backend_request request = {0};
    ibmpc_machine_test_backend_valid = LIB_TRUE;
    ibmpc_machine_test_backend_expected_binding = &ibmpc_machine_test_backend_binding;
    if (ibmpc_machine_backend_run(&product, &request, &ibmpc_machine_test_backend_binding) != 0 ||
        !ibmpc_machine_test_backend_valid || ibmpc_machine_test_backend_runs != 1u || ibmpc_machine_test_backend_binds != 1u || ibmpc_machine_test_backend_unbinds != 1u || ibmpc_machine_test_backend_destroys != 1u)
        return 1;
    ibmpc_machine_test_backend_reject_bind = LIB_TRUE;
    if (ibmpc_machine_backend_run(&product, &request, &ibmpc_machine_test_backend_binding) != 1 ||
        !ibmpc_machine_test_backend_valid || ibmpc_machine_test_backend_runs != 2u || ibmpc_machine_test_backend_binds != 2u || ibmpc_machine_test_backend_unbinds != 1u || ibmpc_machine_test_backend_destroys != 2u)
        return 2;
    ibmpc_machine_test_backend_reject_configuration = LIB_TRUE;
    if (ibmpc_machine_backend_run(&product, &request, &ibmpc_machine_test_backend_binding) != 1 || ibmpc_machine_test_backend_runs != 2u || ibmpc_machine_test_backend_destroys != 2u)
        return 3;
    ibmpc_machine_test_backend_reject_configuration = LIB_FALSE;
    if (ibmpc_machine_test_backend_shown != 1u) return 4;
    ibmpc_machine_test_backend_reject_bind = LIB_FALSE;
    ibmpc_machine_test_backend_reject_save = LIB_TRUE;
    if (ibmpc_machine_backend_run(&product, &request, &ibmpc_machine_test_backend_binding) != 1 ||
        !ibmpc_machine_test_backend_valid || ibmpc_machine_test_backend_runs != 3u || ibmpc_machine_test_backend_saves != 2u || ibmpc_machine_test_backend_destroys != 2u)
        return 5;
    ibmpc_machine_test_backend_reject_save = LIB_FALSE;
    ibmpc_machine_test_backend_expected_binding = &ibmpc_machine_test_backend_custom_binding;
    if (ibmpc_machine_backend_run(&product, &request, &ibmpc_machine_test_backend_custom_binding) != 0 ||
        !ibmpc_machine_test_backend_valid || ibmpc_machine_test_backend_custom_extensions != 1u || ibmpc_machine_test_backend_runs != 4u || ibmpc_machine_test_backend_destroys != 3u)
        return 6;
    ibmpc_machine_test_backend_expected_binding = &ibmpc_machine_test_backend_binding;
    ibmpc_machine_test_backend_destroy_failures = 1u;
    if (ibmpc_machine_backend_run(&product, &request, &ibmpc_machine_test_backend_binding) != 1 ||
        !ibmpc_machine_test_backend_valid || ibmpc_machine_test_backend_saves != 4u || ibmpc_machine_test_backend_destroys != 5u || ibmpc_machine_test_backend_destroy_failures != 0u)
        return 7;
    ibmpc_machine_test_backend_destroy_failures = 3u;
    if (ibmpc_machine_backend_run(&product, &request, &ibmpc_machine_test_backend_binding) != 1 ||
        !ibmpc_machine_test_backend_valid || ibmpc_machine_test_backend_saves != 5u || ibmpc_machine_test_backend_destroys != 7u || ibmpc_machine_test_backend_destroy_failures != 1u)
        return 8;
    ibmpc_machine_test_backend_destroy_failures = 0u;
    if (ibmpc_machine_backend_run(&product, &request, &ibmpc_machine_test_backend_binding) != 0 ||
        !ibmpc_machine_test_backend_valid || ibmpc_machine_test_backend_saves != 6u || ibmpc_machine_test_backend_destroys != 8u || ibmpc_machine_test_backend_runs != 7u || ibmpc_machine_test_backend_shown != 6u)
        return 9;
    return 0;
}
