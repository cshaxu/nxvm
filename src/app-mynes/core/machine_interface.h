#ifndef APP_MYNES_CORE_MACHINE_INTERFACE_H
#define APP_MYNES_CORE_MACHINE_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef struct app_mynes_core_machine app_mynes_core_machine;

#define APP_MYNES_CORE_MACHINE_TRACE_CAPACITY 16u
#define APP_MYNES_CORE_MACHINE_VIDEO_WIDTH 256u
#define APP_MYNES_CORE_MACHINE_VIDEO_HEIGHT 240u
#define APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY (APP_MYNES_CORE_MACHINE_VIDEO_WIDTH * APP_MYNES_CORE_MACHINE_VIDEO_HEIGHT)
#define APP_MYNES_CORE_MACHINE_BATTERY_BYTE_CAPACITY 8192u

typedef enum app_mynes_core_bus_transfer_kind {
    APP_MYNES_CORE_BUS_TRANSFER_READ,
    APP_MYNES_CORE_BUS_TRANSFER_WRITE
} app_mynes_core_bus_transfer_kind;

typedef struct app_mynes_core_bus_transfer {
    lib_u16 address;
    lib_u8 value;
    app_mynes_core_bus_transfer_kind kind;
} app_mynes_core_bus_transfer;

typedef enum app_mynes_core_reset_kind {
    APP_MYNES_CORE_RESET_POWER,
    APP_MYNES_CORE_RESET_WARM
} app_mynes_core_reset_kind;

typedef enum app_mynes_core_machine_stop_reason {
    APP_MYNES_CORE_MACHINE_STOP_BUDGET,
    APP_MYNES_CORE_MACHINE_STOP_BREAKPOINT,
    APP_MYNES_CORE_MACHINE_STOP_UNSUPPORTED_OPCODE,
    APP_MYNES_CORE_MACHINE_STOP_UNSUPPORTED_DEVICE,
    APP_MYNES_CORE_MACHINE_STOP_BUS_FAILURE
} app_mynes_core_machine_stop_reason;

typedef struct app_mynes_core_machine_options {
    lib_u8 initial_ram_byte;
} app_mynes_core_machine_options;

typedef struct app_mynes_core_observation {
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
    app_mynes_core_machine_stop_reason trap_reason;
    lib_u16 trap_pc;
    lib_u16 trap_address;
    lib_u8 trap_opcode;
} app_mynes_core_observation;

typedef struct app_mynes_core_run_result {
    lib_u32 instructions;
    lib_u32 cycles;
    app_mynes_core_machine_stop_reason reason;
    lib_bool trap_valid;
} app_mynes_core_run_result;

/* A copied machine-facing video result.  The Machine adapter owns host-frame
 * conversion; Core only exposes the completed PPU samples and their revision. */
typedef struct app_mynes_core_machine_video {
    lib_u32 revision;
    lib_bool ready;
} app_mynes_core_machine_video;

/* Battery persistence is a Core-owned cartridge image.  The Machine adapter
 * owns its file format and I/O, while Core validates and commits this value. */
typedef struct app_mynes_core_machine_battery {
    lib_u8 mapper;
    lib_u64 identity;
    lib_size byte_count;
    lib_bool dirty;
    lib_u8 bytes[APP_MYNES_CORE_MACHINE_BATTERY_BYTE_CAPACITY];
} app_mynes_core_machine_battery;

lib_status app_mynes_core_machine_create(app_mynes_core_machine **out_machine,
    const lib_u8 *rom, lib_size rom_size, const app_mynes_core_machine_options *options);
lib_size app_mynes_core_machine_image_maximum_bytes(void);
lib_bool app_mynes_core_machine_image_normalize_size(const lib_u8 *bytes,
    lib_size *in_out_byte_count);
void app_mynes_core_machine_destroy(app_mynes_core_machine *machine);
lib_status app_mynes_core_machine_reset(app_mynes_core_machine *machine, app_mynes_core_reset_kind kind);
lib_status app_mynes_core_machine_set_interrupt_lines(app_mynes_core_machine *machine,
    lib_bool irq_asserted, lib_bool nmi_asserted);
lib_status app_mynes_core_machine_set_ppu_nmi_line(app_mynes_core_machine *machine, lib_bool asserted);
lib_status app_mynes_core_machine_run(app_mynes_core_machine *machine, lib_u32 instruction_limit,
    lib_u32 cycle_limit, app_mynes_core_run_result *out_result);
lib_status app_mynes_core_machine_debug_step(app_mynes_core_machine *machine, lib_u32 instruction_limit,
    lib_u32 cycle_limit, app_mynes_core_run_result *out_result);
lib_status app_mynes_core_machine_observe(const app_mynes_core_machine *machine, app_mynes_core_observation *out);
lib_status app_mynes_core_machine_peek(const app_mynes_core_machine *machine, lib_u16 address,
    lib_u32 count, lib_u8 *out_bytes);
lib_status app_mynes_core_machine_poke(app_mynes_core_machine *machine, lib_u16 address,
    const lib_u8 *bytes, lib_u32 count);
lib_status app_mynes_core_machine_trace_copy(const app_mynes_core_machine *machine,
    app_mynes_core_bus_transfer *out_transfers, lib_u32 capacity, lib_u32 *out_count);
lib_status app_mynes_core_machine_breakpoint_set(app_mynes_core_machine *machine, lib_u16 address,
    lib_bool enabled);
lib_status app_mynes_core_machine_breakpoint_list(const app_mynes_core_machine *machine,
    lib_u16 *out_addresses, lib_u32 capacity, lib_u32 *out_count);
lib_status app_mynes_core_machine_take_audio(app_mynes_core_machine *machine, lib_i32 *out_samples,
    lib_u16 capacity, lib_u16 *out_count);
lib_status app_mynes_core_machine_copy_video(const app_mynes_core_machine *machine, lib_u16 *out_samples,
    lib_size capacity, app_mynes_core_machine_video *out_video);
lib_status app_mynes_core_machine_set_buttons(app_mynes_core_machine *machine, lib_u8 buttons);
lib_status app_mynes_core_machine_tap_buttons(app_mynes_core_machine *machine, lib_u8 buttons);
lib_status app_mynes_core_machine_clear_transient_buttons(app_mynes_core_machine *machine);
lib_status app_mynes_core_machine_battery_capture(const app_mynes_core_machine *machine,
    app_mynes_core_machine_battery *out_battery);
lib_status app_mynes_core_machine_battery_restore(app_mynes_core_machine *machine,
    const app_mynes_core_machine_battery *battery);
lib_status app_mynes_core_machine_battery_mark_clean(app_mynes_core_machine *machine);

#endif
