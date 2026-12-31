#include "video.h"

/* The single VGA aperture owns both A000 font uploads and B800 text.
 * Reset requests map 3 with planes 0 and 1 enabled for text. */
const ibmpc_hardware_board_base_display_config app_runos_board_video = {
    /* Approximate mode 3 retrace with the adapter's three frame phases. */
    .text_timing = {720u * 400u, 900u * 447u - 720u * 400u, 900u * 2u},
    .ega_present = LIB_TRUE,
    .ega_personality = IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC,
    .vga_present = LIB_TRUE,
    .ega_sequencer = {
        .aperture_base = IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE,
        .aperture_bytes = IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BYTES,
        .reset = 0x03u,
        .map_mask = 0x03u,
        .memory_mode = 0x02u,
        .planar_ega = LIB_TRUE
    },
    .ega_controllers = {
        .graphics = {0u, 0u, 0u, 0u, 0u, 0x10u, 0x0eu, 0x0fu, 0xffu},
        .attribute = {
            0u, 1u, 2u, 3u, 4u, 5u, 0x14u, 7u,
            0x38u, 0x39u, 0x3au, 0x3bu, 0x3cu, 0x3du, 0x3eu, 0x3fu,
            0x0cu, 0u, 0x0fu, 8u, 0u
        }
    },
    .ports = {
        0x3c0u, 0x3c1u, 0x3c4u, 0x3c5u,
        0x3ceu, 0x3cfu, 0x3d4u, 0x3dau
    }
};
