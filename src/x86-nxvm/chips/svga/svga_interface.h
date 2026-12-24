#ifndef X86_NXVM_SVGA_INTERFACE_H
#define X86_NXVM_SVGA_INTERFACE_H

#include "lib/types/scalar_interface.h"

#define X86_SVGA_FRAME_NS 16666667u
#define X86_SVGA_BYTES 16777216u
#define X86_SVGA_WIDTH 1920u
#define X86_SVGA_HEIGHT 1080u

/* Caller supplies zeroed state and aligned storage through final unmap.
 * Bank zero releases the VGA aperture. Pending origin is encoded plus one. */
typedef struct x86_svga {
    lib_u32 candidate[3];
    lib_u32 bank, period, pending, sequence;
    lib_u32 mode, pitch, origin;
    lib_u32 *pixels;
} x86_svga;

typedef struct x86_svga_raster {
    const void *pixels;
    const lib_u32 *palette;
    lib_u32 width, height, stride, format;
} x86_svga_raster;

/* Two register blocks, 16 and 32 bytes. Primary +12 belongs to the
 * integrating board. Reads start at the requested little-endian lane. */
void x86_svga_reset(x86_svga *chip);
lib_u32 x86_svga_read(const x86_svga *chip, lib_u16 port);
void x86_svga_write(x86_svga *chip, lib_u16 port, lib_u8 bytes, lib_u32 value);
lib_u32 x86_svga_extended_read(const x86_svga *chip, lib_u16 port);
void x86_svga_extended_write(x86_svga *chip, lib_u16 port, lib_u8 bytes, lib_u32 value);
void x86_svga_retrace(x86_svga *chip);
lib_u8 *x86_svga_window(const x86_svga *chip);
/* Borrowed for one capture. Palette is the board's current DAC snapshot. */
lib_bool x86_svga_view(const x86_svga *chip, const lib_u32 *palette, x86_svga_raster *view);

#endif
