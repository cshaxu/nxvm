#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "nxvm-product/composition/startup_interface.h"
#include "nxvm-product/composition/ini_interface.h"

static lib_u8 nxvm_product_test_composition_candidate;
static lib_u32 nxvm_product_test_composition_binds;
static lib_u32 nxvm_product_test_composition_unbinds;
static lib_u32 nxvm_product_test_composition_destroys;
static lib_u32 nxvm_product_test_composition_destroy_failures;
static lib_u32 nxvm_product_test_composition_runs;
static lib_u32 nxvm_product_test_composition_saves;
static lib_bool nxvm_product_test_composition_reject_bind;
static lib_bool nxvm_product_test_composition_reject_configuration;
static lib_bool nxvm_product_test_composition_reject_save;
static lib_bool nxvm_product_test_composition_valid;
static lib_u32 nxvm_product_test_composition_custom_extensions;
static const nxvm_product_composition_machine_binding *nxvm_product_test_composition_expected_binding;
static lib_status nxvm_product_test_composition_configure_custom_extensions(void *context, nxvm_product_composition_machine *machine,
    ibmpc_product_extensions *extensions)
{
    (void)context;
    ++nxvm_product_test_composition_custom_extensions;
    return nxvm_product_composition_configure_standard_extensions(machine, extensions);
}
static lib_status nxvm_product_test_composition_save_configuration(void *context, nxvm_machine_runtime_instance *machine)
{
    (void)context;
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && (void *)machine == &nxvm_product_test_composition_candidate && nxvm_product_test_composition_unbinds == nxvm_product_test_composition_saves + 1u;
    ++nxvm_product_test_composition_saves;
    return nxvm_product_test_composition_reject_save ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
static const nxvm_product_composition_machine_binding nxvm_product_test_composition_binding = {
    .name = "fixture", .save_configuration = nxvm_product_test_composition_save_configuration};
static const nxvm_product_composition_machine_binding nxvm_product_test_composition_custom_binding = {
    .name = "fixture", .save_configuration = nxvm_product_test_composition_save_configuration,
    .configure_extensions = nxvm_product_test_composition_configure_custom_extensions};

static lib_status nxvm_product_test_composition_bind_machine(void *machine, emulator_machine *emulator)
{
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && machine == &nxvm_product_test_composition_candidate;
    if (emulator == LIB_NULL) ++nxvm_product_test_composition_unbinds;
    else ++nxvm_product_test_composition_binds;
    return nxvm_product_test_composition_reject_bind && emulator != LIB_NULL ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_status nxvm_product_test_composition_destroy_machine(void *machine)
{
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && machine == &nxvm_product_test_composition_candidate;
    ++nxvm_product_test_composition_destroys;
    if (nxvm_product_test_composition_destroy_failures != 0u) {
        --nxvm_product_test_composition_destroy_failures;
        return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_product_composition_ini_load(const lib_u8 *path, nxvm_product_composition_request *request)
{
    lib_size length = lib_text_length((const char *)path);
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && length >= 8u &&
        lib_text_compare((const char *)path + length - 8u, "nxvm.ini") == 0;
    *request = (nxvm_product_composition_request){.console_control = LIB_TRUE};
    return nxvm_product_test_composition_reject_configuration ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

lib_status nxvm_product_composition_configure_ui(const nxvm_product_composition_request *request,
    ibmpc_product_ui_options *ui)
{
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && request->console_control;
    *ui = (ibmpc_product_ui_options){.console_control = LIB_TRUE};
    return LIB_STATUS_OK;
}

lib_status nxvm_product_composition_compose_machine(const nxvm_product_composition_machine_binding *selected,
    const nxvm_product_composition_request *request, nxvm_product_composition_machine *machine)
{
    (void)request;
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && selected == nxvm_product_test_composition_expected_binding;
    *machine = (nxvm_product_composition_machine){
        .composition = {.machine = &nxvm_product_test_composition_candidate,
            .driver.context = &nxvm_product_test_composition_candidate,
            .bind = nxvm_product_test_composition_bind_machine, .destroy = nxvm_product_test_composition_destroy_machine},
        .context = selected};
    return LIB_STATUS_OK;
}

lib_status nxvm_product_composition_configure_standard_extensions(nxvm_product_composition_machine *machine,
    ibmpc_product_extensions *extensions)
{
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && machine->context == nxvm_product_test_composition_expected_binding &&
        machine->composition.machine == &nxvm_product_test_composition_candidate;
    *extensions = (ibmpc_product_extensions){.command.context = machine};
    return LIB_STATUS_OK;
}

lib_i32 ibmpc_product_run(const ibmpc_product_definition *definition)
{
    ibmpc_product_extensions extensions = {0};
    emulator_product_machine composed = definition->machine;
    emulator_product_machine machine = definition->machine;
    lib_status status;

    ++nxvm_product_test_composition_runs;
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && lib_text_compare(definition->name, "fixture") == 0 &&
        definition->banner != LIB_NULL &&
        lib_text_compare(definition->build_timestamp, "stamp") == 0 &&
        machine.driver.context == &nxvm_product_test_composition_candidate && machine.machine != &nxvm_product_test_composition_candidate;
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && definition->configure_extensions(
        &composed, &extensions) == LIB_STATUS_OK &&
        extensions.command.context == machine.machine;
    status = machine.bind(machine.machine, (emulator_machine *)&nxvm_product_test_composition_candidate);
    if (status == LIB_STATUS_OK)
        nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && machine.bind(machine.machine, LIB_NULL) == LIB_STATUS_OK;
    const lib_status destroyed = machine.destroy(machine.machine);
    nxvm_product_test_composition_valid = nxvm_product_test_composition_valid && destroyed == (nxvm_product_test_composition_reject_save || nxvm_product_test_composition_destroy_failures != 0u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK);
    return status == LIB_STATUS_OK && destroyed == LIB_STATUS_OK ? 0 : 1;
}

lib_i32 main(void)
{
    char long_name[300];

    nxvm_product_test_composition_valid = LIB_TRUE;
    nxvm_product_test_composition_expected_binding = &nxvm_product_test_composition_binding;
    if (nxvm_product_composition_run("fixture", "nxvm.ini", "stamp", &nxvm_product_test_composition_binding) != 0 ||
        !nxvm_product_test_composition_valid || nxvm_product_test_composition_runs != 1u || nxvm_product_test_composition_binds != 1u || nxvm_product_test_composition_unbinds != 1u || nxvm_product_test_composition_destroys != 1u)
        return 1;
    nxvm_product_test_composition_reject_bind = LIB_TRUE;
    if (nxvm_product_composition_run("fixture", "nxvm.ini", "stamp", &nxvm_product_test_composition_binding) != 1 ||
        !nxvm_product_test_composition_valid || nxvm_product_test_composition_runs != 2u || nxvm_product_test_composition_binds != 2u || nxvm_product_test_composition_unbinds != 1u || nxvm_product_test_composition_destroys != 2u)
        return 2;
    nxvm_product_test_composition_reject_configuration = LIB_TRUE;
    if (nxvm_product_composition_run("fixture", "nxvm.ini", "stamp", &nxvm_product_test_composition_binding) != 1 || nxvm_product_test_composition_runs != 2u || nxvm_product_test_composition_destroys != 2u)
        return 3;
    nxvm_product_test_composition_reject_configuration = LIB_FALSE;
    lib_memory_set(long_name, 'x', sizeof(long_name) - 1u);
    long_name[sizeof(long_name) - 1u] = '\0';
    if (nxvm_product_composition_run(long_name, "nxvm.ini", "stamp", &nxvm_product_test_composition_binding) != 1 ||
        !nxvm_product_test_composition_valid || nxvm_product_test_composition_runs != 2u || nxvm_product_test_composition_destroys != 3u)
        return 4;
    nxvm_product_test_composition_reject_bind = LIB_FALSE;
    nxvm_product_test_composition_reject_save = LIB_TRUE;
    if (nxvm_product_composition_run("fixture", "nxvm.ini", "stamp", &nxvm_product_test_composition_binding) != 1 ||
        !nxvm_product_test_composition_valid || nxvm_product_test_composition_runs != 3u || nxvm_product_test_composition_saves != 2u || nxvm_product_test_composition_destroys != 3u)
        return 5;
    nxvm_product_test_composition_reject_save = LIB_FALSE;
    nxvm_product_test_composition_expected_binding = &nxvm_product_test_composition_custom_binding;
    if (nxvm_product_composition_run("fixture", "nxvm.ini", "stamp", &nxvm_product_test_composition_custom_binding) != 0 ||
        !nxvm_product_test_composition_valid || nxvm_product_test_composition_custom_extensions != 1u || nxvm_product_test_composition_runs != 4u || nxvm_product_test_composition_destroys != 4u)
        return 6;
    nxvm_product_test_composition_expected_binding = &nxvm_product_test_composition_binding;
    nxvm_product_test_composition_destroy_failures = 1u;
    if (nxvm_product_composition_run("fixture", "nxvm.ini", "stamp", &nxvm_product_test_composition_binding) != 1 ||
        !nxvm_product_test_composition_valid || nxvm_product_test_composition_saves != 4u || nxvm_product_test_composition_destroys != 6u || nxvm_product_test_composition_destroy_failures != 0u)
        return 7;
    nxvm_product_test_composition_destroy_failures = 3u;
    if (nxvm_product_composition_run("fixture", "nxvm.ini", "stamp", &nxvm_product_test_composition_binding) != 1 ||
        !nxvm_product_test_composition_valid || nxvm_product_test_composition_saves != 5u || nxvm_product_test_composition_destroys != 8u || nxvm_product_test_composition_destroy_failures != 1u)
        return 8;
    nxvm_product_test_composition_destroy_failures = 0u;
    if (nxvm_product_composition_run("fixture", "nxvm.ini", "stamp", &nxvm_product_test_composition_binding) != 0 ||
        !nxvm_product_test_composition_valid || nxvm_product_test_composition_saves != 6u || nxvm_product_test_composition_destroys != 9u || nxvm_product_test_composition_runs != 7u)
        return 9;
    return 0;
}
