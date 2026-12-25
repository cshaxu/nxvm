#ifndef MYRAIDENII_CORE_COP_OBSERVATION_INTERFACE_H
#define MYRAIDENII_CORE_COP_OBSERVATION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/memory_interface.h"

typedef enum myraidenii_core_cop_operation {
    MYRAIDENII_CORE_COP_OPERATION_NONE,
    MYRAIDENII_CORE_COP_OPERATION_COMMAND,
    MYRAIDENII_CORE_COP_OPERATION_DMA,
    MYRAIDENII_CORE_COP_OPERATION_SORT
} myraidenii_core_cop_operation;

/* Safe logical classification for an already selected COP range. These values
 * describe a range's existing owner role, never its guest address or data. */
typedef enum myraidenii_core_cop_register_role {
    MYRAIDENII_CORE_COP_CONFIG,
    MYRAIDENII_CORE_COP_DECIMAL_INPUT,
    MYRAIDENII_CORE_COP_READ_WRITE,
    MYRAIDENII_CORE_COP_COMMAND,
    MYRAIDENII_CORE_COP_RESULT,
    MYRAIDENII_CORE_COP_RANDOM,
    MYRAIDENII_CORE_COP_DMA_CONFIGURATION,
    MYRAIDENII_CORE_COP_SORT_CONFIGURATION,
    MYRAIDENII_CORE_COP_DMA_TRIGGER,
    MYRAIDENII_CORE_COP_SORT_TRIGGER,
    MYRAIDENII_CORE_COP_UNMODELLED_REGISTER,
    MYRAIDENII_CORE_COP_UNKNOWN_REGISTER
} myraidenii_core_cop_register_role;

typedef enum myraidenii_core_cop_command_admission {
    MYRAIDENII_CORE_COP_COMMAND_ADMISSION_NONE,
    MYRAIDENII_CORE_COP_COMMAND_ADMISSION_PENDING,
    MYRAIDENII_CORE_COP_COMMAND_ADMISSION_INVALID_REQUEST,
    MYRAIDENII_CORE_COP_COMMAND_ADMISSION_UNSUPPORTED
} myraidenii_core_cop_command_admission;

/* This is a bounded failure summary for the Board diagnostic only. It never
 * retains guest payload or execution position. Rejected DMA triggers retain
 * only their selected source, size, destination and relative descriptor values. */
typedef struct myraidenii_core_cop_failure_observation {
    lib_bool valid;
    myraidenii_core_cop_operation operation;
    lib_u16 operation_value;
    lib_u16 dma_source;
    lib_u16 dma_size;
    lib_u16 dma_destination;
    lib_u16 dma_relative;
    lib_u32 physical;
    lib_status status;
} myraidenii_core_cop_failure_observation;

/* Reset clears this aggregate selected-route observation. Its command category
 * identifies only an existing rejection branch, never a command, guest
 * address, descriptor or register value. */
typedef struct myraidenii_core_cop_provider_failure_observation {
    lib_bool valid;
    myraidenii_core_cop_register_role role;
    myraidenii_core_cop_command_admission command_admission;
    x86_core_base_machine_memory_access access;
    lib_status status;
} myraidenii_core_cop_provider_failure_observation;

#endif
