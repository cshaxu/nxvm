#ifndef IBMPC_MACHINE_BACKEND_FACTORY_INTERFACE_H
#define IBMPC_MACHINE_BACKEND_FACTORY_INTERFACE_H

#include "ibmpc-machine/backend/request_interface.h"
#include "ibmpc-product/entry_interface.h"
#include "ibmpc-product/command_interface.h"
#include "ibmpc-machine/backend/machine_interface.h"
#include "ibmpc-machine/runtime/input_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

/* The final product links exactly one immutable request. A zero record
 * preserves the prepared model. Service requests name the reviewed source
 * configuration and a nominal device time axis independent of host speed. */
typedef struct ibmpc_machine_backend_execution {
    const char *machine_name;
    x86_core_base_cpu_profile cpu;
    x86_core_base_fpu_profile fpu;
    lib_u32 service_rate;
    lib_u32 service_poll_ticks;
    lib_u32 required_capabilities;
    /* Explicitly replace visible-cache or real-address data reload with
     * strict descriptor checks in this service configuration only. */
    lib_bool strict_data_reload;
} ibmpc_machine_backend_execution;

extern const ibmpc_machine_backend_execution ibmpc_machine_backend_execution_request;

/* Fixed composition values and assets outlive Product. prepare interprets the
 * selected Profile and publishes copied construction plus its context on
 * success; failure releases any partial Profile and leaves no candidate. */
typedef struct ibmpc_machine_backend_machine_binding {
    void *context;
    const char *name;
    const ibmpc_machine_backend_execution *execution;
    lib_bool allow_strict_data_reload;
    x86_core_base_cpu_profile cpu;
    x86_core_base_fpu_profile fpu;
    /* Product-selected runner policy.  Standard remains the zero/default
     * value, so existing bindings retain their established behavior. */
    ibmpc_machine_runtime_speed initial_speed;
    ibmpc_machine_runtime_floppy_format floppy_format;
    lib_size bios_count;
    const ibmpc_machine_runtime_assets *firmware;
    lib_status (*prepare)(const ibmpc_machine_runtime_config *config,
        const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out_construction);
    /* Optional construction-stage borrow; context outlives Machine. On failure
     * the factory releases the prepared profile exactly once. */
    lib_status (*attach_context)(void *context, ibmpc_machine_runtime_construction *construction);
    /* Called after worker shutdown and unbinding, before Machine destruction. */
    lib_status (*save_configuration)(void *context, ibmpc_machine_runtime_instance *machine);
    /* Optional App-owned extensions; absent uses the standard PC commands. */
    lib_status (*configure_extensions)(void *context, ibmpc_machine_backend_machine *machine,
        ibmpc_product_extensions *out_extensions);
} ibmpc_machine_backend_machine_binding;

lib_status ibmpc_machine_backend_configure_machine(const ibmpc_machine_backend_machine_binding *binding,
    const ibmpc_machine_backend_request *request, ibmpc_machine_runtime_config *out_config);
lib_status ibmpc_machine_backend_compose_machine(const ibmpc_machine_backend_machine_binding *binding,
    const ibmpc_machine_backend_request *request, ibmpc_machine_backend_machine *out_machine);
lib_status ibmpc_machine_backend_configure_ui(const ibmpc_machine_backend_request *request,
    ibmpc_product_ui_options *out_ui);

/* NXVM-family commands are registered by each App; shared Product dispatch
 * has no INFO, SPEED or floppy cases. */
lib_status ibmpc_machine_backend_configure_standard_extensions(ibmpc_machine_backend_machine *machine,
    ibmpc_product_extensions *out_extensions);

#endif
