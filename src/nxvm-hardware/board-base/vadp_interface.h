#ifndef NXVM_HARDWARE_BOARD_BASE_VADP_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_VADP_INTERFACE_H
#include "nxvm-hardware/chips/video/video_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct nxvm_hardware_board_base_vadp nxvm_hardware_board_base_vadp;
/* Standard EGA planar aperture used by frozen board declarations. */
#define NXVM_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE 0x000a0000u
#define NXVM_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BYTES 0x00010000u
typedef struct nxvm_hardware_board_base_display_port_topology {
    lib_u16 attribute_first;
    lib_u16 attribute_last;
    lib_u16 sequencer_first;
    lib_u16 sequencer_last;
    lib_u16 graphics_first;
    lib_u16 graphics_last;
    lib_u16 crtc_first;
    lib_u16 crtc_last;
} nxvm_hardware_board_base_display_port_topology;

typedef struct nxvm_hardware_board_base_display_config {
    nxvm_hardware_chips_video_text_timing text_timing;
    nxvm_hardware_chips_video_text_glyph_config text_glyphs;
    const nxvm_hardware_chips_video_cga_memory *cga_memory;
    lib_u8 ega_present;
    nxvm_hardware_chips_video_ega_personality ega_personality;
    nxvm_hardware_chips_video_ega_sequencer_config ega_sequencer;
    nxvm_hardware_chips_video_ega_controller_config ega_controllers;
    nxvm_hardware_board_base_display_port_topology ports;
    lib_bool vga_present;
    lib_u8 vertical_irq; /* Zero is unconnected; board selects the PIC route. */
} nxvm_hardware_board_base_display_config;

/* Serialized board adapter owns its video chip and Core routes. Configure
 * preserves the previous chip/routes on failure. Core outlives this handle;
 * destroy only after dispatch stops. Captures return copied values, never a
 * chip or framebuffer pointer. */
lib_status nxvm_hardware_board_base_vadp_create(x86_core_base_machine_context *machine, nxvm_hardware_board_base_vadp **out_adapter);
/* Validate the complete board declaration before its routes are admitted. */
lib_bool nxvm_hardware_board_base_vadp_config_is_valid(const nxvm_hardware_board_base_display_config *config);
void nxvm_hardware_board_base_vadp_destroy(nxvm_hardware_board_base_vadp *adapter);
lib_status nxvm_hardware_board_base_vadp_configure(nxvm_hardware_board_base_vadp *adapter,
    const nxvm_hardware_board_base_display_config *config);
void nxvm_hardware_board_base_vadp_reset(nxvm_hardware_board_base_vadp *adapter);
void nxvm_hardware_board_base_vadp_advance(nxvm_hardware_board_base_vadp *adapter, lib_u64 ticks);
lib_status nxvm_hardware_board_base_vadp_observe_bus(const nxvm_hardware_board_base_vadp *adapter,
    nxvm_hardware_chips_video_bus_observation *out_observation);
lib_status nxvm_hardware_board_base_vadp_capture_snapshot(nxvm_hardware_board_base_vadp *adapter,
    nxvm_hardware_chips_video_snapshot *out_snapshot);
void nxvm_hardware_board_base_vadp_observe_snapshot(const nxvm_hardware_board_base_vadp *adapter,
    lib_u8 acknowledged_generation_valid, lib_u64 acknowledged_generation,
    nxvm_hardware_chips_video_snapshot_observation *out_observation);
#endif
