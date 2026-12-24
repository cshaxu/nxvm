/* PC video board adapter: routes and copied display snapshots. */
#ifndef NXVM_BOARD_VADP_H
#define NXVM_BOARD_VADP_H
#include "nxvm-hardware/chips/video/video_interface.h"
#include "nxvm-hardware/board-base/vadp_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"

#define NXVM_BOARD_DEVICE_VADP "CGA Adapter"
#define NXVM_BOARD_VADP_VIDEO_BASE 0x000b8000u
#define NXVM_BOARD_VADP_VIDEO_BYTES 0x00004000u
#define NXVM_BOARD_VADP_TEXT_BASE NXVM_BOARD_VADP_VIDEO_BASE
#define NXVM_BOARD_VADP_TEXT_BYTES NXVM_BOARD_VADP_VIDEO_BYTES
/* Register the full EGA CPU-decode span.  Graphics Controller register 6
 * selects a smaller active window inside this span. */
#define NXVM_BOARD_VADP_EGA_CPU_DECODE_BYTES 0x00020000u
#define NXVM_BOARD_VADP_PORT_ATTRIBUTE 0x03c0u
#define NXVM_BOARD_VADP_PORT_ATTRIBUTE_DATA_READ 0x03c1u
#define NXVM_BOARD_VADP_PORT_SEQUENCER_INDEX 0x03c4u
#define NXVM_BOARD_VADP_PORT_SEQUENCER_DATA 0x03c5u
#define NXVM_BOARD_VADP_PORT_GRAPHICS_INDEX 0x03ceu
#define NXVM_BOARD_VADP_PORT_GRAPHICS_DATA 0x03cfu
#define NXVM_BOARD_VADP_PORT_MONO_CRTC_INDEX 0x03b4u
#define NXVM_BOARD_VADP_PORT_MONO_CRTC_DATA 0x03b5u
#define NXVM_BOARD_VADP_PORT_CRTC_INDEX 0x03d4u
#define NXVM_BOARD_VADP_PORT_CRTC_DATA 0x03d5u
#define NXVM_BOARD_VADP_PORT_MONO_STATUS 0x03bau
#define NXVM_BOARD_VADP_PORT_MONO_LIGHTPEN_LATCH_RESET 0x03bbu
#define NXVM_BOARD_VADP_PORT_MONO_LIGHTPEN_LATCH_SET 0x03bcu
#define NXVM_BOARD_VADP_PORT_MODE 0x03d8u
#define NXVM_BOARD_VADP_PORT_COLOR 0x03d9u
#define NXVM_BOARD_VADP_PORT_STATUS 0x03dau
#define NXVM_BOARD_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT 0x03c2u
#define NXVM_BOARD_VADP_PORT_VGA_MISC_READ 0x03ccu
#define NXVM_BOARD_VADP_PORT_VGA_DAC_MASK 0x03c6u
#define NXVM_BOARD_VADP_PORT_VGA_DAC_READ_INDEX 0x03c7u
#define NXVM_BOARD_VADP_PORT_VGA_DAC_WRITE_INDEX 0x03c8u
#define NXVM_BOARD_VADP_PORT_VGA_DAC_DATA 0x03c9u
#define NXVM_BOARD_VADP_PORT_EGA_INPUT_STATUS_0 0x03c2u
#define NXVM_BOARD_VADP_PORT_EGA_FEATURE_CONTROL_MONO 0x03bau
#define NXVM_BOARD_VADP_PORT_EGA_FEATURE_CONTROL_COLOR 0x03dau
#define NXVM_BOARD_VADP_PORT_CGA_LIGHTPEN_LATCH_RESET 0x03dbu
#define NXVM_BOARD_VADP_PORT_CGA_LIGHTPEN_LATCH_SET 0x03dcu

typedef struct x86_core_machine x86_core_machine;
typedef struct nxvm_board_display_config nxvm_board_display_config;

struct t_vadp {
    x86_video *chip;
    x86_core_machine *machine;
    lib_bool configured;
    lib_bool vga_present;
    nxvm_board_pic_irq_source *irq_source; /* Borrowed; PIC outlives VADP. */
};

lib_status nxvm_board_vadp_initialize(t_vadp *adapter, x86_core_machine *machine);
void nxvm_board_vadp_finalize(t_vadp *adapter);
#endif
