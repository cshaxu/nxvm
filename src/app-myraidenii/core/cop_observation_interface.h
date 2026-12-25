#ifndef APP_MYRAIDENII_CORE_COP_OBSERVATION_INTERFACE_H
#define APP_MYRAIDENII_CORE_COP_OBSERVATION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/memory_interface.h"

typedef enum app_myraidenii_core_cop_operation {
    APP_MYRAIDENII_CORE_COP_OPERATION_NONE,
    APP_MYRAIDENII_CORE_COP_OPERATION_COMMAND,
    APP_MYRAIDENII_CORE_COP_OPERATION_DMA,
    APP_MYRAIDENII_CORE_COP_OPERATION_SORT
} app_myraidenii_core_cop_operation;

/* Safe logical classification for an already selected COP range. These values
 * describe a range's existing owner role, never its guest address or data. */
typedef enum app_myraidenii_core_cop_register_role {
    APP_MYRAIDENII_CORE_COP_CONFIG,
    APP_MYRAIDENII_CORE_COP_DECIMAL_INPUT,
    APP_MYRAIDENII_CORE_COP_READ_WRITE,
    APP_MYRAIDENII_CORE_COP_COMMAND,
    APP_MYRAIDENII_CORE_COP_RESULT,
    APP_MYRAIDENII_CORE_COP_RANDOM,
    APP_MYRAIDENII_CORE_COP_DMA_CONFIGURATION,
    APP_MYRAIDENII_CORE_COP_SORT_CONFIGURATION,
    APP_MYRAIDENII_CORE_COP_DMA_TRIGGER,
    APP_MYRAIDENII_CORE_COP_SORT_TRIGGER,
    APP_MYRAIDENII_CORE_COP_UNMODELLED_REGISTER,
    APP_MYRAIDENII_CORE_COP_UNKNOWN_REGISTER
} app_myraidenii_core_cop_register_role;

typedef enum app_myraidenii_core_cop_command_admission {
    APP_MYRAIDENII_CORE_COP_COMMAND_ADMISSION_NONE,
    APP_MYRAIDENII_CORE_COP_COMMAND_ADMISSION_PENDING,
    APP_MYRAIDENII_CORE_COP_COMMAND_ADMISSION_INVALID_REQUEST,
    APP_MYRAIDENII_CORE_COP_COMMAND_ADMISSION_UNSUPPORTED
} app_myraidenii_core_cop_command_admission;

/* This is a bounded failure summary for the Board diagnostic only. It never
 * retains guest payload or execution position. Rejected DMA triggers retain
 * only their selected source, size, destination and relative descriptor values. */
typedef struct app_myraidenii_core_cop_failure_observation {
    lib_bool valid;
    app_myraidenii_core_cop_operation operation;
    lib_u16 operation_value;
    lib_u16 dma_source;
    lib_u16 dma_size;
    lib_u16 dma_destination;
    lib_u16 dma_relative;
    lib_u32 physical;
    lib_status status;
} app_myraidenii_core_cop_failure_observation;

/* Reset clears this aggregate selected-route observation. Its command category
 * identifies only an existing rejection branch, never a command, guest
 * address, descriptor or register value. */
typedef struct app_myraidenii_core_cop_provider_failure_observation {
    lib_bool valid;
    app_myraidenii_core_cop_register_role role;
    app_myraidenii_core_cop_command_admission command_admission;
    x86_core_base_machine_memory_access access;
    lib_status status;
} app_myraidenii_core_cop_provider_failure_observation;

#endif
