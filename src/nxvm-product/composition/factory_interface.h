#ifndef NXVM_PRODUCT_COMPOSITION_FACTORY_INTERFACE_H
#define NXVM_PRODUCT_COMPOSITION_FACTORY_INTERFACE_H

#include "nxvm-product/composition/request_interface.h"
#include "ibmpc-product/entry_interface.h"
#include "ibmpc-product/command_interface.h"
#include "nxvm-product/composition/machine_interface.h"
#include "nxvm-machine/runtime/input_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"

/* The final product links exactly one immutable request. A zero record
 * preserves the prepared model. Service requests name the reviewed source
 * configuration and a nominal device time axis independent of host speed. */
typedef struct nxvm_product_composition_execution {
    const char *machine_name;
    x86_core_base_cpu_profile cpu;
    x86_core_base_fpu_profile fpu;
    lib_u32 service_rate;
    lib_u32 service_poll_ticks;
    lib_u32 required_capabilities;
    /* Explicitly replace visible-cache or real-address data reload with
     * strict descriptor checks in this service configuration only. */
    lib_bool strict_data_reload;
} nxvm_product_composition_execution;

extern const nxvm_product_composition_execution nxvm_product_composition_execution_request;

/* Fixed composition values and assets outlive Product. prepare interprets the
 * selected Profile and publishes copied construction plus its context on
 * success; failure releases any partial Profile and leaves no candidate. */
typedef struct nxvm_product_composition_machine_binding {
    void *context;
    const char *name;
    const nxvm_product_composition_execution *execution;
    lib_bool allow_strict_data_reload;
    x86_core_base_cpu_profile cpu;
    x86_core_base_fpu_profile fpu;
    /* Product-selected runner policy.  Standard remains the zero/default
     * value, so existing bindings retain their established behavior. */
    nxvm_machine_runtime_speed initial_speed;
    nxvm_machine_runtime_floppy_format floppy_format;
    lib_size bios_count;
    const nxvm_machine_runtime_assets *firmware;
    lib_status (*prepare)(const nxvm_machine_runtime_config *config,
        const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction);
    /* Optional construction-stage borrow; context outlives Machine. On failure
     * the factory releases the prepared profile exactly once. */
    lib_status (*attach_context)(void *context, nxvm_machine_runtime_construction *construction);
    /* Called after worker shutdown and unbinding, before Machine destruction. */
    lib_status (*save_configuration)(void *context, nxvm_machine_runtime_instance *machine);
    /* Optional App-owned extensions; absent uses the standard PC commands. */
    lib_status (*configure_extensions)(void *context, nxvm_product_composition_machine *machine,
        ibmpc_product_extensions *out_extensions);
} nxvm_product_composition_machine_binding;

lib_status nxvm_product_composition_configure_machine(const nxvm_product_composition_machine_binding *binding,
    const nxvm_product_composition_request *request, nxvm_machine_runtime_config *out_config);
lib_status nxvm_product_composition_compose_machine(const nxvm_product_composition_machine_binding *binding,
    const nxvm_product_composition_request *request, nxvm_product_composition_machine *out_machine);
lib_status nxvm_product_composition_configure_ui(const nxvm_product_composition_request *request,
    ibmpc_product_ui_options *out_ui);

/* NXVM-family commands are registered by each App; shared Product dispatch
 * has no INFO, SPEED or floppy cases. */
lib_status nxvm_product_composition_configure_standard_extensions(nxvm_product_composition_machine *machine,
    ibmpc_product_extensions *out_extensions);

#endif
