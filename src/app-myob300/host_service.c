#include "nxvm-product/composition/factory_interface.h"

const nxvm_product_composition_execution nxvm_product_composition_execution_request = {
    .machine_name = "hp-omnibook-300",
    .cpu = X86_CORE_BASE_CPU_PROFILE_AM386SXLV,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    .service_rate = 20000000u,
    .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
        X86_CORE_BASE_MACHINE_CAP_SXLV_EXTERNAL_SMI
};
