#ifndef DLL_RAIDENII_CORE_COP_OBSERVATION_INTERFACE_H
#define DLL_RAIDENII_CORE_COP_OBSERVATION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/memory_interface.h"

typedef enum dll_raidenii_core_cop_operation {
    DLL_RAIDENII_CORE_COP_OPERATION_NONE,
    DLL_RAIDENII_CORE_COP_OPERATION_COMMAND,
    DLL_RAIDENII_CORE_COP_OPERATION_DMA,
    DLL_RAIDENII_CORE_COP_OPERATION_SORT
} dll_raidenii_core_cop_operation;

/* Safe logical classification for an already selected COP range. These values
 * describe a range's existing owner role, never its guest address or data. */
typedef enum dll_raidenii_core_cop_register_role {
    DLL_RAIDENII_CORE_COP_CONFIG,
    DLL_RAIDENII_CORE_COP_DECIMAL_INPUT,
    DLL_RAIDENII_CORE_COP_READ_WRITE,
    DLL_RAIDENII_CORE_COP_COMMAND,
    DLL_RAIDENII_CORE_COP_RESULT,
    DLL_RAIDENII_CORE_COP_RANDOM,
    DLL_RAIDENII_CORE_COP_DMA_CONFIGURATION,
    DLL_RAIDENII_CORE_COP_SORT_CONFIGURATION,
    DLL_RAIDENII_CORE_COP_DMA_TRIGGER,
    DLL_RAIDENII_CORE_COP_SORT_TRIGGER,
    DLL_RAIDENII_CORE_COP_UNMODELLED_REGISTER,
    DLL_RAIDENII_CORE_COP_UNKNOWN_REGISTER
} dll_raidenii_core_cop_register_role;

typedef enum dll_raidenii_core_cop_command_admission {
    DLL_RAIDENII_CORE_COP_COMMAND_ADMISSION_NONE,
    DLL_RAIDENII_CORE_COP_COMMAND_ADMISSION_PENDING,
    DLL_RAIDENII_CORE_COP_COMMAND_ADMISSION_INVALID_REQUEST,
    DLL_RAIDENII_CORE_COP_COMMAND_ADMISSION_UNSUPPORTED
} dll_raidenii_core_cop_command_admission;

/* This is a bounded failure summary for the Board diagnostic only. It never
 * retains guest payload or execution position. Rejected DMA triggers retain
 * only their selected source, size, destination and relative descriptor values. */
typedef struct dll_raidenii_core_cop_failure_observation {
    lib_bool valid;
    dll_raidenii_core_cop_operation operation;
    lib_u16 operation_value;
    lib_u16 dma_source;
    lib_u16 dma_size;
    lib_u16 dma_destination;
    lib_u16 dma_relative;
    lib_u32 physical;
    lib_status status;
} dll_raidenii_core_cop_failure_observation;

/* Reset clears this aggregate selected-route observation. Its command category
 * identifies only an existing rejection branch, never a command, guest
 * address, descriptor or register value. */
typedef struct dll_raidenii_core_cop_provider_failure_observation {
    lib_bool valid;
    dll_raidenii_core_cop_register_role role;
    dll_raidenii_core_cop_command_admission command_admission;
    x86_core_base_machine_memory_access access;
    lib_status status;
} dll_raidenii_core_cop_provider_failure_observation;

#endif
