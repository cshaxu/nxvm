#ifndef DLL_NES_CORE_MACHINE_INTERFACE_H
#define DLL_NES_CORE_MACHINE_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef struct dll_nes_core_machine dll_nes_core_machine;

#define DLL_NES_CORE_MACHINE_TRACE_CAPACITY 16u
#define DLL_NES_CORE_MACHINE_VIDEO_WIDTH 256u
#define DLL_NES_CORE_MACHINE_VIDEO_HEIGHT 240u
#define DLL_NES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY (DLL_NES_CORE_MACHINE_VIDEO_WIDTH * DLL_NES_CORE_MACHINE_VIDEO_HEIGHT)
#define DLL_NES_CORE_MACHINE_BATTERY_BYTE_CAPACITY 8192u

typedef enum dll_nes_core_bus_transfer_kind {
    DLL_NES_CORE_BUS_TRANSFER_READ,
    DLL_NES_CORE_BUS_TRANSFER_WRITE
} dll_nes_core_bus_transfer_kind;

typedef struct dll_nes_core_bus_transfer {
    lib_u16 address;
    lib_u8 value;
    dll_nes_core_bus_transfer_kind kind;
} dll_nes_core_bus_transfer;

typedef enum dll_nes_core_reset_kind {
    DLL_NES_CORE_RESET_POWER,
    DLL_NES_CORE_RESET_WARM
} dll_nes_core_reset_kind;

typedef enum dll_nes_core_machine_stop_reason {
    DLL_NES_CORE_MACHINE_STOP_BUDGET,
    DLL_NES_CORE_MACHINE_STOP_BREAKPOINT,
    DLL_NES_CORE_MACHINE_STOP_UNSUPPORTED_OPCODE,
    DLL_NES_CORE_MACHINE_STOP_UNSUPPORTED_DEVICE,
    DLL_NES_CORE_MACHINE_STOP_BUS_FAILURE
} dll_nes_core_machine_stop_reason;

typedef struct dll_nes_core_machine_options {
    lib_u8 initial_ram_byte;
} dll_nes_core_machine_options;

typedef struct dll_nes_core_observation {
    lib_u8 a;
    lib_u8 x;
    lib_u8 y;
    lib_u8 s;
    lib_u8 p;
    lib_u16 pc;
    lib_u64 cycles;
    lib_u64 instructions;
    lib_bool cartridge_present;
    lib_bool trap_valid;
    dll_nes_core_machine_stop_reason trap_reason;
    lib_u16 trap_pc;
    lib_u16 trap_address;
    lib_u8 trap_opcode;
} dll_nes_core_observation;

typedef struct dll_nes_core_run_result {
    lib_u32 instructions;
    lib_u32 cycles;
    dll_nes_core_machine_stop_reason reason;
    lib_bool trap_valid;
} dll_nes_core_run_result;

/* A copied machine-facing video result.  The Machine adapter owns host-frame
 * conversion; Core only exposes the completed PPU samples and their revision. */
typedef struct dll_nes_core_machine_video {
    lib_u32 revision;
    lib_bool ready;
} dll_nes_core_machine_video;

/* Battery persistence is a Core-owned cartridge image.  The Machine adapter
 * owns its file format and I/O, while Core validates and commits this value. */
typedef struct dll_nes_core_machine_battery {
    lib_u8 mapper;
    lib_u64 identity;
    lib_size byte_count;
    lib_bool dirty;
    lib_u8 bytes[DLL_NES_CORE_MACHINE_BATTERY_BYTE_CAPACITY];
} dll_nes_core_machine_battery;

lib_status dll_nes_core_machine_create(dll_nes_core_machine **out_machine,
    const lib_u8 *rom, lib_size rom_size, const dll_nes_core_machine_options *options);
lib_size dll_nes_core_machine_image_maximum_bytes(void);
lib_bool dll_nes_core_machine_image_normalize_size(const lib_u8 *bytes,
    lib_size *in_out_byte_count);
void dll_nes_core_machine_destroy(dll_nes_core_machine *machine);
lib_status dll_nes_core_machine_reset(dll_nes_core_machine *machine, dll_nes_core_reset_kind kind);
lib_status dll_nes_core_machine_set_interrupt_lines(dll_nes_core_machine *machine,
    lib_bool irq_asserted, lib_bool nmi_asserted);
lib_status dll_nes_core_machine_set_ppu_nmi_line(dll_nes_core_machine *machine, lib_bool asserted);
lib_status dll_nes_core_machine_run(dll_nes_core_machine *machine, lib_u32 instruction_limit,
    lib_u32 cycle_limit, dll_nes_core_run_result *out_result);
lib_status dll_nes_core_machine_debug_step(dll_nes_core_machine *machine, lib_u32 instruction_limit,
    lib_u32 cycle_limit, dll_nes_core_run_result *out_result);
lib_status dll_nes_core_machine_observe(const dll_nes_core_machine *machine, dll_nes_core_observation *out);
lib_status dll_nes_core_machine_peek(const dll_nes_core_machine *machine, lib_u16 address,
    lib_u32 count, lib_u8 *out_bytes);
lib_status dll_nes_core_machine_poke(dll_nes_core_machine *machine, lib_u16 address,
    const lib_u8 *bytes, lib_u32 count);
lib_status dll_nes_core_machine_trace_copy(const dll_nes_core_machine *machine,
    dll_nes_core_bus_transfer *out_transfers, lib_u32 capacity, lib_u32 *out_count);
lib_status dll_nes_core_machine_breakpoint_set(dll_nes_core_machine *machine, lib_u16 address,
    lib_bool enabled);
lib_status dll_nes_core_machine_breakpoint_list(const dll_nes_core_machine *machine,
    lib_u16 *out_addresses, lib_u32 capacity, lib_u32 *out_count);
lib_status dll_nes_core_machine_take_audio(dll_nes_core_machine *machine, lib_i32 *out_samples,
    lib_u16 capacity, lib_u16 *out_count);
lib_status dll_nes_core_machine_copy_video(const dll_nes_core_machine *machine, lib_u16 *out_samples,
    lib_size capacity, dll_nes_core_machine_video *out_video);
lib_status dll_nes_core_machine_set_buttons(dll_nes_core_machine *machine, lib_u8 buttons);
lib_status dll_nes_core_machine_tap_buttons(dll_nes_core_machine *machine, lib_u8 buttons);
lib_status dll_nes_core_machine_clear_transient_buttons(dll_nes_core_machine *machine);
lib_status dll_nes_core_machine_battery_capture(const dll_nes_core_machine *machine,
    dll_nes_core_machine_battery *out_battery);
lib_status dll_nes_core_machine_battery_restore(dll_nes_core_machine *machine,
    const dll_nes_core_machine_battery *battery);
lib_status dll_nes_core_machine_battery_mark_clean(dll_nes_core_machine *machine);

#endif
