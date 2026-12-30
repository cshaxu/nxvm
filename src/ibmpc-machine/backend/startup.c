#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "ibmpc-machine/backend/startup_interface.h"
#include "lib/base/process_interface.h"

/* The run-scoped NXVM descriptor owns the real machine. The PC shell only
 * borrows it for lifetime callbacks and extension configuration. Driver
 * callbacks retain their original machine context. */
typedef struct ibmpc_machine_backend_lifetime {
    ibmpc_machine_backend_machine machine;
    const nxvm_backend_product *product;
    lib_bool destroy_failed;
} ibmpc_machine_backend_lifetime;

static lib_status ibmpc_machine_backend_bind_composed(void *opaque, emulator_machine *emulator)
{
    ibmpc_machine_backend_lifetime *lifetime = opaque;
    ibmpc_machine_backend_machine *machine = &lifetime->machine;
    lib_status status = machine->composition.bind(machine->composition.machine, emulator);
    if (status == LIB_STATUS_OK && emulator != LIB_NULL) {
        const ibmpc_machine_backend_machine_binding *binding = machine->context;
        const nxvm_backend_product *product = lifetime->product;
        machine->configuration_save_ready = LIB_TRUE;
        product->show_machine(product->machine, binding->execution != LIB_NULL &&
            (binding->execution->required_capabilities & X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE) != 0u);
    }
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

static lib_status ibmpc_machine_backend_configure_extensions(const emulator_product_machine *machine,
    ibmpc_product_extensions *extensions)
{
    ibmpc_machine_backend_machine *product;
    const ibmpc_machine_backend_machine_binding *binding;

    if (machine == LIB_NULL || machine->machine == LIB_NULL || extensions == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    product = &((ibmpc_machine_backend_lifetime *)machine->machine)->machine;
    binding = product->context;
    if (binding == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    if (binding->configure_extensions != LIB_NULL)
        return binding->configure_extensions(binding->context, product, extensions);
    return ibmpc_machine_backend_configure_standard_extensions(product, extensions);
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
    ibmpc_product_definition definition = {0};
    ibmpc_machine_backend_lifetime lifetime = {.product = product};
    lib_i32 result;

    if (ibmpc_machine_backend_configure_ui(request, &definition.ui) != LIB_STATUS_OK ||
        ibmpc_machine_backend_compose_machine(binding, request, &lifetime.machine) != LIB_STATUS_OK)
        return 1;
    definition.machine = lifetime.machine.composition;
    definition.machine.machine = &lifetime;
    definition.machine.bind = ibmpc_machine_backend_bind_composed;
    definition.machine.destroy = ibmpc_machine_backend_destroy_composed;
    definition.name = product->name;
    definition.banner = product->banner;
    definition.build_timestamp = product->build_timestamp;
    definition.configure_extensions = ibmpc_machine_backend_configure_extensions;
    result = ibmpc_product_run(&definition);
    return lifetime.destroy_failed ? 1 : result;
}
