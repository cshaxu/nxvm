#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "nxvm-product/composition/startup_interface.h"
#include "nxvm-product/composition/ini_interface.h"
#include "nxvm-product/composition/version.h"

#include "lib/base/process_interface.h"
#include "lib/types/file_interface.h"

/* The run-scoped NXVM descriptor owns the real machine. The PC shell only
 * borrows it for lifetime callbacks and extension configuration. Driver
 * callbacks retain their original machine context. */
typedef struct nxvm_product_composition_lifetime {
    nxvm_product_composition_machine machine;
    lib_bool destroy_failed;
} nxvm_product_composition_lifetime;

static lib_status nxvm_product_composition_bind_composed(void *opaque, emulator_machine *emulator)
{
    nxvm_product_composition_lifetime *lifetime = opaque;
    nxvm_product_composition_machine *machine = &lifetime->machine;
    lib_status status = machine->composition.bind(machine->composition.machine, emulator);
    if (status == LIB_STATUS_OK && emulator != LIB_NULL)
        machine->configuration_save_ready = LIB_TRUE;
    return status;
}

static lib_status nxvm_product_composition_destroy_composed(void *opaque)
{
    nxvm_product_composition_lifetime *lifetime = opaque;
    nxvm_product_composition_machine *machine = &lifetime->machine;
    const nxvm_product_composition_machine_binding *binding = machine->context;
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

static lib_status nxvm_product_composition_configure_extensions(const emulator_product_machine *machine,
    ibmpc_product_extensions *extensions)
{
    nxvm_product_composition_machine *product;
    const nxvm_product_composition_machine_binding *binding;

    if (machine == LIB_NULL || machine->machine == LIB_NULL || extensions == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    product = &((nxvm_product_composition_lifetime *)machine->machine)->machine;
    binding = product->context;
    if (binding == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    if (binding->configure_extensions != LIB_NULL)
        return binding->configure_extensions(binding->context, product, extensions);
    return nxvm_product_composition_configure_standard_extensions(product, extensions);
}

lib_status nxvm_product_composition_ini_executable_path(const char *name, lib_u8 *path,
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

lib_status nxvm_product_composition_ini_load_request(const char *name,
    nxvm_product_composition_request *out_request)
{
    lib_u8 path[NXVM_PRODUCT_COMPOSITION_REQUEST_PATH_MAX];
    lib_status status;

    if (out_request == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = nxvm_product_composition_ini_executable_path(name, path, sizeof(path));
    if (status != LIB_STATUS_OK)
        return status;
    return nxvm_product_composition_ini_load(path, out_request);
}

lib_i32 nxvm_product_composition_run(const char *name, const char *ini_name,
    const char *build_timestamp, const nxvm_product_composition_machine_binding *binding)
{
    nxvm_product_composition_request request = {0};
    ibmpc_product_definition definition = {0};
    nxvm_product_composition_lifetime lifetime = {0};
    lib_i32 result;
    char banner[256];
    lib_i32 written;

    if (name == LIB_NULL || binding == LIB_NULL ||
        nxvm_product_composition_ini_load_request(ini_name, &request) != LIB_STATUS_OK ||
        nxvm_product_composition_configure_ui(&request, &definition.ui) != LIB_STATUS_OK ||
        nxvm_product_composition_compose_machine(binding, &request, &lifetime.machine) != LIB_STATUS_OK)
        return 1;
    written = lib_c_snprintf(banner, sizeof(banner), "%s [%s]\n%s", name,
        NXVM_PRODUCT_COMPOSITION_VERSION, NXVM_PRODUCT_COMPOSITION_COPYRIGHT);
    if (written < 0 || (lib_size)written >= sizeof(banner)) {
        (void)nxvm_product_composition_destroy_composed(&lifetime);
        return 1;
    }
    definition.machine = lifetime.machine.composition;
    definition.machine.machine = &lifetime;
    definition.machine.bind = nxvm_product_composition_bind_composed;
    definition.machine.destroy = nxvm_product_composition_destroy_composed;
    definition.name = name;
    definition.banner = banner;
    definition.build_timestamp = build_timestamp;
    definition.configure_extensions = nxvm_product_composition_configure_extensions;
    result = ibmpc_product_run(&definition);
    return lifetime.destroy_failed ? 1 : result;
}
