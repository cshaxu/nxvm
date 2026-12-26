#ifndef NXVM_HARDWARE_CHIPS_SVGA_SVGA_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_SVGA_SVGA_INTERFACE_H

#include "lib/types/scalar_interface.h"

#define NXVM_HARDWARE_CHIPS_SVGA_FRAME_NS 16666667u
#define NXVM_HARDWARE_CHIPS_SVGA_MIN_BYTES 16777216u
#define NXVM_HARDWARE_CHIPS_SVGA_MAX_BYTES 268435456u
#define NXVM_HARDWARE_CHIPS_SVGA_WIDTH 1920u
#define NXVM_HARDWARE_CHIPS_SVGA_HEIGHT 1080u

/* Caller supplies zeroed state and aligned storage through final unmap.
 * bytes is the immutable backing length in whole 64 KiB banks within
 * MIN_BYTES..MAX_BYTES, independent of PCI aperture rounding.
 * Bank zero releases the VGA aperture. Pending origin is encoded plus one. */
typedef struct nxvm_hardware_chips_svga_device {
    lib_u32 candidate[3];
    lib_u32 bank, period, pending, sequence;
    lib_u32 mode, pitch, origin;
    lib_u32 bytes;
    lib_u32 *pixels;
} nxvm_hardware_chips_svga_device;

typedef struct nxvm_hardware_chips_svga_raster {
    const void *pixels;
    const lib_u32 *palette;
    lib_u32 width, height, stride, format;
} nxvm_hardware_chips_svga_raster;

/* Two register blocks, 16 and 32 bytes. Primary +12 belongs to the
 * integrating board. Extended +16 reads storage bytes and writes the
 * restore candidate mode. Reads start at the requested little-endian lane. */
void nxvm_hardware_chips_svga_reset(nxvm_hardware_chips_svga_device *chip);
lib_u32 nxvm_hardware_chips_svga_read(const nxvm_hardware_chips_svga_device *chip, lib_u16 port);
void nxvm_hardware_chips_svga_write(nxvm_hardware_chips_svga_device *chip, lib_u16 port, lib_u8 bytes, lib_u32 value);
lib_u32 nxvm_hardware_chips_svga_extended_read(const nxvm_hardware_chips_svga_device *chip, lib_u16 port);
void nxvm_hardware_chips_svga_extended_write(nxvm_hardware_chips_svga_device *chip, lib_u16 port, lib_u8 bytes, lib_u32 value);
void nxvm_hardware_chips_svga_retrace(nxvm_hardware_chips_svga_device *chip);
lib_u8 *nxvm_hardware_chips_svga_window(const nxvm_hardware_chips_svga_device *chip);
/* Borrowed for one capture. Palette is the board's current DAC snapshot. */
lib_bool nxvm_hardware_chips_svga_view(const nxvm_hardware_chips_svga_device *chip, const lib_u32 *palette, nxvm_hardware_chips_svga_raster *view);

#endif
