#include "app-nxvm/product_binding_interface.h"
#include "app-nxvm/machine_construction_interface.h"

const nxvm_product_composition_machine_binding vm_app_machine = {
    .execution = &nxvm_product_composition_execution_request,
    .name = "default-pc-at",
    .cpu = X86_CORE_BASE_CPU_PROFILE_80386,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    .floppy_format = NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K,
    .bios_count = 1u,
    .firmware = &app_nxvm_firmware_assets,
    .prepare = app_nxvm_machine_plan_create_default
};
