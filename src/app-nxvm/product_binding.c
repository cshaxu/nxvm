#include "app-nxvm/product_binding_interface.h"
#include "app-nxvm/machine_construction_interface.h"

const x86_nxvm_product_machine_binding vm_app_machine = {
    .execution = &x86_nxvm_product_execution_request,
    .name = "default-pc-at",
    .cpu = X86_CORE_CPU_PROFILE_80386,
    .fpu = X86_FPU_PROFILE_NONE,
    .floppy_format = X86_NXVM_MACHINE_FLOPPY_FORMAT_1440K,
    .bios_count = 1u,
    .firmware = &vm_app_firmware,
    .prepare = vm_profile_machine_plan_create_default
};
