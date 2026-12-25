#include "app-my5170/product_binding_interface.h"
#include "app-my5170/machine_construction_interface.h"

const nxvm_product_composition_machine_binding vm_app_machine = {
    .name = "ibm-5170-model-339",
    .cpu = X86_CORE_BASE_CPU_PROFILE_DEFAULT,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    .floppy_format = NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_1200K,
    .bios_count = 2u,
    .firmware = &app_my5170_firmware_assets,
    .prepare = app_my5170_machine_plan_create_5170
};
