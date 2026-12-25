#include "nxvm-product/composition/factory_interface.h"

/* 8 M service ticks/s at 596591/4000000 drives PIT at 1193182 Hz.
 * This does not qualify instruction retirement or a physical CPU clock. */
const nxvm_product_composition_execution nxvm_product_composition_execution_request = {
    .machine_name = "default-pc-at",
    .cpu = X86_CORE_BASE_CPU_PROFILE_80386,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    .service_rate = 8000000u,
    .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE
};
