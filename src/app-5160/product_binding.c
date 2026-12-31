#include "app-5160/product_binding_interface.h"
#include "app-5160/machine_construction_interface.h"

const ibmpc_machine_backend_machine_binding vm_app_machine = {
    .name = "ibm-5160-model-268",
    .cpu = X86_CORE_BASE_CPU_PROFILE_DEFAULT,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    .floppy_format = IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_360K,
    .bios_count = 1u,
    .firmware = &app_5160_firmware_assets,
    .prepare = app_5160_machine_plan_create_xt
};
