#ifndef IBMPC_HARDWARE_BOARD_BASE_VADP_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_VADP_INTERFACE_H
#include "ibmpc-hardware/chips/video/video_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct ibmpc_hardware_board_base_vadp ibmpc_hardware_board_base_vadp;
/* Standard EGA planar aperture used by frozen board declarations. */
#define IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE 0x000a0000u
#define IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BYTES 0x00010000u
typedef struct ibmpc_hardware_board_base_display_port_topology {
    lib_u16 attribute_first;
    lib_u16 attribute_last;
    lib_u16 sequencer_first;
    lib_u16 sequencer_last;
    lib_u16 graphics_first;
    lib_u16 graphics_last;
    lib_u16 crtc_first;
    lib_u16 crtc_last;
} ibmpc_hardware_board_base_display_port_topology;

typedef struct ibmpc_hardware_board_base_display_config {
    ibmpc_hardware_chips_video_text_timing text_timing;
    ibmpc_hardware_chips_video_text_glyph_config text_glyphs;
    const ibmpc_hardware_chips_video_cga_memory *cga_memory;
    lib_u8 ega_present;
    ibmpc_hardware_chips_video_ega_personality ega_personality;
    ibmpc_hardware_chips_video_ega_sequencer_config ega_sequencer;
    ibmpc_hardware_chips_video_ega_controller_config ega_controllers;
    ibmpc_hardware_board_base_display_port_topology ports;
    lib_bool vga_present;
    lib_u8 vertical_irq; /* Zero is unconnected; board selects the PIC route. */
} ibmpc_hardware_board_base_display_config;

/* Serialized board adapter owns its video chip and Core routes. Configure
 * preserves the previous chip/routes on failure. Core outlives this handle;
 * destroy only after dispatch stops. Captures return copied values, never a
 * chip or framebuffer pointer. */
lib_status ibmpc_hardware_board_base_vadp_create(x86_core_base_machine_context *machine, ibmpc_hardware_board_base_vadp **out_adapter);
/* Validate the complete board declaration before its routes are admitted. */
lib_bool ibmpc_hardware_board_base_vadp_config_is_valid(const ibmpc_hardware_board_base_display_config *config);
void ibmpc_hardware_board_base_vadp_destroy(ibmpc_hardware_board_base_vadp *adapter);
lib_status ibmpc_hardware_board_base_vadp_configure(ibmpc_hardware_board_base_vadp *adapter,
    const ibmpc_hardware_board_base_display_config *config);
void ibmpc_hardware_board_base_vadp_reset(ibmpc_hardware_board_base_vadp *adapter);
void ibmpc_hardware_board_base_vadp_advance(ibmpc_hardware_board_base_vadp *adapter, lib_u64 ticks);
lib_status ibmpc_hardware_board_base_vadp_observe_bus(const ibmpc_hardware_board_base_vadp *adapter,
    ibmpc_hardware_chips_video_bus_observation *out_observation);
lib_status ibmpc_hardware_board_base_vadp_capture_snapshot(ibmpc_hardware_board_base_vadp *adapter,
    ibmpc_hardware_chips_video_snapshot *out_snapshot);
void ibmpc_hardware_board_base_vadp_observe_snapshot(const ibmpc_hardware_board_base_vadp *adapter,
    lib_u8 acknowledged_generation_valid, lib_u64 acknowledged_generation,
    ibmpc_hardware_chips_video_snapshot_observation *out_observation);
#endif
