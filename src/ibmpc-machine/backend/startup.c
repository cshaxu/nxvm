#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "ibmpc-machine/backend/startup_interface.h"
#include "lib/base/process_interface.h"

/* The run-scoped NXVM descriptor owns the real machine. The PC shell only
 * borrows it for lifetime callbacks and extension configuration. Driver
 * callbacks retain their original machine context. */
typedef struct ibmpc_machine_backend_lifetime {
    ibmpc_machine_backend_machine machine;
    ibmpc_product_context product;
    lib_bool destroy_failed;
} ibmpc_machine_backend_lifetime;

static lib_status ibmpc_machine_backend_bind_composed(void *opaque, emulator_machine *emulator)
{
    ibmpc_machine_backend_lifetime *lifetime = opaque;
    ibmpc_machine_backend_machine *machine = &lifetime->machine;
    lib_status status = machine->composition.bind(machine->composition.machine, emulator);
    if (status == LIB_STATUS_OK && emulator != LIB_NULL) machine->configuration_save_ready = LIB_TRUE;
    return status;
}

static lib_status ibmpc_machine_backend_destroy_composed(void *opaque)
{
    ibmpc_machine_backend_lifetime *lifetime = opaque;
    ibmpc_machine_backend_machine *machine = &lifetime->machine;
    const ibmpc_machine_backend_machine_binding *binding = machine->context;
    lib_status status = LIB_STATUS_OK;
    if (machine->configuration_save_ready && binding->save_configuration != LIB_NULL)
        status = binding->save_configuration(binding->context, machine->composition.machine);
    if (status != LIB_STATUS_OK) return status;
    machine->configuration_save_ready = LIB_FALSE;
    status = machine->composition.destroy(machine->composition.machine);
    if (status == LIB_STATUS_OK) return status;

    /* The shell calls destroy once. Retry only the retained owner, so the
     * shell can free its own storage on recovery. Keep the exit failure. */
    lifetime->destroy_failed = LIB_TRUE;
    return machine->composition.destroy(machine->composition.machine);
}

static lib_status ibmpc_machine_backend_configure(void *context, emulator_machine *emulator,
    emulator_session_command_provider *command, kvm_base_hotkey_registry *hotkeys)
{
    ibmpc_machine_backend_lifetime *lifetime = context;
    ibmpc_machine_backend_machine *machine = &lifetime->machine;
    const ibmpc_machine_backend_machine_binding *binding = machine->context;
    ibmpc_product_extensions extensions = {0};
    lib_status status = binding->configure_extensions
        ? binding->configure_extensions(binding->context, machine, &extensions)
        : ibmpc_machine_backend_configure_standard_extensions(machine, &extensions);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_product_initialize(&lifetime->product, emulator, &extensions, command);
    if (status == LIB_STATUS_OK) *hotkeys = lifetime->product.hotkey.registry;
    return status;
}

static void ibmpc_machine_backend_unconfigure(void *context)
{
    ibmpc_machine_backend_lifetime *lifetime = context;
    ibmpc_product_dispose(&lifetime->product);
}

lib_status ibmpc_machine_backend_ini_executable_path(const char *name, lib_u8 *path,
    lib_size capacity)
{
    lib_size name_length;

    if (name == LIB_NULL || path == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    name_length = lib_text_length(name);
    if (name_length == 0u || name_length + 2u > capacity)
        return LIB_STATUS_INVALID_ARGUMENT;
    return lib_base_process_adjacent((char *)path, capacity, name) == LIB_STATUS_OK ?
        LIB_STATUS_OK : LIB_STATUS_INTERNAL_ERROR;
}

lib_i32 ibmpc_machine_backend_run(const nxvm_backend_product *product,
    const ibmpc_machine_backend_request *request, const ibmpc_machine_backend_machine_binding *binding)
{
    ibmpc_machine_backend_lifetime lifetime = {0};
    if (ibmpc_machine_backend_compose_machine(binding, request, &lifetime.machine) != LIB_STATUS_OK)
        return 1;
    emulator_product_machine machine = lifetime.machine.composition;
    machine.machine = &lifetime;
    machine.bind = ibmpc_machine_backend_bind_composed;
    machine.destroy = ibmpc_machine_backend_destroy_composed;
    const lib_i32 result = product->run(product->host, &(nxvm_backend_definition){
        .machine = &machine, .context = &lifetime,
        .configure = ibmpc_machine_backend_configure,
        .unconfigure = ibmpc_machine_backend_unconfigure,
        .whp = binding->execution != LIB_NULL &&
            (binding->execution->required_capabilities & X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE) != 0u});
    return lifetime.destroy_failed ? 1 : result;
}
