#ifndef X86_NXVM_PRODUCT_FACTORY_INTERFACE_H
#define X86_NXVM_PRODUCT_FACTORY_INTERFACE_H

#include "x86-nxvm/product/request_interface.h"
#include "x86-ibmpc/product/entry_interface.h"
#include "x86-ibmpc/product/command_interface.h"
#include "x86-nxvm/product/machine_interface.h"
#include "x86-nxvm/machine/input_interface.h"
#include "x86-nxvm/machine/machine_interface.h"

/* The final product links exactly one immutable request. A zero record
 * preserves the prepared model. Service requests name the reviewed source
 * configuration and a nominal device time axis independent of host speed. */
typedef struct x86_nxvm_product_execution {
    const char *machine_name;
    x86_core_cpu_profile cpu;
    x86_fpu_profile fpu;
    lib_u32 service_rate;
    lib_u32 service_poll_ticks;
    lib_u32 required_capabilities;
    /* Explicitly replace visible-cache or real-address data reload with
     * strict descriptor checks in this service configuration only. */
    lib_bool strict_data_reload;
} x86_nxvm_product_execution;

extern const x86_nxvm_product_execution x86_nxvm_product_execution_request;

/* Fixed composition values and assets outlive Product. prepare interprets the
 * selected Profile and publishes copied construction plus its context on
 * success; failure releases any partial Profile and leaves no candidate. */
typedef struct x86_nxvm_product_machine_binding {
    void *context;
    const char *name;
    const x86_nxvm_product_execution *execution;
    lib_bool allow_strict_data_reload;
    x86_core_cpu_profile cpu;
    x86_fpu_profile fpu;
    /* Product-selected runner policy.  Standard remains the zero/default
     * value, so existing bindings retain their established behavior. */
    x86_nxvm_machine_speed initial_speed;
    x86_nxvm_machine_floppy_format floppy_format;
    lib_size bios_count;
    const x86_nxvm_machine_assets *firmware;
    lib_status (*prepare)(const x86_nxvm_machine_config *config,
        const x86_nxvm_machine_assets *assets, x86_nxvm_machine_construction *out_construction);
    /* Optional construction-stage borrow; context outlives Machine. On failure
     * the factory releases the prepared profile exactly once. */
    lib_status (*attach_context)(void *context, x86_nxvm_machine_construction *construction);
    /* Called after worker shutdown and unbinding, before Machine destruction. */
    lib_status (*save_configuration)(void *context, x86_nxvm_machine *machine);
    /* Optional App-owned extensions; absent uses the standard PC commands. */
    lib_status (*configure_extensions)(void *context, x86_nxvm_product_machine *machine,
        x86_ibmpc_product_command_extensions *out_extensions);
} x86_nxvm_product_machine_binding;

lib_status x86_nxvm_product_configure_machine(const x86_nxvm_product_machine_binding *binding,
    const x86_nxvm_product_request *request, x86_nxvm_machine_config *out_config);
lib_status x86_nxvm_product_compose_machine(const x86_nxvm_product_machine_binding *binding,
    const x86_nxvm_product_request *request, x86_nxvm_product_machine *out_machine);
lib_status x86_nxvm_product_configure_ui(const x86_nxvm_product_request *request,
    x86_ibmpc_product_ui_options *out_ui);

/* NXVM-family commands are registered by each App; shared Product dispatch
 * has no INFO, SPEED or floppy cases. */
lib_status x86_nxvm_product_configure_standard_extensions(x86_nxvm_product_machine *machine,
    x86_ibmpc_product_command_extensions *out_extensions);

#endif
