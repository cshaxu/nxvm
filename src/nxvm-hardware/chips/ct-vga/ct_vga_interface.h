/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_CT_VGA_CT_VGA_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_CT_VGA_CT_VGA_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/chips/video/video_values_interface.h"

typedef struct nxvm_hardware_chips_ct_vga_device nxvm_hardware_chips_ct_vga_device;

typedef enum nxvm_hardware_chips_ct_vga_variant {
    NXVM_HARDWARE_CHIPS_CT_VGA_65535,
    NXVM_HARDWARE_CHIPS_CT_VGA_65510
} nxvm_hardware_chips_ct_vga_variant;

#define NXVM_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES (512u * 1024u)
#define NXVM_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT 0x03d6u
#define NXVM_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT 0x03d7u
#define NXVM_HARDWARE_CHIPS_CT_VGA_EXTENSION_REGISTER_COUNT 128u
#define NXVM_HARDWARE_CHIPS_CT_VGA_EXTENSION_CHIP_VERSION 0x00u
#define NXVM_HARDWARE_CHIPS_CT_VGA_65535_CHIP_VERSION 0xc1u
#define NXVM_HARDWARE_CHIPS_CT_VGA_65510_CHIP_VERSION 0x90u

/* One execution owner. The component owns only controller-local register and
 * VRAM state; a board owns CPU port/memory route selection and presentation.
 * The 65510 projects standard VGA text and planar graphics onto a
 * monochrome flat panel. */
lib_status nxvm_hardware_chips_ct_vga_create(nxvm_hardware_chips_ct_vga_variant variant, nxvm_hardware_chips_ct_vga_device **out_chip);
void nxvm_hardware_chips_ct_vga_destroy(nxvm_hardware_chips_ct_vga_device *chip);
void nxvm_hardware_chips_ct_vga_reset(nxvm_hardware_chips_ct_vga_device *chip);

/* The extension index has seven usable bits. XR00 is read-only and identifies
 * the selected variant. The 65510 models revision zero. */
lib_status nxvm_hardware_chips_ct_vga_extension_read(nxvm_hardware_chips_ct_vga_device *chip, lib_u16 port,
    lib_u8 *out_value);
lib_status nxvm_hardware_chips_ct_vga_extension_write(nxvm_hardware_chips_ct_vga_device *chip, lib_u16 port,
    lib_u8 value);

/* L2 standard-VGA compatibility surface.  CT_VGA's standard VGA identity is
 * directly sourced; the precise internal VGA implementation is a bounded
 * compatibility model.  The Board still owns guest port and aperture routes. */
lib_status nxvm_hardware_chips_ct_vga_vga_read(nxvm_hardware_chips_ct_vga_device *chip, lib_u16 port,
    lib_u8 *out_value);
lib_status nxvm_hardware_chips_ct_vga_vga_write(nxvm_hardware_chips_ct_vga_device *chip, lib_u16 port,
    lib_u8 value);

/* Offsets are within the controller's 512 KiB logical display memory. */
lib_status nxvm_hardware_chips_ct_vga_vram_read(const nxvm_hardware_chips_ct_vga_device *chip, lib_u32 offset,
    void *destination, lib_size bytes);
lib_status nxvm_hardware_chips_ct_vga_vram_write(nxvm_hardware_chips_ct_vga_device *chip, lib_u32 offset,
    const void *source, lib_size bytes);

/* VGA CPU aperture access, including 65510 legacy bank selection. Reads
 * load the four hardware latches unless observe_only is true. */
lib_status nxvm_hardware_chips_ct_vga_memory_query(const nxvm_hardware_chips_ct_vga_device *chip, lib_u32 physical,
    lib_size bytes, lib_bool write);
lib_status nxvm_hardware_chips_ct_vga_memory_read(nxvm_hardware_chips_ct_vga_device *chip, lib_u32 physical,
    void *destination, lib_size bytes, lib_bool observe_only);
lib_status nxvm_hardware_chips_ct_vga_memory_write(nxvm_hardware_chips_ct_vga_device *chip, lib_u32 physical,
    const void *source, lib_size bytes);
/* vsync_count is the board-supplied guest vertical-sync count. */
lib_status nxvm_hardware_chips_ct_vga_capture_snapshot(nxvm_hardware_chips_ct_vga_device *chip, lib_u64 vsync_count,
    nxvm_hardware_chips_video_snapshot *out_snapshot);

#endif
