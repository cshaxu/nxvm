#include "app-default/product_binding_interface.h"
#include "app-default/machine_construction_interface.h"

const ibmpc_machine_backend_machine_binding vm_app_machine = {
    .execution = &ibmpc_machine_backend_execution_request,
    .name = "default-pc-at",
    .cpu = X86_CORE_BASE_CPU_PROFILE_80386,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    .floppy_format = IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K,
    .bios_count = 1u,
    .firmware = &app_default_firmware_assets,
    .prepare = app_default_machine_plan_create_default
};
