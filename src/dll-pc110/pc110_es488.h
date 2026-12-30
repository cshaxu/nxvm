#ifndef DLL_PC110_ES488_H
#define DLL_PC110_ES488_H

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"

#define DLL_PC110_ES488_SAMPLE_CAPACITY 4096u

typedef struct dll_pc110_es488 {
    lib_bool reset_asserted;
    lib_u8 response[2];
    lib_u8 response_count;
    lib_u8 response_index;
    x86_core_base_machine_context *core;
    ibmpc_hardware_board_base_dma_bus *dma;
    ibmpc_hardware_board_base_dma_request_binding dma_binding;
    ibmpc_hardware_board_base_pic_irq_source *irq;
    lib_u64 reset_epoch;
    lib_u64 next_tick;
    lib_u32 period_ticks;
    lib_u32 remaining;
    lib_u32 automatic_block_samples;
    lib_u16 sample_read;
    lib_u16 sample_count;
    lib_u8 samples[DLL_PC110_ES488_SAMPLE_CAPACITY];
    lib_u64 sample_ticks[DLL_PC110_ES488_SAMPLE_CAPACITY];
    lib_u16 sample_periods[DLL_PC110_ES488_SAMPLE_CAPACITY];
    lib_u8 command;
    lib_u8 parameter_count;
    lib_u8 parameters[2];
    lib_bool playing;
    lib_bool automatic;
    lib_bool requested;
    lib_bool paused;
    lib_bool speaker;
} dll_pc110_es488;

lib_status dll_pc110_es488_initialize(dll_pc110_es488 *device,
    x86_core_base_machine_context *core, ibmpc_hardware_board_base_dma_bus *dma,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
void dll_pc110_es488_reset(dll_pc110_es488 *device);
lib_bool dll_pc110_es488_next_deadline(dll_pc110_es488 *device, lib_u64 *out_tick);
void dll_pc110_es488_advance(dll_pc110_es488 *device, lib_u64 tick);
lib_status dll_pc110_es488_install_routes(x86_core_base_machine_context *machine,
    dll_pc110_es488 *device);

#endif
