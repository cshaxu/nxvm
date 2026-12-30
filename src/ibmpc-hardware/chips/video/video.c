/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/video/video.h"
#define IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE 0x01u
#define IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_LIGHTPEN_TRIGGER 0x02u
#define IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_LIGHTPEN_SWITCH_OPEN 0x04u
#define IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_VERTICAL_RETRACE 0x08u
#define IBMPC_HARDWARE_CHIPS_VIDEO_DEFAULT_ACTIVE_DISPLAY_TICKS 48u
#define IBMPC_HARDWARE_CHIPS_VIDEO_DEFAULT_HORIZONTAL_BLANK_TICKS 8u
#define IBMPC_HARDWARE_CHIPS_VIDEO_DEFAULT_VERTICAL_RETRACE_TICKS 8u
#define IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS 8u
#define IBMPC_HARDWARE_CHIPS_VIDEO_VGA_PLANAR_HEIGHT 480u
#define IBMPC_HARDWARE_CHIPS_VIDEO_EGA_BLANK_PIXEL 16u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_TOTAL 0x00u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED 0x01u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_SYNC_POSITION 0x02u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_SYNC_WIDTH 0x03u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_TOTAL 0x04u
#define IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_VERTICAL_TOTAL 0x06u
#define IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_START_HORIZONTAL_BLANK 0x02u
#define IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_END_HORIZONTAL_BLANK 0x03u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_TOTAL_ADJUST 0x05u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_DISPLAYED 0x06u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OVERFLOW 0x07u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_SYNC_POSITION 0x07u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRT_INTERLACE_SKEW 0x08u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS 0x09u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP 0x0au
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM 0x0bu
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH 0x0cu
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_LOW 0x0du
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_HIGH 0x0eu
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_LOW 0x0fu
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OFFSET 0x13u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_DISPLAY_END 0x12u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_END 0x11u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_START 0x10u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_UNDERLINE_LOCATION 0x14u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_VERTICAL_BLANK 0x15u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_END_VERTICAL_BLANK 0x16u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MODE_CONTROL 0x17u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_LINE_COMPARE 0x18u
#define IBMPC_HARDWARE_CHIPS_VIDEO_MODE_GRAPHICS 0x02u
#define IBMPC_HARDWARE_CHIPS_VIDEO_MODE_80_COLUMN 0x01u
#define IBMPC_HARDWARE_CHIPS_VIDEO_MODE_VIDEO_ENABLE 0x08u
#define IBMPC_HARDWARE_CHIPS_VIDEO_MODE_HIGH_RES 0x10u
#define IBMPC_HARDWARE_CHIPS_VIDEO_MODE_BLINK 0x20u
#define IBMPC_HARDWARE_CHIPS_VIDEO_COLOR_PALETTE_SELECT 0x20u
#define IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_BYTES_PER_ROW 80u
#define IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_ODD_ROW_OFFSET 0x2000u

_Static_assert(IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP <
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT &&
    IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM <
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT &&
    IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH + 1u <
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT &&
    IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_HIGH + 1u <
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT &&
    IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OFFSET < IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT,
    "CRTC constant indices must fit the VADP CRTC register bank");

static lib_i32 ibmpc_hardware_chips_video_ega_display_kind(const ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_kind *out_kind);
static lib_u32 ibmpc_hardware_chips_video_ega_display_address(const ibmpc_hardware_chips_video_device *adapter,
    lib_u16 address, lib_u8 row_scan);
static lib_u16 ibmpc_hardware_chips_video_ega_vertical_displayed(const ibmpc_hardware_chips_video_device *adapter);
static lib_u16 ibmpc_hardware_chips_video_ega_scanout_address(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 column, lib_u16 y, lib_u8 *out_row_scan);
static lib_bool ibmpc_hardware_chips_video_ega_blank_at(const ibmpc_hardware_chips_video_device *adapter, lib_u32 x, lib_u32 y);
static lib_bool ibmpc_hardware_chips_video_ega_cursor_bounds(const ibmpc_hardware_chips_video_device *adapter, lib_u8 height,
    lib_u8 *top, lib_u8 *bottom);
static lib_status ibmpc_hardware_chips_video_capture_text_pixels(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_snapshot *snapshot);

lib_bool ibmpc_hardware_chips_video_memory_range_contains(lib_u32 base, lib_u32 capacity,
    lib_u32 physical, lib_size bytes)
{
    lib_u32 offset;

    if (physical < base) return LIB_FALSE;
    offset = physical - base;
    return offset <= capacity && bytes <= capacity - offset;
}

static lib_i32 ibmpc_hardware_chips_video_is_graphics_mode(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter != LIB_NULL &&
        (adapter->data.mode_control & (IBMPC_HARDWARE_CHIPS_VIDEO_MODE_GRAPHICS |
            IBMPC_HARDWARE_CHIPS_VIDEO_MODE_HIGH_RES)) == IBMPC_HARDWARE_CHIPS_VIDEO_MODE_GRAPHICS;
}

static lib_i32 ibmpc_hardware_chips_video_is_high_res_graphics_mode(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter != LIB_NULL && (adapter->data.mode_control &
        (IBMPC_HARDWARE_CHIPS_VIDEO_MODE_GRAPHICS | IBMPC_HARDWARE_CHIPS_VIDEO_MODE_HIGH_RES)) ==
        (IBMPC_HARDWARE_CHIPS_VIDEO_MODE_GRAPHICS | IBMPC_HARDWARE_CHIPS_VIDEO_MODE_HIGH_RES);
}

static lib_u32 ibmpc_hardware_chips_video_rgbi_color(lib_u8 index)
{
    static const lib_u32 colors[16] = {
        0x000000u, 0x0000aau, 0x00aa00u, 0x00aaaau,
        0xaa0000u, 0xaa00aau, 0xaa5500u, 0xaaaaaau,
        0x555555u, 0x5555ffu, 0x55ff55u, 0x55ffffu,
        0xff5555u, 0xff55ffu, 0xffff55u, 0xffffffu
    };

    return colors[index & 0x0fu];
}

/* EGA's six digital palette bits are r g b R G B,
 * from bit 5 through bit 0. Snapshot RGB expands each primary/secondary
 * pair to the project 0x00..0xff capture range; it is not a monitor model. */
static lib_u32 ibmpc_hardware_chips_video_ega_digital_color(lib_u8 value)
{
    lib_u8 red = (lib_u8)(((value >> 2u) & 1u) * 2u +
        ((value >> 5u) & 1u));
    lib_u8 green = (lib_u8)(((value >> 1u) & 1u) * 2u +
        ((value >> 4u) & 1u));
    lib_u8 blue = (lib_u8)(((value >> 0u) & 1u) * 2u +
        ((value >> 3u) & 1u));

    return ((lib_u32)red * 0x55u << 16u) |
        ((lib_u32)green * 0x55u << 8u) |
        (lib_u32)blue * 0x55u;
}

static lib_u32 ibmpc_hardware_chips_video_ega_palette_color(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 value)
{
    return adapter != LIB_NULL && adapter->data.vga_configured ?
        ibmpc_hardware_chips_video_rgbi_color(value & 0x0fu) : ibmpc_hardware_chips_video_ega_digital_color(value & 0x3fu);
}

static lib_i32 ibmpc_hardware_chips_video_ega_output_active(const ibmpc_hardware_chips_video_device *adapter);
static lib_u8 ibmpc_hardware_chips_video_ega_diagnostic(const ibmpc_hardware_chips_video_device *adapter);

static void ibmpc_hardware_chips_video_graphics_palette(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 palette[4])
{
    lib_i32 alternate;
    lib_i32 intensified;

    if (adapter == LIB_NULL || palette == LIB_NULL) return;
    alternate = (adapter->data.color_select &
        IBMPC_HARDWARE_CHIPS_VIDEO_COLOR_PALETTE_SELECT) != 0u;
    intensified = (adapter->data.color_select & 0x10u) != 0u;
    palette[0] = ibmpc_hardware_chips_video_rgbi_color(adapter->data.color_select);
    palette[1] = ibmpc_hardware_chips_video_rgbi_color((alternate ? 3u : 2u) |
        (intensified ? 8u : 0u));
    palette[2] = ibmpc_hardware_chips_video_rgbi_color((alternate ? 5u : 4u) |
        (intensified ? 8u : 0u));
    palette[3] = ibmpc_hardware_chips_video_rgbi_color((alternate ? 7u : 6u) |
        (intensified ? 8u : 0u));
    if ((adapter->data.ega_controller_configured &&
        !ibmpc_hardware_chips_video_ega_output_active(adapter)) ||
        (!adapter->data.ega_controller_configured &&
        (adapter->data.mode_control & IBMPC_HARDWARE_CHIPS_VIDEO_MODE_VIDEO_ENABLE) == 0u)) {
        palette[0] = 0u;
        palette[1] = 0u;
        palette[2] = 0u;
        palette[3] = 0u;
    }
}

static void ibmpc_hardware_chips_video_high_res_palette(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 palette[IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES])
{
    if (adapter == LIB_NULL || palette == LIB_NULL) return;
    palette[0] = 0u;
    palette[1] = (adapter->data.mode_control & IBMPC_HARDWARE_CHIPS_VIDEO_MODE_VIDEO_ENABLE) != 0u ?
        ibmpc_hardware_chips_video_rgbi_color(adapter->data.color_select & 0x0fu) : 0u;
}

static lib_bool ibmpc_hardware_chips_video_active_ega_aperture(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 *out_base, lib_u32 *out_bytes);

static lib_i32 ibmpc_hardware_chips_video_ega_output_active(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter != LIB_NULL && adapter->data.ega_planar_enabled &&
        adapter->data.ega_planar_vram != LIB_NULL &&
        adapter->data.ega_sequencer_configured &&
        (adapter->data.sequencer[0] & 0x03u) == 0x03u &&
        adapter->data.ega_controller_configured &&
        (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MODE_CONTROL] & 0x10u) == 0u &&
        (adapter->data.graphics[5] & 0x04u) == 0u &&
        adapter->data.attribute_display_enabled;
}

/* CPU access to the EGA aperture is a mapping decision, not a presentation
 * decision.  In particular, firmware may clear text memory while display
 * output is disabled.  Letting that access fall through to ordinary RAM
 * creates a second owner for video state and corrupts board aliases which
 * legitimately reuse the conventional video-hole backing. */
static lib_i32 ibmpc_hardware_chips_video_ega_aperture_mapped(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter != LIB_NULL && adapter->data.ega_planar_enabled &&
        adapter->data.ega_planar_vram != LIB_NULL && adapter->data.ega_sequencer_configured &&
        (adapter->data.sequencer[0] & 0x03u) == 0x03u &&
        adapter->data.ega_controller_configured;
}

static lib_bool ibmpc_hardware_chips_video_ega_cpu_memory_disabled(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter->data.ega_controller_configured && !adapter->data.vga_configured &&
        (adapter->data.ega_miscellaneous_output & 0x02u) == 0u;
}

static lib_i32 ibmpc_hardware_chips_video_ega_cpu_aperture_active(const ibmpc_hardware_chips_video_device *adapter)
{
    return ibmpc_hardware_chips_video_ega_aperture_mapped(adapter) &&
        (adapter->data.graphics[5] & 0x04u) == 0u &&
        !ibmpc_hardware_chips_video_ega_cpu_memory_disabled(adapter);
}

static lib_i32 ibmpc_hardware_chips_video_ega_planar_active(const ibmpc_hardware_chips_video_device *adapter)
{
    return ibmpc_hardware_chips_video_ega_output_active(adapter) &&
        (adapter->data.graphics[6] & 0x01u) != 0u;
}

static lib_bool ibmpc_hardware_chips_video_ega_text_storage_owned(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter->data.ega_controller_configured && !adapter->data.vga_configured &&
        adapter->data.ega_planar_enabled && adapter->data.ega_planar_vram != LIB_NULL &&
        (adapter->data.graphics[6] & 1u) == 0u && !ibmpc_hardware_chips_video_is_graphics_mode(adapter);
}

static lib_i32 ibmpc_hardware_chips_video_vga_chain4_active(const ibmpc_hardware_chips_video_device *adapter)
{
    return ibmpc_hardware_chips_video_ega_cpu_aperture_active(adapter) &&
        adapter->data.vga_configured && (adapter->data.sequencer[4] & 0x08u) != 0u;
}

static lib_i32 ibmpc_hardware_chips_video_vga_mode13_active(const ibmpc_hardware_chips_video_device *adapter)
{
    return ibmpc_hardware_chips_video_vga_chain4_active(adapter) &&
        (adapter->data.graphics[5] & 0x40u) != 0u;
}

static lib_i32 ibmpc_hardware_chips_video_ega_planar_display_active(const ibmpc_hardware_chips_video_device *adapter)
{
    ibmpc_hardware_chips_video_kind kind;

    return ibmpc_hardware_chips_video_ega_planar_active(adapter) &&
        ibmpc_hardware_chips_video_ega_display_kind(adapter, &kind);
}

static lib_u8 ibmpc_hardware_chips_video_rotate_right(lib_u8 value, lib_u8 count)
{
    count &= 7u;
    return count == 0u ? value : (lib_u8)((value >> count) |
        (value << (8u - count)));
}

static lib_u8 ibmpc_hardware_chips_video_logical_operation(lib_u8 operation,
    lib_u8 source, lib_u8 latch)
{
    switch (operation & 0x03u) {
    case 1u: return source & latch;
    case 2u: return source | latch;
    case 3u: return source ^ latch;
    default: return source;
    }
}

static lib_u8 ibmpc_hardware_chips_video_ega_color_compare(
    const ibmpc_hardware_chips_video_device *adapter, const lib_u8 *latches)
{
    lib_u8 value = 0xffu;
    lib_u8 plane;

    if (adapter == LIB_NULL) return 0u;
    for (plane = 0u; plane < IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES; ++plane) {
        /* VGA selects participating planes. Preserve the legacy EGA
         * ignore mask used by the existing boards. */
        const lib_bool selected = (adapter->data.graphics[7] & (1u << plane)) != 0u;
        if (selected != adapter->data.vga_configured) continue;
        value &= (adapter->data.graphics[2] & (1u << plane)) != 0u ?
            latches[plane] : (lib_u8)~latches[plane];
    }
    return value;
}

static lib_u8 ibmpc_hardware_chips_video_ega_write_source(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 mode, lib_u8 input, lib_u8 plane)
{
    if (mode == 2u) return (input & (1u << plane)) != 0u ? 0xffu : 0u;
    return mode == 3u || (adapter->data.graphics[1] & (1u << plane)) != 0u ?
        (adapter->data.graphics[0] & (1u << plane)) != 0u ? 0xffu : 0u :
        input;
}

static lib_u32 ibmpc_hardware_chips_video_ega_planar_offset(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical)
{
    lib_u32 aperture_base;
    lib_u32 aperture_bytes;
    lib_u32 offset;

    if (!ibmpc_hardware_chips_video_active_ega_aperture(adapter, &aperture_base,
        &aperture_bytes)) return 0u;
    offset = physical - aperture_base;
    if (aperture_bytes == 0x00020000u) offset &= 0x0000ffffu;
    else if (aperture_bytes == 0x00008000u) offset &= 0x00007fffu;
    if (!adapter->data.vga_configured && (adapter->data.graphics[6] & 0x02u) != 0u) {
        const lib_bool high_page =
            (adapter->data.ega_miscellaneous_output & 0x20u) != 0u;
        /* Retained 256-KiB store: 128-KiB mapping selects A16, other
         * mappings use the programmed CPU page. Replace A0, not all bits. */
        offset = (offset & ~1u) | (aperture_bytes == 0x00020000u ?
            ((physical - aperture_base) >> 16u) & 1u : high_page);
    }
    if ((adapter->data.sequencer[4] & 0x02u) == 0u) offset &= 0x00003fffu;
    return offset;
}

static lib_i32 ibmpc_hardware_chips_video_ega_cpu_aperture_contains(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_size bytes)
{
    return ibmpc_hardware_chips_video_ega_cpu_aperture_active(adapter) &&
        ibmpc_hardware_chips_video_ega_aperture_contains(adapter, physical, bytes);
}

static lib_status ibmpc_hardware_chips_video_ega_planar_read(ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_u8 *destination,
    lib_size bytes, lib_bool observe_only)
{
    lib_size index;

    if (adapter == LIB_NULL || destination == LIB_NULL ||
        !ibmpc_hardware_chips_video_ega_aperture_mapped(adapter)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    if (!ibmpc_hardware_chips_video_ega_cpu_aperture_contains(adapter, physical, bytes)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    const lib_bool chained = ibmpc_hardware_chips_video_vga_chain4_active(adapter);
    for (index = 0u; index < bytes; ++index) {
        lib_u32 address = physical + (lib_u32)index;
        lib_u32 offset = ibmpc_hardware_chips_video_ega_planar_offset(adapter, address) >> (chained ? 2u : 0u);
        lib_u8 plane;
        lib_u8 latches[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES];

        for (plane = 0u; plane < IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES; ++plane) {
            latches[plane] = adapter->data.ega_planar_vram
                [(lib_size)plane * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES + offset];
        }
        if (!observe_only)
            lib_memory_copy(adapter->data.ega_latches, latches, sizeof(latches));
        if ((adapter->data.graphics[5] & 0x08u) != 0u) {
            destination[index] = ibmpc_hardware_chips_video_ega_color_compare(adapter, latches);
        } else {
            lib_u8 map = adapter->data.graphics[4];

            if (chained) map = (lib_u8)(address & 3u);
            else if (!adapter->data.vga_configured && map < IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES &&
                (adapter->data.graphics[5] & 0x10u) != 0u)
                map = (lib_u8)((map & 2u) | (address & 1u));

            destination[index] = map < IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES ?
                latches[map] : 0u;
        }
    }
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_chips_video_ega_planar_write(ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, const lib_u8 *source,
    lib_size bytes)
{
    lib_size index;

    if (adapter == LIB_NULL || source == LIB_NULL ||
        !ibmpc_hardware_chips_video_ega_aperture_mapped(adapter)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    if (!ibmpc_hardware_chips_video_ega_cpu_aperture_contains(adapter, physical, bytes)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    const lib_u8 mode = adapter->data.graphics[5] & 3u;
    if (!adapter->data.vga_configured && mode == 3u) {
        return LIB_STATUS_UNSUPPORTED;
    }
    const lib_bool chained = ibmpc_hardware_chips_video_vga_chain4_active(adapter);
    for (index = 0u; index < bytes; ++index) {
        lib_u32 address = physical + (lib_u32)index;
        lib_u32 offset = ibmpc_hardware_chips_video_ega_planar_offset(adapter, address) >> (chained ? 2u : 0u);
        lib_u8 write_mask = adapter->data.sequencer[2];
        lib_u8 bit_mask = adapter->data.graphics[8];
        lib_u8 plane;

        /* VGA mode 3 uses the rotated host byte as a stencil for Set/Reset. */
        const lib_u8 input = mode == 0u || mode == 3u ?
            ibmpc_hardware_chips_video_rotate_right(source[index], adapter->data.graphics[3]) : source[index];
        if (mode == 3u) bit_mask &= input;

        if (chained) write_mask &= (lib_u8)(1u << (address & 3u));
        else if (!adapter->data.vga_configured && (adapter->data.sequencer[4] & 4u) == 0u)
            write_mask &= (address & 1u) != 0u ? 0x0au : 0x05u;
        for (plane = 0u; plane < IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES; ++plane) {
            if (!(write_mask & (1u << plane))) continue;
            lib_u8 *target = adapter->data.ega_planar_vram +
                (lib_size)plane * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES + offset;
            const lib_u8 latch = adapter->data.ega_latches[plane];
            if (mode == 1u) {
                *target = latch;
                continue;
            }
            const lib_u8 value = ibmpc_hardware_chips_video_ega_write_source(adapter, mode, input, plane);
            const lib_u8 merged = ibmpc_hardware_chips_video_logical_operation(
                adapter->data.graphics[3] >> 3, value, latch);
            *target = (lib_u8)((merged & bit_mask) | (latch & (lib_u8)~bit_mask));
        }
    }
    ibmpc_hardware_chips_video_mark_dirty(adapter);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_chips_video_ega_planar_query(ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_size bytes,
    lib_bool write)
{
    if (adapter == LIB_NULL ||
        (write != LIB_FALSE && write != LIB_TRUE) ||
        !ibmpc_hardware_chips_video_ega_cpu_aperture_contains(adapter, physical, bytes)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_chips_video_cga_logical_raster_active(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter != LIB_NULL && !adapter->data.ega_controller_configured &&
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED] != 0u &&
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_DISPLAYED] != 0u;
}

static lib_u32 ibmpc_hardware_chips_video_cga_scanlines_per_row(const ibmpc_hardware_chips_video_device *adapter)
{
    return (lib_u32)adapter->data.crtc[
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] + 1u;
}

static lib_u32 ibmpc_hardware_chips_video_cga_clocks_per_character(const ibmpc_hardware_chips_video_device *adapter)
{
    return (adapter->data.mode_control & IBMPC_HARDWARE_CHIPS_VIDEO_MODE_80_COLUMN) != 0u ? 1u : 2u;
}

static lib_u32 ibmpc_hardware_chips_video_cga_logical_raster_period(const ibmpc_hardware_chips_video_device *adapter)
{
    lib_u32 rows = (lib_u32)adapter->data.crtc[
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_TOTAL] + 1u;
    lib_u32 scanlines = rows * ibmpc_hardware_chips_video_cga_scanlines_per_row(adapter) +
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_TOTAL_ADJUST];

    return scanlines * ((lib_u32)adapter->data.crtc[
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_TOTAL] + 1u) * ibmpc_hardware_chips_video_cga_clocks_per_character(adapter);
}

static lib_u16 ibmpc_hardware_chips_video_text_columns(const ibmpc_hardware_chips_video_device *adapter)
{
    lib_u16 columns;

    if (ibmpc_hardware_chips_video_ega_text_storage_owned(adapter))
        return (lib_u16)adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED] + 1u;
    if (!ibmpc_hardware_chips_video_cga_logical_raster_active(adapter)) return adapter->data.columns;
    columns = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED];
    return columns > IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS ? IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS :
        columns;
}

static lib_u16 ibmpc_hardware_chips_video_text_rows(const ibmpc_hardware_chips_video_device *adapter)
{
    lib_u16 rows;

    if (ibmpc_hardware_chips_video_ega_text_storage_owned(adapter))
        return (lib_u16)(ibmpc_hardware_chips_video_ega_vertical_displayed(adapter) /
            ((lib_u16)adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] + 1u));
    if (!ibmpc_hardware_chips_video_cga_logical_raster_active(adapter)) return adapter->data.rows;
    rows = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_DISPLAYED];
    return rows > IBMPC_HARDWARE_CHIPS_VIDEO_CGA_TEXT_MAX_ROWS ? IBMPC_HARDWARE_CHIPS_VIDEO_CGA_TEXT_MAX_ROWS : rows;
}

static lib_i32 ibmpc_hardware_chips_video_supported_crtc_index(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 index)
{
    if (adapter == LIB_NULL || index >= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT) return LIB_FALSE;
    if (!adapter->data.ega_controller_configured) return index <= 0x11u;
    return index <= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_EGA_LAST;
}

static lib_i32 ibmpc_hardware_chips_video_crtc_index_readable(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 index)
{
    if (!ibmpc_hardware_chips_video_supported_crtc_index(adapter, index)) return LIB_FALSE;
    if (!adapter->data.ega_controller_configured) {
        return index >= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_HIGH;
    }
    return index >= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH &&
        index <= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_LOW;
}

static lib_i32 ibmpc_hardware_chips_video_crtc_index_writable(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 index)
{
    if (!ibmpc_hardware_chips_video_supported_crtc_index(adapter, index)) return LIB_FALSE;
    return adapter->data.ega_controller_configured ||
        index <= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_LOW;
}

static lib_u8 ibmpc_hardware_chips_video_crtc_mask(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 index)
{
    if (adapter != LIB_NULL && adapter->data.ega_controller_configured) {
        switch (index) {
        case 0x03u: return 0x7fu;
        case 0x07u: return 0x3fu;
        case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP:
            return adapter->data.vga_configured ? 0x3fu : 0x1fu;
        case IBMPC_HARDWARE_CHIPS_VIDEO_CRT_INTERLACE_SKEW:
        case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS:
        case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_UNDERLINE_LOCATION:
        case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_END_VERTICAL_BLANK:
            return 0x1fu;
        case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM: return 0x7fu;
        case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_END: return 0x3fu;
        default: return 0xffu;
        }
    }
    switch (index) {
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_TOTAL:
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_DISPLAYED:
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_SYNC_POSITION:
        return 0x7fu;
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_TOTAL_ADJUST:
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS:
        return 0x1fu;
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP:
        return 0x7fu;
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM:
        return 0x1fu;
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH:
    case IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_HIGH:
        return 0x3fu;
    default:
        return 0xffu;
    }
}

static lib_u16 ibmpc_hardware_chips_video_crtc_word(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 high_index)
{
    lib_u8 low_index = (lib_u8)(high_index + 1u);

    if (adapter == LIB_NULL || !ibmpc_hardware_chips_video_supported_crtc_index(adapter,
            high_index) || !ibmpc_hardware_chips_video_supported_crtc_index(adapter, low_index)) {
        return 0u;
    }
    return (lib_u16)(((lib_u16)adapter->data.crtc[high_index] << 8) |
        adapter->data.crtc[low_index]);
}

static lib_u16 ibmpc_hardware_chips_video_ega_vertical_displayed(
    const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter == LIB_NULL ? 0u : (lib_u16)(
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_DISPLAY_END] +
        ((adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OVERFLOW] & 0x02u) << 7u) + 1u);
}

static lib_u32 ibmpc_hardware_chips_video_ega_horizontal_scale(const ibmpc_hardware_chips_video_device *adapter)
{
    return (adapter->data.sequencer[1] & 8u) != 0u ? 2u : 1u;
}

static lib_u32 ibmpc_hardware_chips_video_ega_character_dots(const ibmpc_hardware_chips_video_device *adapter)
{
    return ((adapter->data.sequencer[1] & 1u) != 0u ? 8u : 9u) *
        ibmpc_hardware_chips_video_ega_horizontal_scale(adapter);
}

static lib_u32 ibmpc_hardware_chips_video_ega_display_skew_pixels(const ibmpc_hardware_chips_video_device *adapter)
{
    return ((adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_END_HORIZONTAL_BLANK] >> 5u) & 3u) *
        ((adapter->data.sequencer[1] & 1u) != 0u ? 8u : 9u);
}

static lib_u32 ibmpc_hardware_chips_video_ega_vertical_scale(const ibmpc_hardware_chips_video_device *adapter)
{
    return (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MODE_CONTROL] & 4u) != 0u ? 2u : 1u;
}

static lib_u8 ibmpc_hardware_chips_video_ega_underline_scan(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_UNDERLINE_LOCATION] + 1u;
}

static lib_bool ibmpc_hardware_chips_video_ega_text_requires_pixels(const ibmpc_hardware_chips_video_device *adapter)
{
    const lib_u32 height = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] + 1u;
    const lib_u32 displayed = ibmpc_hardware_chips_video_ega_vertical_displayed(adapter);
    const lib_u32 compare = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_LINE_COMPARE] |
        ((lib_u32)(adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OVERFLOW] & 0x10u) << 4u);

    /* A normal 8- or 9-dot text grid remains a text frame: the Console owns
     * that logical representation.  Escalate only when a programmed feature
     * changes the grid into a raster the Console cannot represent. */
    if (adapter->data.attribute[19] != 0u ||
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRT_INTERLACE_SKEW] != 0u ||
        displayed % height != 0u || compare < displayed - 1u ||
        ibmpc_hardware_chips_video_ega_vertical_scale(adapter) != 1u ||
        (height > 1u && (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MODE_CONTROL] & 3u) != 3u) ||
        (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MODE_CONTROL] & 8u) != 0u ||
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED] >= IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS ||
        displayed / height > IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS) return LIB_TRUE;
    for (lib_u32 column = 0u;
            column <= adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED]; ++column)
        if (ibmpc_hardware_chips_video_ega_blank_at(adapter, ibmpc_hardware_chips_video_ega_display_skew_pixels(adapter) + column *
                ((adapter->data.sequencer[1] & 1u) != 0u ? 8u : 9u), 0u)) return LIB_TRUE;
    for (lib_u32 y = 0u; y < displayed; ++y)
        if (ibmpc_hardware_chips_video_ega_blank_at(adapter, ibmpc_hardware_chips_video_ega_display_skew_pixels(adapter), y))
            return LIB_TRUE;
    if ((adapter->data.attribute[16] & 8u) != 0u ||
        ibmpc_hardware_chips_video_ega_underline_scan(adapter) < height) {
        /* Inspect actual cells at capture, not on every deadline query. */
        for (lib_u16 y = 0u; y < displayed; y += (lib_u16)height) {
            for (lib_u32 column = 0u;
                    column <= adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED]; ++column) {
                lib_u8 row_scan;
                const lib_u16 address = ibmpc_hardware_chips_video_ega_scanout_address(adapter, column, y, &row_scan);
                const lib_u32 offset = ibmpc_hardware_chips_video_ega_display_address(adapter, address, row_scan);
                const lib_u8 attribute = adapter->data.ega_planar_vram[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES + offset];

                if (((adapter->data.attribute[16] & 8u) != 0u && (attribute & 0x80u) != 0u) ||
                    (ibmpc_hardware_chips_video_ega_underline_scan(adapter) < height && (attribute & 0x77u) == 1u))
                    return LIB_TRUE;
            }
        }
    }
    return LIB_FALSE;
}

static lib_i32 ibmpc_hardware_chips_video_ega_display_kind(const ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_kind *out_kind)
{
    lib_u16 horizontal;
    lib_u16 vertical;

    if (adapter == LIB_NULL || out_kind == LIB_NULL) return LIB_FALSE;
    horizontal = (lib_u16)adapter->data.crtc[
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED] + 1u;
    vertical = (lib_u16)(ibmpc_hardware_chips_video_ega_vertical_displayed(adapter) *
        ibmpc_hardware_chips_video_ega_vertical_scale(adapter));
    if (horizontal == 40u && vertical == 200u) {
        *out_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16;
        return LIB_TRUE;
    }
    if (horizontal == 80u && vertical == 200u) {
        *out_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X200X16;
        return LIB_TRUE;
    }
    if (adapter->data.vga_configured && horizontal == 80u &&
        vertical == IBMPC_HARDWARE_CHIPS_VIDEO_VGA_PLANAR_HEIGHT) {
        *out_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16;
        return LIB_TRUE;
    }
    if (horizontal == 80u && vertical == 350u) {
        *out_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X350X16;
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

void ibmpc_hardware_chips_video_mark_dirty(ibmpc_hardware_chips_video_device *adapter)
{
    if (adapter != LIB_NULL) ++adapter->data.dirty_generation;
}

static lib_i32 ibmpc_hardware_chips_video_sequencer_index_supported(lib_u8 index)
{
    return index == 0u || index == 1u || index == 2u || index == 3u || index == 4u;
}

static lib_u8 ibmpc_hardware_chips_video_sequencer_mask(const ibmpc_hardware_chips_video_device *adapter, lib_u8 index)
{
    switch (index) {
    case 0u: return 0x03u;
    case 1u: return adapter->data.vga_configured ? 0x3du : 0x0fu;
    case 2u: return 0x0fu;
    case 3u: return adapter->data.vga_configured ? 0x3fu : 0x0fu;
    case 4u: return adapter->data.vga_configured ? 0x0eu : 0x07u;
    default: return 0u;
    }
}

static lib_i32 ibmpc_hardware_chips_video_graphics_index_supported(lib_u8 index)
{
    return index < IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_REGISTER_COUNT;
}

static lib_u8 ibmpc_hardware_chips_video_graphics_mask(lib_u8 index)
{
    static const lib_u8 masks[IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_REGISTER_COUNT] = {
        0x0fu, 0x0fu, 0x0fu, 0x1fu, 0x07u, 0x7fu, 0x0fu, 0x0fu, 0xffu
    };

    return ibmpc_hardware_chips_video_graphics_index_supported(index) ? masks[index] : 0u;
}

static lib_i32 ibmpc_hardware_chips_video_attribute_index_supported(lib_u8 index)
{
    return index < 20u;
}

static lib_u8 ibmpc_hardware_chips_video_attribute_mask(lib_u8 index)
{
    if (index < 16u) return 0x3fu;
    switch (index) {
    case 16u: return 0x0fu;
    case 17u: return 0x3fu;
    case 18u: return 0x3fu;
    case 19u: return 0x0fu;
    case 20u: return 0x0fu;
    default: return 0u;
    }
}

static lib_bool ibmpc_hardware_chips_video_active_ega_aperture(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 *out_base, lib_u32 *out_bytes)
{
    lib_u8 map_select;

    if (adapter == LIB_NULL || out_base == LIB_NULL || out_bytes == LIB_NULL) {
        return LIB_FALSE;
    }
    *out_base = adapter->data.ega_sequencer.aperture_base;
    *out_bytes = adapter->data.ega_sequencer.aperture_bytes;
    if (!adapter->data.ega_controller_configured) return LIB_TRUE;
    map_select = (adapter->data.graphics[6] >> 2) & 0x03u;
    switch (map_select) {
    case 0u:
        *out_base = 0x000a0000u;
        *out_bytes = 0x00020000u;
        break;
    case 1u:
        *out_base = 0x000a0000u;
        *out_bytes = 0x00010000u;
        break;
    case 2u:
        *out_base = 0x000b0000u;
        *out_bytes = 0x00008000u;
        break;
    default:
        *out_base = 0x000b8000u;
        *out_bytes = 0x00008000u;
        break;
    }
    return LIB_TRUE;
}

static void ibmpc_hardware_chips_video_reset_sequencer(ibmpc_hardware_chips_video_device *adapter)
{
    if (adapter == LIB_NULL || !adapter->data.ega_sequencer_configured) return;
    adapter->data.sequencer_index = 0u;
    adapter->data.sequencer[0] = adapter->data.ega_sequencer.reset &
        ibmpc_hardware_chips_video_sequencer_mask(adapter, 0u);
    adapter->data.sequencer[1] = adapter->data.ega_sequencer.clocking_mode &
        ibmpc_hardware_chips_video_sequencer_mask(adapter, 1u);
    adapter->data.sequencer[2] = adapter->data.ega_sequencer.map_mask &
        ibmpc_hardware_chips_video_sequencer_mask(adapter, 2u);
    adapter->data.sequencer[4] = adapter->data.ega_sequencer.memory_mode &
        ibmpc_hardware_chips_video_sequencer_mask(adapter, 4u);
}

static void ibmpc_hardware_chips_video_reset_ega_controllers(ibmpc_hardware_chips_video_device *adapter)
{
    if (adapter == LIB_NULL || !adapter->data.ega_controller_configured) return;
    adapter->data.graphics_index = 0u;
    lib_memory_copy(adapter->data.graphics, adapter->data.ega_controller.graphics,
        sizeof(adapter->data.graphics));
    adapter->data.attribute_index = 0u;
    lib_memory_copy(adapter->data.attribute, adapter->data.ega_controller.attribute,
        sizeof(adapter->data.attribute));
    adapter->data.attribute_data_phase = LIB_FALSE;
    adapter->data.attribute_display_enabled = LIB_TRUE;
}

static void ibmpc_hardware_chips_video_normalize_ega_controllers(
    ibmpc_hardware_chips_video_ega_controller_config *config)
{
    lib_u8 index;

    if (config == LIB_NULL) return;
    for (index = 0u; index < IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_REGISTER_COUNT; ++index) {
        config->graphics[index] &= ibmpc_hardware_chips_video_graphics_mask(index);
    }
    for (index = 0u; index < IBMPC_HARDWARE_CHIPS_VIDEO_ATTRIBUTE_REGISTER_COUNT; ++index) {
        config->attribute[index] &= ibmpc_hardware_chips_video_attribute_mask(index);
    }
}

static void ibmpc_hardware_chips_video_ega_write_observer(ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_size bytes)
{
    lib_u64 write_end;
    lib_u64 aperture_end;

    /* This observer owns presentation freshness for both planar EGA and the
     * non-planar memory-backed EGA configuration.  CPU mapping still belongs
     * to the planar provider when present; requiring that provider here made
     * the non-planar path silently miss real writes. */
    if (adapter == LIB_NULL || !adapter->data.ega_sequencer_configured ||
        bytes == 0u || !ibmpc_hardware_chips_video_ega_aperture_contains(adapter,
            physical, bytes)) return;
    write_end = (lib_u64)physical + bytes;
    {
        lib_u32 aperture_base;
        lib_u32 aperture_bytes;

        if (!ibmpc_hardware_chips_video_active_ega_aperture(adapter, &aperture_base,
            &aperture_bytes)) return;
        aperture_end = (lib_u64)aperture_base + aperture_bytes;
        if ((lib_u64)physical < aperture_end &&
            (lib_u64)aperture_base < write_end) {
            ibmpc_hardware_chips_video_mark_dirty(adapter);
        }
    }
}

static lib_u32 ibmpc_hardware_chips_video_raster_period(
    const ibmpc_hardware_chips_video_text_timing *timing)
{
    return timing->active_display_ticks + timing->horizontal_blank_ticks +
        timing->vertical_retrace_ticks;
}

static lib_i32 ibmpc_hardware_chips_video_valid_text_timing(
    const ibmpc_hardware_chips_video_text_timing *timing)
{
    lib_u64 period;

    if (timing == LIB_NULL || timing->active_display_ticks == 0u ||
        timing->vertical_retrace_ticks == 0u) {
        return LIB_FALSE;
    }
    period = (lib_u64)timing->active_display_ticks +
        timing->horizontal_blank_ticks + timing->vertical_retrace_ticks;
    return period <= LIB_UINT32_MAX;
}

static void ibmpc_hardware_chips_video_update_ega_geometry(ibmpc_hardware_chips_video_device *adapter)
{
    lib_u32 horizontal;
    lib_u32 vertical;
    lib_u32 blank;

    /* Zero field length disables EGA timing until the mode is valid. */
    adapter->data.ega_field_dots = 0u;
    if (!adapter->data.ega_controller_configured || adapter->data.vga_configured ||
        adapter->data.sequencer[0] != 3u ||
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_TOTAL] == 0u ||
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_VERTICAL_TOTAL] == 0u)
        return;
    horizontal = ((lib_u32)adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_TOTAL] + 2u) *
        ibmpc_hardware_chips_video_ega_character_dots(adapter);
    /* EGA horizontal n-2 is sourced; vertical terminal count +2 is L2. */
    vertical = ((lib_u32)adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_VERTICAL_TOTAL] |
        ((lib_u32)(adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OVERFLOW] & 1u) << 8u)) + 2u;
    blank = (lib_u32)adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_VERTICAL_BLANK] |
        ((lib_u32)(adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OVERFLOW] & 8u) << 5u);
    if (blank >= vertical) return;
    adapter->data.ega_line_dots = horizontal;
    adapter->data.ega_field_dots = horizontal * vertical * ibmpc_hardware_chips_video_ega_vertical_scale(adapter);
    adapter->data.ega_blank_start = horizontal * blank * ibmpc_hardware_chips_video_ega_vertical_scale(adapter);
}

static lib_u32 ibmpc_hardware_chips_video_ega_phase(const ibmpc_hardware_chips_video_device *video, lib_u32 period)
{
    const lib_u64 phase = video->data.raster_phase;

    return phase < period ? (lib_u32)phase : (lib_u32)(phase % period);
}

/* At most 257 * 18 * 513 * 2 dots per field and 16 fields per blink. */
static lib_u32 ibmpc_hardware_chips_video_ega_irq_dots(const ibmpc_hardware_chips_video_device *video,
    lib_u32 period, lib_u32 blank, lib_u32 phase)
{
    if ((video->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_END] & 0x30u) != 0x10u ||
        video->data.vertical_interrupt_pending) return 0u;
    return blank > phase ? blank - phase : period - phase + blank;
}

static lib_u8 ibmpc_hardware_chips_video_ega_text_phase_mask(const ibmpc_hardware_chips_video_device *video)
{
    lib_u8 top;
    lib_u8 bottom;
    lib_u8 mask = 0u;

    if (!video->data.captured || ibmpc_hardware_chips_video_is_graphics_mode(video) ||
        (video->data.captured_kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT &&
            video->data.captured_kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS)) return 0u;
    if (ibmpc_hardware_chips_video_ega_cursor_bounds(video,
            video->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] + 1u, &top, &bottom))
        mask = 16u;
    if (video->data.captured_kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS &&
        (video->data.attribute[16] & 8u) != 0u) mask |= 16u;
    return mask;
}

lib_status ibmpc_hardware_chips_video_ticks_until_event(const ibmpc_hardware_chips_video_device *video, lib_u64 *out_ticks)
{
    lib_u32 dots;
    lib_u8 mask;

    if (video == LIB_NULL || out_ticks == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    const lib_u32 period = video->data.ega_field_dots;
    if (period == 0u)
        return LIB_STATUS_UNSUPPORTED;
    const lib_u32 phase = ibmpc_hardware_chips_video_ega_phase(video, period);
    dots = ibmpc_hardware_chips_video_ega_irq_dots(video, period, video->data.ega_blank_start, phase);
    mask = ibmpc_hardware_chips_video_ega_text_phase_mask(video);
    if (mask != 0u) {
        const lib_u8 half_cycle = (mask & 8u) != 0u ? 8u : 16u;
        const lib_u32 blink = (half_cycle -
            (video->data.field_phase & (half_cycle - 1u))) * period - phase;

        if (dots == 0u || blink < dots) dots = blink;
    }
    if (dots == 0u) return LIB_STATUS_UNSUPPORTED;
    *out_ticks = (dots +
        IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS - 1u) / IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS;
    return LIB_STATUS_OK;
}

static lib_bool ibmpc_hardware_chips_video_blank_interval_contains(lib_u32 position, lib_u32 total,
    lib_u32 start, lib_u8 end)
{
    lib_u32 terminal = (start & ~31u) | (end & 31u);

    /* Equal endpoints use the documented L2 empty-interval model. */
    if (start >= total || (start & 31u) == (end & 31u)) return LIB_FALSE;
    if (terminal <= start) terminal += 32u;
    if (terminal < total) return position >= start && position < terminal;
    return position >= start || position < (end & 31u);
}

static lib_bool ibmpc_hardware_chips_video_ega_blank_at(const ibmpc_hardware_chips_video_device *adapter, lib_u32 x, lib_u32 y)
{
    const lib_u32 horizontal = adapter->data.ega_line_dots;
    const lib_u32 period = adapter->data.ega_field_dots;
    const lib_u32 blank = adapter->data.ega_blank_start;
    const lib_u32 scale = ibmpc_hardware_chips_video_ega_vertical_scale(adapter);

    if (period == 0u)
        return LIB_FALSE;
    return ibmpc_hardware_chips_video_blank_interval_contains(y / scale, period / horizontal / scale,
            blank / horizontal / scale, adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_END_VERTICAL_BLANK]) ||
        ibmpc_hardware_chips_video_blank_interval_contains(x / ((adapter->data.sequencer[1] & 1u) != 0u ? 8u : 9u),
            horizontal / ibmpc_hardware_chips_video_ega_character_dots(adapter),
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_START_HORIZONTAL_BLANK],
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_END_HORIZONTAL_BLANK]);
}

static lib_u8 ibmpc_hardware_chips_video_status(const ibmpc_hardware_chips_video_device *adapter)
{
    lib_u32 vertical_end;
    lib_u32 display_end;
    lib_u8 status = 0u;

    if (adapter == LIB_NULL) return 0u;
    {
        const lib_u32 period = adapter->data.ega_field_dots;

        if (period != 0u) {
            const lib_u32 horizontal = adapter->data.ega_line_dots;
            const lib_u32 phase = ibmpc_hardware_chips_video_ega_phase(adapter, period);
            const lib_u32 display_start = ibmpc_hardware_chips_video_ega_display_skew_pixels(adapter) *
                ibmpc_hardware_chips_video_ega_horizontal_scale(adapter);
            const lib_u32 scanline = phase / horizontal / ibmpc_hardware_chips_video_ega_vertical_scale(adapter);
            const lib_u32 sync = (lib_u32)adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_START] |
                ((lib_u32)(adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OVERFLOW] & 4u) << 6u);
            lib_u32 width = (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_END] - sync) & 0x0fu;

            if (width == 0u) width = 16u;
            if (scanline >= sync && scanline - sync < width)
                status |= IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_VERTICAL_RETRACE;
            if (scanline < ibmpc_hardware_chips_video_ega_vertical_displayed(adapter) &&
                !ibmpc_hardware_chips_video_ega_blank_at(adapter,
                    phase % horizontal / ibmpc_hardware_chips_video_ega_horizontal_scale(adapter), phase / horizontal) &&
                phase % horizontal >= display_start && phase % horizontal - display_start <
                ((lib_u32)adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED] + 1u) *
                    ibmpc_hardware_chips_video_ega_character_dots(adapter))
                status |= IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE;
            return status;
        }
        if (adapter->data.ega_controller_configured && !adapter->data.vga_configured)
            return status;
    }
    if (ibmpc_hardware_chips_video_cga_logical_raster_active(adapter)) {
        lib_u32 horizontal_total = (lib_u32)adapter->data.crtc[
            IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_TOTAL] + 1u;
        lib_u32 period = ibmpc_hardware_chips_video_cga_logical_raster_period(adapter);
        lib_u32 scanline;
        lib_u32 character;
        lib_u32 phase;
        lib_u32 display_scanlines = (lib_u32)adapter->data.crtc[
            IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_DISPLAYED] *
            ibmpc_hardware_chips_video_cga_scanlines_per_row(adapter);
        lib_u32 vertical_sync_start = (lib_u32)adapter->data.crtc[
            IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_SYNC_POSITION] *
            ibmpc_hardware_chips_video_cga_scanlines_per_row(adapter);

        if (!adapter->data.cga_logical_raster_started || period == 0u) {
            return IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE;
        }
        phase = (adapter->data.raster_phase % period) / ibmpc_hardware_chips_video_cga_clocks_per_character(adapter);
        scanline = phase / horizontal_total;
        character = phase % horizontal_total;
        if (scanline >= vertical_sync_start && scanline - vertical_sync_start < 16u) {
            status |= IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_VERTICAL_RETRACE;
        }
        if (scanline >= display_scanlines || character >= adapter->data.crtc[
                IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED]) {
            status |= IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE;
        }
        return status;
    }
    vertical_end = adapter->data.text_timing.vertical_retrace_ticks;
    display_end = vertical_end + adapter->data.text_timing.active_display_ticks;
    if (adapter->data.raster_phase < vertical_end) {
        status |= IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_VERTICAL_RETRACE;
    }
    /* CGA status bit 0 reports that buffer access can proceed without
     * display interference. EGA retains its existing display-enable view. */
    if (adapter->data.ega_controller_configured) {
        if (adapter->data.raster_phase >= vertical_end &&
            adapter->data.raster_phase < display_end) {
            status |= IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE;
        }
    } else if (adapter->data.raster_phase < vertical_end ||
        adapter->data.raster_phase >= display_end) {
        status |= IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE;
    }
    return status;
}

static lib_i32 ibmpc_hardware_chips_video_io_route_active(const ibmpc_hardware_chips_video_device *adapter,
    lib_u16 port_id, lib_u16 monochrome_port,
    lib_u16 color_port)
{
    if (adapter == LIB_NULL) return LIB_FALSE;
    if (!adapter->data.ega_external_configured) {
        return port_id == color_port;
    }
    return port_id == ((adapter->data.ega_miscellaneous_output & 0x01u) != 0u ?
        color_port :
        monochrome_port);
}

static void ibmpc_hardware_chips_video_write_crtc_index(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    if (io_byte != LIB_NULL && adapter != LIB_NULL &&
        ibmpc_hardware_chips_video_io_route_active(adapter, port_id,
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX,
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX)) {
        adapter->data.crtc_index = *io_byte & 0x1fu;
    }
}

static void ibmpc_hardware_chips_video_read_crtc_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    if (io_byte == LIB_NULL || adapter == LIB_NULL) return;
    if (!ibmpc_hardware_chips_video_io_route_active(adapter, port_id,
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA,
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA) ||
        !ibmpc_hardware_chips_video_crtc_index_readable(adapter, adapter->data.crtc_index)) {
        return;
    }
    *io_byte = adapter->data.crtc[adapter->data.crtc_index];
}

static void ibmpc_hardware_chips_video_write_crtc_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    if (io_byte == LIB_NULL || adapter == LIB_NULL ||
        !ibmpc_hardware_chips_video_io_route_active(adapter, port_id,
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA,
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA) ||
        !ibmpc_hardware_chips_video_crtc_index_writable(adapter, adapter->data.crtc_index)) {
        return;
    }
    {
        lib_u8 value = *io_byte &
            ibmpc_hardware_chips_video_crtc_mask(adapter, adapter->data.crtc_index);

        if (adapter->data.ega_controller_configured &&
            adapter->data.crtc_index == IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_END &&
            (value & 0x10u) == 0u) adapter->data.vertical_interrupt_pending = LIB_FALSE;
        if (adapter->data.crtc[adapter->data.crtc_index] == value) return;
        adapter->data.crtc[adapter->data.crtc_index] = value;
        ibmpc_hardware_chips_video_update_ega_geometry(adapter);
        ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
}

static void ibmpc_hardware_chips_video_read_mode(lib_u8 *io_byte, lib_u16 port_id,
    void *owner)
{
    (void)port_id;
    if (io_byte != LIB_NULL && owner != LIB_NULL) {
        *io_byte = ((ibmpc_hardware_chips_video_device *)owner)->data.mode_control;
    }
}

static void ibmpc_hardware_chips_video_write_mode(lib_u8 *io_byte, lib_u16 port_id,
    void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;
    lib_u8 value;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL) return;
    value = *io_byte & 0x3fu;
    if (adapter->data.mode_control != value) {
        adapter->data.mode_control = value;
        adapter->data.columns = (value & 0x01u) != 0u ? 80u : 40u;
        adapter->data.color_enabled = (value & 0x04u) != 0u;
        ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
}

static void ibmpc_hardware_chips_video_read_color(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    (void)port_id;
    if (io_byte != LIB_NULL && owner != LIB_NULL) {
        *io_byte = ((ibmpc_hardware_chips_video_device *)owner)->data.color_select;
    }
}

static void ibmpc_hardware_chips_video_write_color(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;
    lib_u8 value;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL) return;
    value = *io_byte & 0x3fu;

    if (adapter->data.color_select != value) {
        adapter->data.color_select = value;
        ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
}

static void ibmpc_hardware_chips_video_write_cga_lightpen(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)io_byte;
    if (adapter == LIB_NULL) return;
    if (!adapter->data.ega_controller_configured) {
        adapter->data.cga_lightpen_latched =
            port_id == IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_SET;
    }
}

static void ibmpc_hardware_chips_video_read_status(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    if (io_byte == LIB_NULL || adapter == LIB_NULL) return;
    if (!ibmpc_hardware_chips_video_io_route_active(adapter, port_id,
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_STATUS, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS)) {
        return;
    }
    *io_byte = ibmpc_hardware_chips_video_status(adapter);
    if (adapter->data.ega_controller_configured && !ibmpc_hardware_chips_video_ega_output_active(adapter))
        *io_byte &= (lib_u8)~IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE;
    if (!adapter->data.ega_controller_configured &&
        adapter->data.cga_lightpen_latched) {
        *io_byte |= IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_LIGHTPEN_TRIGGER;
    }
    if (!adapter->data.vga_configured && adapter->data.ega_controller_configured) {
        *io_byte |= ibmpc_hardware_chips_video_ega_diagnostic(adapter);
    }
    if (adapter->data.ega_controller_configured) {
        adapter->data.attribute_data_phase = LIB_FALSE;
    }
}

static void ibmpc_hardware_chips_video_read_ega_input_status_0(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    const ibmpc_hardware_chips_video_device *adapter = (const ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL) return;
    if (adapter->data.vga_configured) {
        *io_byte = (ibmpc_hardware_chips_video_status(adapter) & IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE) != 0u ?
            0x80u : 0u;
        return;
    }
    /* IBM EGA Input Status 0 bit 7 is the live CRT display/retrace state,
     * not the separately latched vertical-interrupt request. */
    *io_byte = (ibmpc_hardware_chips_video_status(adapter) & IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_VERTICAL_RETRACE) == 0u ?
        0x80u : 0u;
}

static void ibmpc_hardware_chips_video_write_ega_miscellaneous_output(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL) return;
    if (adapter->data.ega_miscellaneous_output != *io_byte) {
        adapter->data.ega_miscellaneous_output = *io_byte;
        ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
}

static void ibmpc_hardware_chips_video_write_ega_feature_control(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL && adapter != LIB_NULL) {
        adapter->data.ega_feature_control = *io_byte & 0x03u;
    }
}

static void ibmpc_hardware_chips_video_read_graphics_index(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    const ibmpc_hardware_chips_video_device *adapter = (const ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL && adapter != LIB_NULL) {
        *io_byte = adapter->data.ega_controller_configured ?
            adapter->data.graphics_index : 0xffu;
    }
}

static void ibmpc_hardware_chips_video_write_graphics_index(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL && adapter != LIB_NULL &&
        adapter->data.ega_controller_configured) {
        adapter->data.graphics_index = *io_byte;
    }
}

static void ibmpc_hardware_chips_video_read_graphics_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    const ibmpc_hardware_chips_video_device *adapter = (const ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL) {
        *io_byte = adapter != LIB_NULL && adapter->data.ega_controller_configured &&
            ibmpc_hardware_chips_video_graphics_index_supported(adapter->data.graphics_index) ?
            adapter->data.graphics[adapter->data.graphics_index] : 0u;
    }
}

static void ibmpc_hardware_chips_video_write_graphics_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;
    lib_u8 index;
    lib_u8 value;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL ||
        !adapter->data.ega_controller_configured) return;
    index = adapter->data.graphics_index;
    if (!ibmpc_hardware_chips_video_graphics_index_supported(index)) return;
    value = *io_byte & ibmpc_hardware_chips_video_graphics_mask(index);
    if (adapter->data.graphics[index] != value) {
        adapter->data.graphics[index] = value;
        ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
}

static void ibmpc_hardware_chips_video_read_attribute_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    const ibmpc_hardware_chips_video_device *adapter = (const ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL) {
        *io_byte = adapter != LIB_NULL && adapter->data.ega_controller_configured &&
            ibmpc_hardware_chips_video_attribute_index_supported(adapter->data.attribute_index) ?
            adapter->data.attribute[adapter->data.attribute_index] : 0u;
    }
}

static void ibmpc_hardware_chips_video_write_attribute(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;
    lib_u8 value;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL ||
        !adapter->data.ega_controller_configured) return;
    value = *io_byte;
    if (!adapter->data.attribute_data_phase) {
        adapter->data.attribute_index = value & 0x1fu;
        if (adapter->data.attribute_display_enabled != ((value & 0x20u) != 0u)) {
            adapter->data.attribute_display_enabled = (value & 0x20u) != 0u;
            ibmpc_hardware_chips_video_mark_dirty(adapter);
        }
        adapter->data.attribute_data_phase = LIB_TRUE;
        return;
    }
    if (ibmpc_hardware_chips_video_attribute_index_supported(adapter->data.attribute_index)) {
        lib_u8 index = adapter->data.attribute_index;
        lib_u8 masked = value & ibmpc_hardware_chips_video_attribute_mask(index);

        if (adapter->data.attribute[index] != masked) {
            adapter->data.attribute[index] = masked;
            ibmpc_hardware_chips_video_mark_dirty(adapter);
        }
    }
    adapter->data.attribute_data_phase = LIB_FALSE;
}

static void ibmpc_hardware_chips_video_read_sequencer_index(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    const ibmpc_hardware_chips_video_device *adapter = (const ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL && adapter != LIB_NULL) {
        *io_byte = adapter->data.ega_sequencer_configured ?
            adapter->data.sequencer_index : 0xffu;
    }
}

static void ibmpc_hardware_chips_video_write_sequencer_index(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL && adapter != LIB_NULL &&
        adapter->data.ega_sequencer_configured) {
        adapter->data.sequencer_index = *io_byte;
    }
}

static void ibmpc_hardware_chips_video_read_sequencer_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    const ibmpc_hardware_chips_video_device *adapter = (const ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL) return;
    *io_byte = adapter->data.ega_sequencer_configured &&
        ibmpc_hardware_chips_video_sequencer_index_supported(adapter->data.sequencer_index) ?
        adapter->data.sequencer[adapter->data.sequencer_index] : 0xffu;
}

static void ibmpc_hardware_chips_video_write_sequencer_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;
    lib_u8 index;
    lib_u8 value;
    lib_bool clear_character_map;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL ||
        !adapter->data.ega_sequencer_configured) return;
    index = adapter->data.sequencer_index;
    if (!ibmpc_hardware_chips_video_sequencer_index_supported(index)) return;
    value = *io_byte & ibmpc_hardware_chips_video_sequencer_mask(adapter, index);
    clear_character_map = !adapter->data.vga_configured &&
        adapter->data.ega_personality == IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC && index == 0u &&
        (value & 0x01u) == 0u && adapter->data.sequencer[3] != 0u;
    if (adapter->data.sequencer[index] != value || clear_character_map) {
        adapter->data.sequencer[index] = value;
        ibmpc_hardware_chips_video_update_ega_geometry(adapter);
        if (clear_character_map) adapter->data.sequencer[3] = 0u;
        ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
}

static void ibmpc_hardware_chips_video_read_vga_dac_mask(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    const ibmpc_hardware_chips_video_device *adapter = (const ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL) {
        *io_byte = adapter != LIB_NULL && adapter->data.vga_configured ?
            adapter->data.vga_dac_mask : 0u;
    }
}

static void ibmpc_hardware_chips_video_write_vga_dac_mask(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL || !adapter->data.vga_configured) return;
    if (adapter->data.vga_dac_mask != *io_byte) {
        adapter->data.vga_dac_mask = *io_byte;
        ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
}

static void ibmpc_hardware_chips_video_read_vga_dac_read_index(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    const ibmpc_hardware_chips_video_device *adapter = (const ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte != LIB_NULL) {
        *io_byte = adapter != LIB_NULL && adapter->data.vga_configured ?
            adapter->data.vga_dac_read_index : 0u;
    }
}

static void ibmpc_hardware_chips_video_write_vga_dac_read_index(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL || !adapter->data.vga_configured) return;
    adapter->data.vga_dac_read_index = *io_byte;
    adapter->data.vga_dac_read_component = 0u;
}

static void ibmpc_hardware_chips_video_write_vga_dac_write_index(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL || !adapter->data.vga_configured) return;
    adapter->data.vga_dac_write_index = *io_byte;
    adapter->data.vga_dac_write_component = 0u;
}

static void ibmpc_hardware_chips_video_read_vga_dac_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL || !adapter->data.vga_configured) return;
    *io_byte = adapter->data.vga_dac[adapter->data.vga_dac_read_index]
        [adapter->data.vga_dac_read_component];
    if (++adapter->data.vga_dac_read_component == 3u) {
        adapter->data.vga_dac_read_component = 0u;
        ++adapter->data.vga_dac_read_index;
    }
}

static void ibmpc_hardware_chips_video_write_vga_dac_data(lib_u8 *io_byte,
    lib_u16 port_id, void *owner)
{
    ibmpc_hardware_chips_video_device *adapter = (ibmpc_hardware_chips_video_device *)owner;
    lib_u8 value;

    (void)port_id;
    if (io_byte == LIB_NULL || adapter == LIB_NULL || !adapter->data.vga_configured) return;
    value = *io_byte & 0x3fu;
    if (adapter->data.vga_dac[adapter->data.vga_dac_write_index]
        [adapter->data.vga_dac_write_component] != value) {
        adapter->data.vga_dac[adapter->data.vga_dac_write_index]
            [adapter->data.vga_dac_write_component] = value;
        ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
    if (++adapter->data.vga_dac_write_component == 3u) {
        adapter->data.vga_dac_write_component = 0u;
        ++adapter->data.vga_dac_write_index;
    }
}

lib_status ibmpc_hardware_chips_video_register_read(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_register port_id, lib_u8 *out_value)
{
    lib_u8 value;

    if (adapter == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (adapter->data.ega_sequencer_configured && !adapter->data.vga_configured) {
        /* EGA indexed controls are write-only; the board leaves those
         * read directions unregistered instead of driving an idle byte. */
        switch (port_id) {
        case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE:
        case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA:
        case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX:
        case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA:
        case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX:
        case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA:
            return LIB_STATUS_UNSUPPORTED;
        default: break;
        }
    }
    value = *out_value;
    switch (port_id) {
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA:
        ibmpc_hardware_chips_video_read_crtc_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_STATUS:
        ibmpc_hardware_chips_video_read_status(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_VGA_MISC_READ:
        if (!adapter->data.vga_configured) return LIB_STATUS_INVALID_ARGUMENT;
        value = adapter->data.ega_miscellaneous_output;
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE:
        /* VGA address readback preserves the index/data flip-flop. */
        if (!adapter->data.vga_configured) return LIB_STATUS_INVALID_ARGUMENT;
        value = adapter->data.attribute_index |
            (adapter->data.attribute_display_enabled ? 0x20u : 0u);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA:
        ibmpc_hardware_chips_video_read_attribute_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL:
        ibmpc_hardware_chips_video_read_ega_input_status_0(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX:
        ibmpc_hardware_chips_video_read_sequencer_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA:
        ibmpc_hardware_chips_video_read_sequencer_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_AUXILIARY_CONTROL:
        if (adapter->data.vga_configured) {
            ibmpc_hardware_chips_video_read_vga_dac_mask(&value, port_id, adapter);
        }
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_READ_INDEX:
        ibmpc_hardware_chips_video_read_vga_dac_read_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA:
        ibmpc_hardware_chips_video_read_vga_dac_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX:
        ibmpc_hardware_chips_video_read_graphics_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA:
        ibmpc_hardware_chips_video_read_graphics_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA:
        ibmpc_hardware_chips_video_read_crtc_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE:
        ibmpc_hardware_chips_video_read_mode(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR:
        ibmpc_hardware_chips_video_read_color(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS:
        ibmpc_hardware_chips_video_read_status(&value, port_id, adapter);
        break;
    default: return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_value = value;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_video_register_write(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_register port_id, lib_u8 value)
{
    if (adapter == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    switch (port_id) {
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX:
        ibmpc_hardware_chips_video_write_crtc_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA:
        ibmpc_hardware_chips_video_write_crtc_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_STATUS:
        ibmpc_hardware_chips_video_write_ega_feature_control(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_LIGHTPEN_RESET:
        ibmpc_hardware_chips_video_write_cga_lightpen(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_LIGHTPEN_SET:
        ibmpc_hardware_chips_video_write_cga_lightpen(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE:
        ibmpc_hardware_chips_video_write_attribute(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL:
        ibmpc_hardware_chips_video_write_ega_miscellaneous_output(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX:
        ibmpc_hardware_chips_video_write_sequencer_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA:
        ibmpc_hardware_chips_video_write_sequencer_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_AUXILIARY_CONTROL:
        if (adapter->data.vga_configured) {
            ibmpc_hardware_chips_video_write_vga_dac_mask(&value, port_id, adapter);
        }
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_READ_INDEX:
        ibmpc_hardware_chips_video_write_vga_dac_read_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_WRITE_INDEX:
        ibmpc_hardware_chips_video_write_vga_dac_write_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA:
        ibmpc_hardware_chips_video_write_vga_dac_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX:
        ibmpc_hardware_chips_video_write_graphics_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA:
        ibmpc_hardware_chips_video_write_graphics_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX:
        ibmpc_hardware_chips_video_write_crtc_index(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA:
        ibmpc_hardware_chips_video_write_crtc_data(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE:
        ibmpc_hardware_chips_video_write_mode(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR:
        ibmpc_hardware_chips_video_write_color(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS:
        ibmpc_hardware_chips_video_write_ega_feature_control(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_RESET:
        ibmpc_hardware_chips_video_write_cga_lightpen(&value, port_id, adapter);
        break;
    case IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_SET:
        ibmpc_hardware_chips_video_write_cga_lightpen(&value, port_id, adapter);
        break;
    default: return LIB_STATUS_INVALID_ARGUMENT;
    }
    return LIB_STATUS_OK;
}





void ibmpc_hardware_chips_video_set_allocate_zero(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_allocate_zero callback, void *context)
{
    if (adapter == LIB_NULL) return;
    adapter->data.allocate_zero = callback;
    adapter->data.allocate_context = context;
}



lib_status ibmpc_hardware_chips_video_configure_ega_personality(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_ega_personality personality)
{
    if (adapter == LIB_NULL ||
        adapter->data.ega_personality != IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC ||
        personality != IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    adapter->data.ega_external_configured = LIB_TRUE;
    adapter->data.ega_personality = personality;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_video_configure_vga(ibmpc_hardware_chips_video_device *adapter)
{
    if (adapter == LIB_NULL || adapter->data.vga_configured ||
        adapter->data.ega_personality != IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC ||
        !adapter->data.ega_sequencer_configured ||
        !adapter->data.ega_controller_configured) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    adapter->data.vga_configured = LIB_TRUE;
    adapter->data.raster_phase /= IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS;
    adapter->data.vga_dac_mask = 0xffu;
    /* Capability selection precedes runtime; replay the retained construction
     * values with VGA masks rather than retaining EGA-filtered defaults. */
    ibmpc_hardware_chips_video_reset_sequencer(adapter);
    ibmpc_hardware_chips_video_update_ega_geometry(adapter);
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_video_reset(ibmpc_hardware_chips_video_device *adapter)
{
    ibmpc_hardware_chips_video_text_timing timing;
    ibmpc_hardware_chips_video_ega_personality ega_personality;
    ibmpc_hardware_chips_video_ega_sequencer_config ega_sequencer;
    ibmpc_hardware_chips_video_ega_controller_config ega_controller;
    lib_u8 crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT];
    lib_u8 crtc_initialized;
    lib_u8 ega_sequencer_configured;
    lib_u8 ega_controller_configured;
    lib_u8 ega_external_configured;
    lib_u8 ega_planar_enabled;
    lib_u8 vga_configured;
    lib_u8 cga_memory_configured;
    lib_u8 *ega_planar_vram;
    ibmpc_hardware_chips_video_text_glyph_config text_glyphs;

    if (adapter == LIB_NULL) return;
    adapter->window = LIB_NULL;
    timing = adapter->data.text_timing;
    if (!ibmpc_hardware_chips_video_valid_text_timing(&timing)) {
        timing.active_display_ticks = IBMPC_HARDWARE_CHIPS_VIDEO_DEFAULT_ACTIVE_DISPLAY_TICKS;
        timing.horizontal_blank_ticks = IBMPC_HARDWARE_CHIPS_VIDEO_DEFAULT_HORIZONTAL_BLANK_TICKS;
        timing.vertical_retrace_ticks = IBMPC_HARDWARE_CHIPS_VIDEO_DEFAULT_VERTICAL_RETRACE_TICKS;
    }
    ega_personality = adapter->data.ega_personality;
    ega_sequencer = adapter->data.ega_sequencer;
    ega_sequencer_configured = adapter->data.ega_sequencer_configured;
    ega_external_configured = adapter->data.ega_external_configured;
    ega_controller = adapter->data.ega_controller;
    ega_controller_configured = adapter->data.ega_controller_configured;
    ega_planar_enabled = adapter->data.ega_planar_enabled;
    vga_configured = adapter->data.vga_configured;
    cga_memory_configured = adapter->data.cga_memory_configured;
    ega_planar_vram = adapter->data.ega_planar_vram;
    crtc_initialized = adapter->data.crtc_initialized;
    text_glyphs = adapter->data.text_glyphs;
    lib_memory_copy(crtc, adapter->data.crtc, sizeof(crtc));
    if (ega_planar_vram != LIB_NULL) {
        lib_memory_set(ega_planar_vram, 0,
            IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES);
    }
    lib_memory_set(&adapter->data, 0u, sizeof(adapter->data));
    adapter->data.mode_control = 0x05u;
    adapter->data.text_timing = timing;
    adapter->data.text_glyphs = text_glyphs;
    adapter->data.raster_phase = (lib_u64)timing.vertical_retrace_ticks *
        (ega_controller_configured && !vga_configured ? IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS : 1u);
    adapter->data.columns = 80u;
    adapter->data.rows = 25u;
    adapter->data.color_enabled = LIB_TRUE;
    adapter->data.crtc_initialized = LIB_TRUE;
    if (!ega_controller_configured && crtc_initialized) {
        lib_memory_copy(adapter->data.crtc, crtc, sizeof(adapter->data.crtc));
    } else {
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP] = 6u;
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM] = 7u;
    }
    adapter->data.ega_personality = ega_personality;
    adapter->data.ega_sequencer = ega_sequencer;
    adapter->data.ega_sequencer_configured = ega_sequencer_configured;
    adapter->data.ega_external_configured = ega_external_configured;
    adapter->data.vga_configured = vga_configured;
    ibmpc_hardware_chips_video_reset_sequencer(adapter);
    adapter->data.ega_controller = ega_controller;
    adapter->data.ega_controller_configured = ega_controller_configured;
    if (ega_controller_configured)
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_END] = 0x20u;
    ibmpc_hardware_chips_video_reset_ega_controllers(adapter);
    ibmpc_hardware_chips_video_update_ega_geometry(adapter);
    adapter->data.ega_planar_enabled = ega_planar_enabled;
    adapter->data.cga_memory_configured = cga_memory_configured;
    if (vga_configured) adapter->data.vga_dac_mask = 0xffu;
    adapter->data.ega_planar_vram = ega_planar_vram;
    if (ibmpc_hardware_chips_video_cga_logical_raster_active(adapter)) {
        adapter->data.raster_phase = 0u;
        adapter->data.cga_logical_raster_started = LIB_FALSE;
    }
    adapter->data.dirty_generation = 1u;
}

lib_status ibmpc_hardware_chips_video_configure_text_glyphs(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_text_glyph_config *config)
{
    if (adapter == LIB_NULL || config == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    adapter->data.text_glyphs = *config;
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_chips_video_advance_raster(ibmpc_hardware_chips_video_device *adapter,
    lib_u64 elapsed_ticks, lib_u32 period)
{
    const lib_u32 phase = adapter->data.raster_phase % period;
    const lib_u32 remainder = (lib_u32)(elapsed_ticks % period);

    if (!adapter->data.ega_controller_configured) {
        /* Count complete fields modulo the longest MC6845 cursor cycle.
         * Reduce before adding so even LIB_UINT64_MAX ticks remain bounded. */
        const lib_u8 fields = (lib_u8)((elapsed_ticks / period) % 32u +
            (remainder >= period - phase ? 1u : 0u));
        const lib_u8 previous = adapter->data.field_phase;
        const lib_u8 mode = (lib_u8)((adapter->data.crtc[
            IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP] >> 5u) & 3u);

        adapter->data.field_phase = (lib_u8)(
            (adapter->data.field_phase + fields) & 31u);
        if (!ibmpc_hardware_chips_video_is_graphics_mode(adapter) &&
            (adapter->data.mode_control & IBMPC_HARDWARE_CHIPS_VIDEO_MODE_VIDEO_ENABLE) != 0u &&
            ((mode >= 2u && ((previous ^ adapter->data.field_phase) &
                (mode == 2u ? 8u : 16u)) != 0u) ||
            ((adapter->data.mode_control & IBMPC_HARDWARE_CHIPS_VIDEO_MODE_BLINK) != 0u &&
                ((previous ^ adapter->data.field_phase) & 8u) != 0u)))
            ibmpc_hardware_chips_video_mark_dirty(adapter);
    }
    adapter->data.raster_phase = remainder >= period - phase ?
        remainder - (period - phase) : phase + remainder;
}

static void ibmpc_hardware_chips_video_advance_timing(ibmpc_hardware_chips_video_device *adapter, lib_u64 elapsed_ticks)
{
    lib_u32 period = adapter->data.ega_field_dots;

    if (period != 0u) {
        const lib_u32 blank = adapter->data.ega_blank_start;
        const lib_u32 phase = ibmpc_hardware_chips_video_ega_phase(adapter, period);
        const lib_u32 irq_dots = ibmpc_hardware_chips_video_ega_irq_dots(adapter, period, blank, phase);
        const lib_u8 previous = adapter->data.field_phase;
        lib_u64 fields;

        if (irq_dots != 0u && elapsed_ticks >=
                (irq_dots + IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS - 1u) / IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS)
            adapter->data.vertical_interrupt_pending = LIB_TRUE;
        if (elapsed_ticks <= (LIB_UINT32_MAX - phase) / IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS) {
            const lib_u32 dots = phase + (lib_u32)elapsed_ticks * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS;
            if (dots < period) {
                adapter->data.raster_phase = dots;
                return;
            }
            fields = dots / period;
            adapter->data.raster_phase = dots % period;
        } else {
            /* Reduce first when the advance cannot use a narrow dividend. */
            const lib_u64 dots = phase + (elapsed_ticks % period) *
                IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS;
            fields = (elapsed_ticks / period) % 32u *
                IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS + dots / period;
            adapter->data.raster_phase = dots % period;
        }
        adapter->data.field_phase = (lib_u8)((previous + fields) & 31u);
        if (((previous ^ adapter->data.field_phase) &
                ibmpc_hardware_chips_video_ega_text_phase_mask(adapter)) != 0u)
            ibmpc_hardware_chips_video_mark_dirty(adapter);
        return;
    }
    if (adapter->data.ega_controller_configured && !adapter->data.vga_configured)
        return;
    if (ibmpc_hardware_chips_video_cga_logical_raster_active(adapter)) {
        lib_u32 phase;

        period = ibmpc_hardware_chips_video_cga_logical_raster_period(adapter);
        if (period == 0u) return;
        phase = adapter->data.raster_phase;
        if (phase >= period) phase %= period;
        if (!adapter->data.cga_logical_raster_started && elapsed_ticks >=
            period - phase) {
            adapter->data.cga_logical_raster_started = LIB_TRUE;
        }
        ibmpc_hardware_chips_video_advance_raster(adapter, elapsed_ticks, period);
        return;
    }
    period = ibmpc_hardware_chips_video_raster_period(&adapter->data.text_timing);
    if (period == 0u) return;
    ibmpc_hardware_chips_video_advance_raster(adapter, elapsed_ticks, period);
}

static lib_bool ibmpc_hardware_chips_video_vertical_interrupt(const ibmpc_hardware_chips_video_device *video)
{
    return video->data.vertical_interrupt_pending &&
        (video->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_RETRACE_END] & 0x20u) == 0u;
}

lib_bool ibmpc_hardware_chips_video_advance(ibmpc_hardware_chips_video_device *adapter, lib_u64 elapsed_ticks)
{
    if (adapter == LIB_NULL) return LIB_FALSE;
    ibmpc_hardware_chips_video_advance_timing(adapter, elapsed_ticks);
    return ibmpc_hardware_chips_video_vertical_interrupt(adapter);
}

void ibmpc_hardware_chips_video_finalize(ibmpc_hardware_chips_video_device *adapter)
{
    if (adapter == LIB_NULL) return;
    lib_release(adapter->data.ega_planar_vram);
    adapter->data.ega_planar_vram = LIB_NULL;
}

lib_status ibmpc_hardware_chips_video_configure_text_timing(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_text_timing *timing)
{
    if (adapter == LIB_NULL || !ibmpc_hardware_chips_video_valid_text_timing(timing)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    adapter->data.text_timing = *timing;
    adapter->data.raster_phase = (lib_u64)timing->vertical_retrace_ticks *
        (adapter->data.ega_controller_configured && !adapter->data.vga_configured ?
            IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS : 1u);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_video_configure_cga_memory(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_cga_memory *memory)
{
    if (adapter == LIB_NULL || adapter->data.cga_memory_configured)
        return LIB_STATUS_INVALID_ARGUMENT;
    adapter->cga = memory;
    adapter->data.cga_memory_configured = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_video_configure_ega_sequencer(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_ega_sequencer_config *config)
{
    lib_u8 *planar_vram = LIB_NULL;

    if (adapter == LIB_NULL || config == LIB_NULL ||
        config->aperture_base != IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE ||
        config->aperture_bytes != IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BYTES)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (adapter->data.ega_sequencer_configured) return LIB_STATUS_INVALID_STATE;
    if (config->planar_ega) {
        planar_vram = (lib_u8 *)(adapter->data.allocate_zero == LIB_NULL ?
            lib_allocate_zero(1u, IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES) :
            adapter->data.allocate_zero(adapter->data.allocate_context, 1u,
                IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES));
        if (planar_vram == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    }
    adapter->data.ega_planar_vram = planar_vram;
    adapter->data.ega_sequencer = *config;
    adapter->data.ega_sequencer_configured = LIB_TRUE;
    adapter->data.ega_planar_enabled = config->planar_ega;
    ibmpc_hardware_chips_video_reset_sequencer(adapter);
    ibmpc_hardware_chips_video_update_ega_geometry(adapter);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_video_configure_ega_controllers(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_ega_controller_config *config)
{
    if (adapter == LIB_NULL || config == LIB_NULL ||
        !adapter->data.ega_sequencer_configured) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (adapter->data.ega_controller_configured) return LIB_STATUS_INVALID_STATE;
    adapter->data.ega_controller = *config;
    ibmpc_hardware_chips_video_normalize_ega_controllers(&adapter->data.ega_controller);
    adapter->data.ega_controller_configured = LIB_TRUE;
    adapter->data.raster_phase *= IBMPC_HARDWARE_CHIPS_VIDEO_EGA_REFERENCE_DOTS;
    ibmpc_hardware_chips_video_reset_ega_controllers(adapter);
    ibmpc_hardware_chips_video_update_ega_geometry(adapter);
    return LIB_STATUS_OK;
}

lib_i32 ibmpc_hardware_chips_video_ega_aperture_contains(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_size bytes)
{
    if (adapter == LIB_NULL || !adapter->data.ega_sequencer_configured ||
        bytes == 0u) return LIB_FALSE;
    {
        lib_u32 aperture_base;
        lib_u32 aperture_bytes;

        if (!ibmpc_hardware_chips_video_active_ega_aperture(adapter, &aperture_base,
            &aperture_bytes)) return LIB_FALSE;
        return ibmpc_hardware_chips_video_memory_range_contains(aperture_base, aperture_bytes,
            physical, bytes);
    }
}

static lib_u8 ibmpc_hardware_chips_video_ega_font_map(const ibmpc_hardware_chips_video_device *adapter, lib_bool secondary)
{
    return (adapter->data.sequencer[4] & 3u) == 3u ?
        (adapter->data.sequencer[3] >> (secondary ? 2u : 0u)) & 3u : 0u;
}

static lib_u8 ibmpc_hardware_chips_video_ega_text_color_mask(const ibmpc_hardware_chips_video_device *adapter)
{
    return adapter->data.ega_personality == IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC &&
        ibmpc_hardware_chips_video_ega_font_map(adapter, LIB_FALSE) != ibmpc_hardware_chips_video_ega_font_map(adapter, LIB_TRUE) ?
        7u : 15u;
}

static lib_bool ibmpc_hardware_chips_video_ega_cursor_bounds(const ibmpc_hardware_chips_video_device *adapter, lib_u8 height,
    lib_u8 *top, lib_u8 *bottom)
{
    *top = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP] & 31u;
    *bottom = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM] & 31u;
    ++*top;
    return *top < height && *top <= *bottom;
}

static void ibmpc_hardware_chips_video_capture_planar_text_glyphs(const ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_snapshot *snapshot)
{
    const lib_u32 bank_bytes = 0x2000u;
    const lib_u8 primary = ibmpc_hardware_chips_video_ega_font_map(adapter, LIB_FALSE);
    const lib_u8 secondary = ibmpc_hardware_chips_video_ega_font_map(adapter, LIB_TRUE);
    const lib_u8 *plane = adapter->data.ega_planar_vram + 2u * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES;

    snapshot->text_glyphs_present = LIB_TRUE;
    snapshot->text_glyph_height = snapshot->text_cell_height;
    snapshot->text_font_selection = primary != secondary;
    lib_memory_copy(snapshot->text_glyphs, plane + primary * bank_bytes,
        sizeof(snapshot->text_glyphs));
    lib_memory_copy(snapshot->secondary_text_glyphs, plane + secondary * bank_bytes,
        sizeof(snapshot->secondary_text_glyphs));
}

static void ibmpc_hardware_chips_video_text_palette(const ibmpc_hardware_chips_video_device *adapter,
    lib_bool enhanced_text, lib_bool output_active, lib_u32 *palette)
{
    /* Text indexes repeat every 16 colors. Retain the complete palette. */
    for (lib_u16 column = 0u; column < 16u; ++column) {
        if (!enhanced_text)
            palette[column] = ibmpc_hardware_chips_video_rgbi_color((lib_u8)column);
        else if (output_active)
            palette[column] = ibmpc_hardware_chips_video_ega_palette_color(adapter,
                adapter->data.attribute[column & adapter->data.attribute[18]]);
        else palette[column] = 0u;
    }
    for (lib_u16 column = 16u; column < IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES; ++column)
        palette[column] = palette[column & 15u];
}

static void ibmpc_hardware_chips_video_cache_text_cells(ibmpc_hardware_chips_video_device *adapter,
    const lib_u8 *cells, lib_u16 columns, lib_u16 rows)
{
    const lib_bool blink = !adapter->data.ega_controller_configured &&
        (adapter->data.mode_control & IBMPC_HARDWARE_CHIPS_VIDEO_MODE_BLINK) != 0u;
    const lib_u8 mask = blink ? 0x7fu : 0xffu;
    const lib_bool hidden = blink && (adapter->data.field_phase & 8u) != 0u;

    lib_memory_copy(adapter->data.text_cells, cells, (lib_size)columns * rows * 2u);
    for (lib_u16 row = 0u; row < rows; ++row) {
        const lib_size base = (lib_size)row * IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS;
        for (lib_u16 column = 0u; column < columns; ++column) {
            adapter->data.characters[base + column] = *cells++;
            const lib_u8 attribute = *cells++;
            adapter->data.attributes[base + column] = hidden && (attribute & 0x80u) ?
                (lib_u8)((attribute & 0x70u) | ((attribute >> 4u) & 7u)) :
                (lib_u8)(attribute & mask);
        }
    }
}

static lib_status ibmpc_hardware_chips_video_capture_text_snapshot_from(ibmpc_hardware_chips_video_device *adapter, const ibmpc_hardware_chips_video_memory_reader *memory,
    ibmpc_hardware_chips_video_snapshot *out_snapshot)
{
    lib_u16 row;
    lib_u16 column;
    lib_u16 start;
    lib_u16 cursor;
    lib_u16 relative_cursor;
    lib_u16 columns;
    lib_u16 rows;
    lib_size visible_bytes;
    lib_u8 cells[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS *
        IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS * 2u];
    lib_i32 buffer_changed;
    lib_i32 cursor_changed;
    lib_bool cursor_visible;
    lib_bool enhanced_text;
    lib_bool planar_text;
    lib_bool output_active;

    enhanced_text = adapter->data.ega_controller_configured && !adapter->data.vga_configured;
    planar_text = ibmpc_hardware_chips_video_ega_text_storage_owned(adapter);
    if (!planar_text && (memory == LIB_NULL || memory->read == LIB_NULL))
        return LIB_STATUS_INVALID_ARGUMENT;
    output_active = adapter->data.ega_controller_configured ?
        ibmpc_hardware_chips_video_ega_output_active(adapter) :
        (adapter->data.mode_control & IBMPC_HARDWARE_CHIPS_VIDEO_MODE_VIDEO_ENABLE) != 0u;
    columns = ibmpc_hardware_chips_video_text_columns(adapter);
    rows = ibmpc_hardware_chips_video_text_rows(adapter);
    if (columns == 0u || rows == 0u || columns > IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS ||
        rows > IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS) return LIB_STATUS_UNSUPPORTED;
    /* Whole-cell snapshots cannot silently round away a partial last row. */
    if (planar_text && ibmpc_hardware_chips_video_ega_vertical_displayed(adapter) %
        ((lib_u16)adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] + 1u) != 0u)
        return LIB_STATUS_UNSUPPORTED;
    start = ibmpc_hardware_chips_video_crtc_word(adapter, IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH);
    cursor = ibmpc_hardware_chips_video_crtc_word(adapter, IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_HIGH);
    visible_bytes = (lib_size)columns * rows * 2u;
    if (planar_text && output_active) {
        for (row = 0u; row < rows; ++row) {
            for (column = 0u; column < columns; ++column) {
                const lib_u16 address = (lib_u16)(start +
                    row * adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OFFSET] * 2u + column);
                const lib_u32 offset = ibmpc_hardware_chips_video_ega_display_address(adapter, address, 0u);
                const lib_size cell = ((lib_size)row * columns + column) * 2u;

                cells[cell] = adapter->data.ega_planar_vram[offset];
                cells[cell + 1u] = adapter->data.ega_planar_vram[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES + offset];
            }
        }
    } else if (!planar_text) {
        const lib_u16 start_byte = (lib_u16)((start % (IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BYTES / 2u)) * 2u);
        lib_size first_bytes = IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BYTES - start_byte;
        lib_status status;

        if (first_bytes > visible_bytes) first_bytes = visible_bytes;
        status = memory->read(memory->context, IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BASE + start_byte,
            cells, first_bytes);
        if (status != LIB_STATUS_OK) return status;
        if (first_bytes < visible_bytes) {
            status = memory->read(memory->context, IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BASE,
                cells + first_bytes, visible_bytes - first_bytes);
            if (status != LIB_STATUS_OK) return status;
        }
    }
    if (!output_active) {
        for (row = 0u; row < visible_bytes; row += 2u) {
            cells[row] = 0x20u;
            cells[row + 1u] = 0u;
        }
    }
    lib_memory_set(out_snapshot, 0, lib_offsetof(ibmpc_hardware_chips_video_snapshot, pixels));
    out_snapshot->kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT;
    out_snapshot->columns = columns;
    out_snapshot->rows = rows;
    out_snapshot->text_foreground_mask = planar_text ? ibmpc_hardware_chips_video_ega_text_color_mask(adapter) : 15u;
    out_snapshot->text_cell_height = (lib_u8)(adapter->data.crtc[
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] + 1u);
    ibmpc_hardware_chips_video_text_palette(adapter, enhanced_text, output_active,
        out_snapshot->palette_rgb);
    out_snapshot->cursor_top = adapter->data.crtc[
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP] & 0x1fu;
    out_snapshot->cursor_bottom = adapter->data.crtc[
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM] & 0x1fu;
    if (planar_text) {
        const lib_u8 skew = (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM] >> 5u) & 3u;
        relative_cursor = (lib_u16)(columns * rows);
        for (row = 0u; row < rows; ++row) {
            const lib_u16 delta = (lib_u16)(cursor - start -
                row * adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OFFSET] * 2u);

            if (delta + skew < columns) {
                relative_cursor = (lib_u16)(row * columns + delta + skew);
                break;
            }
        }
    } else {
        relative_cursor = (lib_u16)((cursor - start) %
            (IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BYTES / 2u));
    }
    out_snapshot->cursor_enabled = output_active && relative_cursor < columns * rows;
    cursor_visible = LIB_TRUE;
    if (enhanced_text) {
        out_snapshot->cursor_enabled &= ibmpc_hardware_chips_video_ega_cursor_bounds(adapter, out_snapshot->text_cell_height,
            &out_snapshot->cursor_top, &out_snapshot->cursor_bottom);
        cursor_visible = (adapter->data.field_phase & 16u) == 0u;
    } else if (!adapter->data.ega_controller_configured) {
        const lib_u8 mode = (lib_u8)((adapter->data.crtc[
            IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP] >> 5u) & 3u);

        out_snapshot->cursor_enabled &= out_snapshot->cursor_top <= out_snapshot->cursor_bottom &&
            mode != 1u;
        cursor_visible = mode < 2u || (adapter->data.field_phase &
            (mode == 2u ? 8u : 16u)) == 0u;
    } else {
        out_snapshot->cursor_enabled &= (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_TOP] &
            0x20u) == 0u && out_snapshot->cursor_top <= out_snapshot->cursor_bottom;
    }
    out_snapshot->cursor_visible = out_snapshot->cursor_enabled && cursor_visible;
    if (out_snapshot->cursor_enabled) {
        out_snapshot->cursor_x = (lib_u8)(relative_cursor % columns);
        out_snapshot->cursor_y = (lib_u8)(relative_cursor / columns);
    }
    /* Geometry is part of a copied text frame.  Firmware legitimately
     * programs CRTC geometry before it writes a lower row; comparing only the
     * overlapping cell bytes would otherwise retain a stale short frame in
     * every presentation consumer. */
    buffer_changed = !adapter->data.captured || adapter->data.captured_kind !=
        IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT ||
        adapter->data.captured_generation != adapter->data.dirty_generation ||
        adapter->data.captured_columns != columns ||
        adapter->data.captured_rows != rows ||
        adapter->data.captured_text_cell_height != out_snapshot->text_cell_height ||
        lib_memory_compare(adapter->data.text_cells, cells, visible_bytes) != 0;
    if (buffer_changed)
        ibmpc_hardware_chips_video_cache_text_cells(adapter, cells, columns, rows);
    lib_memory_copy(out_snapshot->characters, adapter->data.characters,
        sizeof(out_snapshot->characters));
    lib_memory_copy(out_snapshot->attributes, adapter->data.attributes,
        sizeof(out_snapshot->attributes));
    if (planar_text) {
        ibmpc_hardware_chips_video_capture_planar_text_glyphs(adapter, out_snapshot);
    } else {
        out_snapshot->text_glyphs_present = adapter->data.text_glyphs.present;
        out_snapshot->text_glyph_height = IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_ROWS;
        for (lib_size glyph = 0u; glyph < IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_COUNT; ++glyph)
            lib_memory_copy(out_snapshot->text_glyphs + glyph * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_ROWS,
                adapter->data.text_glyphs.bytes + glyph * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_ROWS,
                IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_ROWS);
    }
    cursor_changed = !adapter->data.captured ||
        adapter->data.captured_cursor_top != out_snapshot->cursor_top ||
        adapter->data.captured_cursor_bottom != out_snapshot->cursor_bottom ||
        adapter->data.captured_cursor_address != cursor ||
        adapter->data.captured_cursor_x != out_snapshot->cursor_x ||
        adapter->data.captured_cursor_y != out_snapshot->cursor_y ||
        adapter->data.captured_cursor_visible != out_snapshot->cursor_visible ||
        adapter->data.captured_cursor_enabled != out_snapshot->cursor_enabled;
    if (buffer_changed || cursor_changed) ibmpc_hardware_chips_video_mark_dirty(adapter);
    adapter->data.captured_generation = adapter->data.dirty_generation;
    adapter->data.captured_cursor_top = out_snapshot->cursor_top;
    adapter->data.captured_cursor_bottom = out_snapshot->cursor_bottom;
    adapter->data.captured_cursor_address = cursor;
    adapter->data.captured_cursor_x = out_snapshot->cursor_x;
    adapter->data.captured_cursor_y = out_snapshot->cursor_y;
    adapter->data.captured_columns = columns;
    adapter->data.captured_rows = rows;
    adapter->data.captured_text_cell_height = out_snapshot->text_cell_height;
    adapter->data.captured_cursor_visible = out_snapshot->cursor_visible;
    adapter->data.captured_cursor_enabled = out_snapshot->cursor_enabled;
    adapter->data.captured = LIB_TRUE;
    adapter->data.captured_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT;
    out_snapshot->buffer_changed = buffer_changed;
    out_snapshot->cursor_changed = cursor_changed;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_video_observe_snapshot(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 acknowledged_generation_valid,
    lib_u64 acknowledged_generation,
    ibmpc_hardware_chips_video_snapshot_observation *out_observation)
{
    lib_i32 reliable;

    if (out_observation == LIB_NULL) return;
    lib_memory_set(out_observation, 0, sizeof(*out_observation));
    if (adapter == LIB_NULL) {
        out_observation->capture_required = LIB_TRUE;
        return;
    }
    reliable = adapter->data.cga_memory_configured ||
        (adapter->data.ega_planar_enabled &&
        !ibmpc_hardware_chips_video_ega_output_active(adapter)) ||
        ibmpc_hardware_chips_video_vga_mode13_active(adapter) ||
        ibmpc_hardware_chips_video_ega_planar_display_active(adapter);
    /* Live planar text owns every captured byte; the logical CGA compatibility
     * view still borrows backing. CPU RAM gating does not change scanout ownership. */
    if (adapter->data.ega_controller_configured && !adapter->data.vga_configured &&
        (adapter->data.graphics[6] & 1u) == 0u && !adapter->data.cga_memory_configured)
        reliable = ibmpc_hardware_chips_video_ega_text_storage_owned(adapter);
    if (!reliable) {
        out_observation->capture_required = LIB_TRUE;
        return;
    }
    out_observation->generation = adapter->data.dirty_generation;
    out_observation->generation_reliable = LIB_TRUE;
    out_observation->capture_required = !acknowledged_generation_valid ||
        acknowledged_generation != out_observation->generation;
}

static lib_status ibmpc_hardware_chips_video_capture_graphics_snapshot(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_memory_reader *memory, ibmpc_hardware_chips_video_snapshot *out_snapshot)
{
    lib_u8 bytes[IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES];
    const lib_u32 start_byte = ((lib_u32)ibmpc_hardware_chips_video_crtc_word(adapter,
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH) * 2u) & (IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_ODD_ROW_OFFSET - 1u);
    lib_u16 y;
    lib_u16 x;
    lib_i32 buffer_changed;
    lib_status status;

    if (memory == LIB_NULL || memory->read == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = memory->read(memory->context, IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE, bytes, sizeof(bytes));
    if (status != LIB_STATUS_OK) return status;
    buffer_changed = !adapter->data.captured || adapter->data.captured_kind !=
        IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4 ||
        adapter->data.captured_generation != adapter->data.dirty_generation ||
        adapter->data.captured_mode_control != adapter->data.mode_control ||
        adapter->data.captured_color_select != adapter->data.color_select || lib_memory_compare(
        adapter->data.graphics_bytes, bytes, sizeof(bytes)) != 0;
    if (buffer_changed) {
        lib_memory_copy(adapter->data.graphics_bytes, bytes, sizeof(bytes));
    }
    lib_memory_set(out_snapshot, 0, sizeof(*out_snapshot));
    out_snapshot->kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4;
    out_snapshot->pixel_width = IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_WIDTH;
    out_snapshot->pixel_height = IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_HEIGHT;
    ibmpc_hardware_chips_video_graphics_palette(adapter, out_snapshot->palette_rgb);
    for (y = 0u; y < IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_HEIGHT; ++y) {
        const lib_u32 bank = (lib_u32)(y & 1u) * IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_ODD_ROW_OFFSET;
        const lib_u32 row_offset = start_byte + (lib_u32)(y >> 1) *
            IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_BYTES_PER_ROW;
        for (x = 0u; x < IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_WIDTH; ++x) {
            lib_u8 byte = bytes[bank + ((row_offset + (x >> 2)) &
                (IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_ODD_ROW_OFFSET - 1u))];
            out_snapshot->pixels[(lib_u32)y * IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_WIDTH + x] =
                (lib_u8)((byte >> (6u - 2u * (x & 3u))) & 0x03u);
        }
    }
    adapter->data.captured = LIB_TRUE;
    adapter->data.captured_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4;
    adapter->data.captured_generation = adapter->data.dirty_generation;
    adapter->data.captured_mode_control = adapter->data.mode_control;
    adapter->data.captured_color_select = adapter->data.color_select;
    out_snapshot->buffer_changed = buffer_changed;
    out_snapshot->cursor_changed = LIB_FALSE;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_chips_video_capture_high_res_graphics_snapshot(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_memory_reader *memory, ibmpc_hardware_chips_video_snapshot *out_snapshot)
{
    lib_u8 bytes[IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES];
    const lib_u32 start_byte = ((lib_u32)ibmpc_hardware_chips_video_crtc_word(adapter,
        IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH) * 2u) & (IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_ODD_ROW_OFFSET - 1u);
    lib_u16 y;
    lib_u16 x;
    lib_i32 buffer_changed;
    lib_status status;

    if (memory == LIB_NULL || memory->read == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = memory->read(memory->context, IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE, bytes, sizeof(bytes));
    if (status != LIB_STATUS_OK) return status;
    buffer_changed = !adapter->data.captured || adapter->data.captured_kind !=
        IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2 ||
        adapter->data.captured_generation != adapter->data.dirty_generation ||
        adapter->data.captured_mode_control != adapter->data.mode_control ||
        adapter->data.captured_color_select != adapter->data.color_select ||
        lib_memory_compare(adapter->data.graphics_bytes, bytes, sizeof(bytes)) != 0;
    if (buffer_changed) lib_memory_copy(adapter->data.graphics_bytes, bytes, sizeof(bytes));
    lib_memory_set(out_snapshot, 0, sizeof(*out_snapshot));
    out_snapshot->kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2;
    out_snapshot->pixel_width = IBMPC_HARDWARE_CHIPS_VIDEO_CGA_HIGH_RES_WIDTH;
    out_snapshot->pixel_height = IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_HEIGHT;
    ibmpc_hardware_chips_video_high_res_palette(adapter, out_snapshot->palette_rgb);
    for (y = 0u; y < IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_HEIGHT; ++y) {
        const lib_u32 bank = (lib_u32)(y & 1u) * IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_ODD_ROW_OFFSET;
        const lib_u32 row_offset = start_byte + (lib_u32)(y >> 1) *
            IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_BYTES_PER_ROW;

        for (x = 0u; x < IBMPC_HARDWARE_CHIPS_VIDEO_CGA_HIGH_RES_WIDTH; ++x) {
            lib_u8 byte = bytes[bank + ((row_offset + (x >> 3u)) &
                (IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_ODD_ROW_OFFSET - 1u))];

            out_snapshot->pixels[(lib_u32)y * IBMPC_HARDWARE_CHIPS_VIDEO_CGA_HIGH_RES_WIDTH + x] =
                (lib_u8)((byte >> (7u - (x & 7u))) & 0x01u);
        }
    }
    adapter->data.captured = LIB_TRUE;
    adapter->data.captured_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2;
    adapter->data.captured_generation = adapter->data.dirty_generation;
    adapter->data.captured_mode_control = adapter->data.mode_control;
    adapter->data.captured_color_select = adapter->data.color_select;
    out_snapshot->buffer_changed = buffer_changed;
    out_snapshot->cursor_changed = LIB_FALSE;
    return LIB_STATUS_OK;
}

static lib_u32 ibmpc_hardware_chips_video_ega_display_address(const ibmpc_hardware_chips_video_device *adapter,
    lib_u16 address, lib_u8 row_scan)
{
    const lib_u8 mode = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MODE_CONTROL];
    lib_u32 offset = address;

    if ((mode & 0x40u) == 0u) offset = ((offset << 1u) & 0xffffu) |
        ((address >> ((mode & 0x20u) != 0u ? 15u : 13u)) & 1u);
    if ((mode & 1u) == 0u) offset = (offset & ~0x2000u) | ((lib_u32)(row_scan & 1u) << 13u);
    if ((mode & 2u) == 0u) offset = (offset & ~0x4000u) | ((lib_u32)(row_scan & 2u) << 13u);
    return offset;
}

static lib_u16 ibmpc_hardware_chips_video_ega_scanout_address(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 column, lib_u16 y, lib_u8 *out_row_scan)
{
    const lib_u32 scanline = y / ibmpc_hardware_chips_video_ega_vertical_scale(adapter);
    const lib_u32 compare = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_LINE_COMPARE] |
        ((lib_u32)(adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OVERFLOW] & 0x10u) << 4u);
    const lib_u32 height = adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] + 1u;
    const lib_u32 raster = scanline > compare ? scanline - compare - 1u :
        scanline + adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRT_INTERLACE_SKEW];
    const lib_u32 start = scanline > compare ? 0u :
        ibmpc_hardware_chips_video_crtc_word(adapter, IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_START_HIGH);
    const lib_u32 address = start + (raster / height) *
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OFFSET] * 2u +
        (column >> ((adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MODE_CONTROL] & 8u) != 0u ? 1u : 0u));

    *out_row_scan = (lib_u8)(raster % height);
    return (lib_u16)address;
}

static lib_u32 ibmpc_hardware_chips_video_ega_graphics_offset(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 position, lib_u16 y)
{
    lib_u8 row_scan;
    const lib_u16 address = ibmpc_hardware_chips_video_ega_scanout_address(adapter,
        position >> 3u, y, &row_scan);

    return ibmpc_hardware_chips_video_ega_display_address(adapter, address, row_scan);
}

static lib_u8 ibmpc_hardware_chips_video_ega_text_pixel(const ibmpc_hardware_chips_video_device *adapter, lib_u16 x, lib_u16 y)
{
    const lib_u8 width = (adapter->data.sequencer[1] & 1u) != 0u ? 8u : 9u;
    const lib_u8 pan = width == 9u ?
        (adapter->data.attribute[19] == 8u ? 0u : adapter->data.attribute[19] + 1u) :
        adapter->data.attribute[19];
    const lib_u32 position = (lib_u32)x + pan;
    lib_u8 row_scan;
    const lib_u16 address = ibmpc_hardware_chips_video_ega_scanout_address(adapter,
        position / width, y, &row_scan);
    const lib_u32 offset = ibmpc_hardware_chips_video_ega_display_address(adapter, address, row_scan);
    const lib_u8 character = adapter->data.ega_planar_vram[offset];
    const lib_u8 attribute = adapter->data.ega_planar_vram[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES + offset];
    const lib_u8 bank = ibmpc_hardware_chips_video_ega_font_map(adapter, (attribute & 8u) != 0u);
    const lib_u32 bank_bytes = 0x2000u;
    const lib_u8 bits = adapter->data.ega_planar_vram[2u * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES +
        bank * bank_bytes + (lib_u32)character * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_ROWS + row_scan];
    const lib_u8 dot = (lib_u8)(position % width);
    lib_bool foreground = dot < 8u ? (bits & (0x80u >> dot)) != 0u :
        (adapter->data.attribute[16] & 4u) != 0u && character >= 0xc0u &&
        character <= 0xdfu && (bits & 1u) != 0u;
    lib_u8 cursor_top;
    lib_u8 cursor_end;
    const lib_u8 skew = (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_BOTTOM] >> 5u) & 3u;
    lib_u8 cursor_scan;

    if (!ibmpc_hardware_chips_video_ega_output_active(adapter)) return 0u;
    if (ibmpc_hardware_chips_video_ega_blank_at(adapter, x + ibmpc_hardware_chips_video_ega_display_skew_pixels(adapter), y))
        return IBMPC_HARDWARE_CHIPS_VIDEO_EGA_BLANK_PIXEL;
    if ((attribute & 0x77u) == 1u && row_scan == ibmpc_hardware_chips_video_ega_underline_scan(adapter))
        foreground = LIB_TRUE;
    if ((adapter->data.attribute[16] & 8u) != 0u && (attribute & 0x80u) != 0u &&
        (adapter->data.field_phase & 16u) != 0u) foreground = LIB_FALSE;
    if (ibmpc_hardware_chips_video_ega_cursor_bounds(adapter,
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] + 1u,
            &cursor_top, &cursor_end) &&
        (adapter->data.field_phase & 16u) == 0u &&
        position / width >= skew &&
        ibmpc_hardware_chips_video_ega_scanout_address(adapter, position / width - skew, y, &cursor_scan) ==
            ibmpc_hardware_chips_video_crtc_word(adapter, IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_CURSOR_HIGH) &&
        row_scan >= cursor_top && row_scan <= cursor_end) foreground = LIB_TRUE;
    return foreground ? attribute & ibmpc_hardware_chips_video_ega_text_color_mask(adapter) :
        (attribute >> 4u) & ((adapter->data.attribute[16] & 8u) != 0u ? 7u : 15u);
}

static lib_status ibmpc_hardware_chips_video_capture_text_pixels(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_snapshot *snapshot)
{
    const lib_u32 width = (adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED] + 1u) *
        ((adapter->data.sequencer[1] & 1u) != 0u ? 8u : 9u);
    const lib_u32 height = ibmpc_hardware_chips_video_ega_vertical_displayed(adapter) *
        ibmpc_hardware_chips_video_ega_vertical_scale(adapter);
    const lib_bool changed = !adapter->data.captured ||
        adapter->data.captured_kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS ||
        adapter->data.captured_generation != adapter->data.dirty_generation;

    if (width > IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_WIDTH || height > IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_HEIGHT ||
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRT_INTERLACE_SKEW] >
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] ||
        adapter->data.attribute[19] > ((adapter->data.sequencer[1] & 1u) != 0u ? 7u : 8u))
        return LIB_STATUS_UNSUPPORTED;
    lib_memory_set(snapshot, 0, lib_offsetof(ibmpc_hardware_chips_video_snapshot, pixels));
    snapshot->kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS;
    snapshot->pixel_width = (lib_u16)width;
    snapshot->pixel_height = (lib_u16)height;
    for (lib_u32 index = 0u; index < IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES; ++index)
        snapshot->palette_rgb[index] = ibmpc_hardware_chips_video_ega_output_active(adapter) ?
            ibmpc_hardware_chips_video_ega_palette_color(adapter, adapter->data.attribute[index &
                adapter->data.attribute[18] & 15u]) : 0u;
    snapshot->palette_rgb[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_BLANK_PIXEL] = 0u;
    for (lib_u16 y = 0u; y < height; ++y)
        for (lib_u16 x = 0u; x < width; ++x)
            snapshot->pixels[(lib_u32)y * width + x] = ibmpc_hardware_chips_video_ega_text_pixel(adapter, x, y);
    snapshot->buffer_changed = changed;
    snapshot->cursor_changed = LIB_FALSE;
    adapter->data.captured = LIB_TRUE;
    adapter->data.captured_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS;
    adapter->data.captured_generation = adapter->data.dirty_generation;
    return LIB_STATUS_OK;
}

/* Eight palette indices in scan order, low byte first. Multiplication
 * repeats the input every nine bits, placing bit 7 at position 7,
 * bit 6 at 15, ... and bit 0 at 63. Extract one bit per byte. */
static lib_u64 ibmpc_hardware_chips_video_ega_plane_pixels(const ibmpc_hardware_chips_video_device *adapter, lib_u32 offset)
{
    lib_u64 indices = 0u;

    for (lib_u8 plane = 0u; plane < IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES; ++plane) {
        const lib_u8 sample = adapter->data.ega_planar_vram[
            (lib_size)plane * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES + offset];
        const lib_u64 spread = (sample * 0x8040201008040201ull) >> 7u;
        indices |= (spread & 0x0101010101010101ull) << plane;
    }
    return indices;
}

static lib_u8 ibmpc_hardware_chips_video_ega_diagnostic(const ibmpc_hardware_chips_video_device *adapter)
{
    static const lib_u8 mux_bits[4][2] = {
        {0u, 2u}, {1u, 3u}, {4u, 5u}, {0u, 0u}
    };
    const lib_u8 select = (adapter->data.attribute[18] >> 4u) & 3u;
    const lib_u32 horizontal = adapter->data.ega_line_dots;
    const lib_u32 period = adapter->data.ega_field_dots;
    lib_u32 phase, x, y, offset;
    lib_u8 color;
    ibmpc_hardware_chips_video_kind kind;

    const lib_bool graphics = (adapter->data.graphics[6] & 1u) != 0u;

    if (!ibmpc_hardware_chips_video_ega_output_active(adapter) ||
        period == 0u ||
        (ibmpc_hardware_chips_video_status(adapter) & IBMPC_HARDWARE_CHIPS_VIDEO_STATUS_DISPLAY_ENABLE) == 0u ||
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRT_INTERLACE_SKEW] >
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] ||
        adapter->data.attribute[19] > ((adapter->data.sequencer[1] & 1u) != 0u ? 7u : 8u) ||
        select == 3u) return 0u;
    if (graphics && ((adapter->data.sequencer[1] & 1u) == 0u ||
        !ibmpc_hardware_chips_video_ega_display_kind(adapter, &kind))) return 0u;
    if (!graphics && !ibmpc_hardware_chips_video_ega_text_storage_owned(adapter)) return 0u;
    phase = ibmpc_hardware_chips_video_ega_phase(adapter, period);
    x = (phase % horizontal) / ibmpc_hardware_chips_video_ega_horizontal_scale(adapter);
    if (x < ibmpc_hardware_chips_video_ega_display_skew_pixels(adapter)) return 0u;
    x -= ibmpc_hardware_chips_video_ega_display_skew_pixels(adapter);
    y = phase / horizontal;
    if (graphics) {
        x += adapter->data.attribute[19];
        offset = ibmpc_hardware_chips_video_ega_graphics_offset(adapter, x, (lib_u16)y);
        const lib_u32 dot = x & 7u;
        color = (lib_u8)(ibmpc_hardware_chips_video_ega_plane_pixels(adapter, offset) >> (8u * dot));
    } else {
        color = ibmpc_hardware_chips_video_ega_text_pixel(adapter, (lib_u16)x, (lib_u16)y);
    }
    if (color == IBMPC_HARDWARE_CHIPS_VIDEO_EGA_BLANK_PIXEL) return 0u;
    color = adapter->data.attribute[color & adapter->data.attribute[18] & 15u];
    return (lib_u8)(((color >> mux_bits[select][0]) & 1u) << 4u) |
        (lib_u8)(((color >> mux_bits[select][1]) & 1u) << 5u);
}

static lib_u32 ibmpc_hardware_chips_video_dac_color(const ibmpc_hardware_chips_video_device *adapter, lib_u32 index)
{
    const lib_u8 *entry = adapter->data.vga_dac[index &
        adapter->data.vga_dac_mask];
    return
        ((lib_u32)((entry[0] << 2u) | (entry[0] >> 4u)) << 16u) |
        ((lib_u32)((entry[1] << 2u) | (entry[1] >> 4u)) << 8u) |
        (lib_u32)((entry[2] << 2u) | (entry[2] >> 4u));
}

void ibmpc_hardware_chips_video_copy_dac(const ibmpc_hardware_chips_video_device *adapter, lib_u32 rgb[IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES])
{
    for (lib_u16 index = 0u; index < IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES; ++index)
        rgb[index] = ibmpc_hardware_chips_video_dac_color(adapter, index);
}

static lib_u16 ibmpc_hardware_chips_video_planar_height(ibmpc_hardware_chips_video_kind kind)
{
    if (kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16) return IBMPC_HARDWARE_CHIPS_VIDEO_VGA_PLANAR_HEIGHT;
    return kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X350X16 ?
        IBMPC_HARDWARE_CHIPS_VIDEO_EGA_HIGH_RES_HEIGHT : IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_HEIGHT;
}

static lib_status ibmpc_hardware_chips_video_capture_ega_planar_snapshot(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_snapshot *out_snapshot)
{
    ibmpc_hardware_chips_video_kind kind;
    lib_u16 width;
    lib_u16 height;
    lib_u16 y;
    lib_u16 x;
    lib_i32 buffer_changed;

    if (adapter == LIB_NULL || out_snapshot == LIB_NULL ||
        !ibmpc_hardware_chips_video_ega_planar_active(adapter)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    if (!ibmpc_hardware_chips_video_ega_display_kind(adapter, &kind) ||
        adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRT_INTERLACE_SKEW] >
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS]) return LIB_STATUS_UNSUPPORTED;
    /* VGA can select the nine-dot clock before leaving planar scanout.
     * AC13h = 8 then means no pan, not one extra byte of video data. */
    lib_u8 pan = adapter->data.attribute[19];
    if (adapter->data.vga_configured && !(adapter->data.sequencer[1] & 1u) && pan == 8u)
        pan = 0u;
    if (pan > 7u) return LIB_STATUS_UNSUPPORTED;
    width = kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ?
        IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_WIDTH : IBMPC_HARDWARE_CHIPS_VIDEO_CGA_HIGH_RES_WIDTH;
    height = ibmpc_hardware_chips_video_planar_height(kind);
    buffer_changed = !adapter->data.captured || adapter->data.captured_kind != kind ||
        adapter->data.captured_generation != adapter->data.dirty_generation;
    lib_memory_set(out_snapshot, 0, sizeof(*out_snapshot));
    out_snapshot->kind = kind;
    out_snapshot->pixel_width = width;
    out_snapshot->pixel_height = height;
    for (x = 0u; x < IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES; ++x) {
        const lib_u8 index = adapter->data.attribute[x & adapter->data.attribute[18] & 15u];
        out_snapshot->palette_rgb[x] = kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16 ?
            ibmpc_hardware_chips_video_dac_color(adapter, index) : ibmpc_hardware_chips_video_ega_palette_color(adapter, index);
    }
    out_snapshot->palette_rgb[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_BLANK_PIXEL] = 0u;
    for (y = 0u; y < height; ++y) {
        for (x = 0u; x < width;) {
            const lib_u32 offset = ibmpc_hardware_chips_video_ega_graphics_offset(adapter, x + pan, y);
            const lib_u32 dot = (x + pan) & 7u;
            const lib_u64 indices = ibmpc_hardware_chips_video_ega_plane_pixels(adapter, offset);
            lib_u8 *pixels = out_snapshot->pixels + (lib_u32)y * width + x;

            if (!adapter->data.ega_field_dots && !dot && width - x >= 8) {
                for (lib_u8 i = 0u; i < 8u; ++i)
                    pixels[i] = (lib_u8)(indices >> (8u * i));
                x += 8u;
                continue;
            }
            for (lib_u32 i = dot; i < 8u && x < width; ++i, ++x)
                *pixels++ = ibmpc_hardware_chips_video_ega_blank_at(adapter,
                    x + ibmpc_hardware_chips_video_ega_display_skew_pixels(adapter), y) ?
                    IBMPC_HARDWARE_CHIPS_VIDEO_EGA_BLANK_PIXEL : (lib_u8)(indices >> (8u * i));
        }
    }
    adapter->data.captured = LIB_TRUE;
    adapter->data.captured_kind = kind;
    adapter->data.captured_generation = adapter->data.dirty_generation;
    out_snapshot->buffer_changed = buffer_changed;
    out_snapshot->cursor_changed = LIB_FALSE;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_chips_video_capture_vga_mode13_snapshot(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_snapshot *out_snapshot)
{
    lib_u32 pixel;

    if (adapter == LIB_NULL || out_snapshot == LIB_NULL ||
        !ibmpc_hardware_chips_video_vga_mode13_active(adapter)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_set(out_snapshot, 0, sizeof(*out_snapshot));
    out_snapshot->kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256;
    out_snapshot->pixel_width = IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_WIDTH;
    out_snapshot->pixel_height = IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_HEIGHT;
    ibmpc_hardware_chips_video_copy_dac(adapter, out_snapshot->palette_rgb);
    for (pixel = 0u; pixel < IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_WIDTH *
        IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_HEIGHT; ++pixel) {
        const lib_u8 *plane = adapter->data.ega_planar_vram +
            (lib_size)(pixel & 3u) * IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES;
        out_snapshot->pixels[pixel] = plane[pixel >> 2u];
    }
    out_snapshot->buffer_changed = !adapter->data.captured ||
        adapter->data.captured_kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256 ||
        adapter->data.captured_generation != adapter->data.dirty_generation;
    out_snapshot->cursor_changed = LIB_FALSE;
    adapter->data.captured = LIB_TRUE;
    adapter->data.captured_kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256;
    adapter->data.captured_generation = adapter->data.dirty_generation;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_chips_video_capture_blank_ega_snapshot(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_snapshot *out_snapshot)
{
    ibmpc_hardware_chips_video_kind kind;

    if (adapter == LIB_NULL || out_snapshot == LIB_NULL ||
        !ibmpc_hardware_chips_video_ega_display_kind(adapter, &kind)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_set(out_snapshot, 0, sizeof(*out_snapshot));
    out_snapshot->kind = kind;
    out_snapshot->pixel_width = kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ?
        IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_WIDTH : IBMPC_HARDWARE_CHIPS_VIDEO_CGA_HIGH_RES_WIDTH;
    out_snapshot->pixel_height = ibmpc_hardware_chips_video_planar_height(kind);
    out_snapshot->buffer_changed = !adapter->data.captured ||
        adapter->data.captured_kind != kind ||
        adapter->data.captured_generation != adapter->data.dirty_generation;
    out_snapshot->cursor_changed = LIB_FALSE;
    adapter->data.captured = LIB_TRUE;
    adapter->data.captured_kind = kind;
    adapter->data.captured_generation = adapter->data.dirty_generation;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_video_capture_snapshot_from(ibmpc_hardware_chips_video_device *adapter, const ibmpc_hardware_chips_video_memory_reader *memory,
    ibmpc_hardware_chips_video_snapshot *out_snapshot)
{
    if (adapter == LIB_NULL || out_snapshot == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (adapter->data.ega_controller_configured && !adapter->data.vga_configured) {
        /* Reset leaves the EGA scan totals unprogrammed. Until firmware has
         * established a raster there is no display frame to publish. */
        if ((adapter->data.graphics[6] & 1u) == 0u &&
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_TOTAL] == 0u &&
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_CRTC_VERTICAL_TOTAL] == 0u &&
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_HORIZONTAL_DISPLAYED] == 0u &&
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_VERTICAL_DISPLAY_END] == 0u &&
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_OVERFLOW] == 0u &&
            adapter->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_MAXIMUM_RASTER_ADDRESS] == 0u)
            return LIB_STATUS_UNSUPPORTED;
        /* Graphics Miscellaneous selects text/graphics scanout.
         * Attribute Mode controls interpretation of the serialized output. */
        if ((adapter->data.graphics[6] & 1u) != 0u)
            return ibmpc_hardware_chips_video_ega_output_active(adapter) ?
                ibmpc_hardware_chips_video_capture_ega_planar_snapshot(adapter, out_snapshot) :
                ibmpc_hardware_chips_video_capture_blank_ega_snapshot(adapter, out_snapshot);
        /* Retain the existing logical CGA compatibility view. This borrowed-
         * memory model is not physical EGA shift-register qualification. */
        if (ibmpc_hardware_chips_video_is_high_res_graphics_mode(adapter))
            return ibmpc_hardware_chips_video_capture_high_res_graphics_snapshot(adapter, memory, out_snapshot);
        if (ibmpc_hardware_chips_video_is_graphics_mode(adapter))
            return ibmpc_hardware_chips_video_capture_graphics_snapshot(adapter, memory, out_snapshot);
        if (ibmpc_hardware_chips_video_ega_text_storage_owned(adapter) && ibmpc_hardware_chips_video_ega_text_requires_pixels(adapter))
            return ibmpc_hardware_chips_video_capture_text_pixels(adapter, out_snapshot);
        return ibmpc_hardware_chips_video_capture_text_snapshot_from(adapter, memory, out_snapshot);
    }
    if (ibmpc_hardware_chips_video_vga_mode13_active(adapter)) {
        return ibmpc_hardware_chips_video_capture_vga_mode13_snapshot(adapter, out_snapshot);
    }
    if (ibmpc_hardware_chips_video_ega_planar_display_active(adapter)) {
        return ibmpc_hardware_chips_video_capture_ega_planar_snapshot(adapter, out_snapshot);
    }
    if (ibmpc_hardware_chips_video_is_high_res_graphics_mode(adapter)) {
        return ibmpc_hardware_chips_video_capture_high_res_graphics_snapshot(adapter, memory,
            out_snapshot);
    }
    return ibmpc_hardware_chips_video_is_graphics_mode(adapter) ?
        ibmpc_hardware_chips_video_capture_graphics_snapshot(adapter, memory, out_snapshot) :
        ibmpc_hardware_chips_video_capture_text_snapshot_from(adapter, memory, out_snapshot);
}






lib_status ibmpc_hardware_chips_video_create(ibmpc_hardware_chips_video_device **out_video)
{
    ibmpc_hardware_chips_video_device *video;

    if (out_video == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_video = LIB_NULL;
    video = lib_allocate_zero(1u, sizeof(*video));
    if (video == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    ibmpc_hardware_chips_video_reset(video);
    *out_video = video;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_video_observe_bus(const ibmpc_hardware_chips_video_device *video,
    ibmpc_hardware_chips_video_bus_observation *out_observation)
{
    if (video == LIB_NULL || out_observation == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_observation = (ibmpc_hardware_chips_video_bus_observation) {
        .cpu_memory_disabled = ibmpc_hardware_chips_video_ega_cpu_memory_disabled(video),
        .graphics_miscellaneous = video->data.graphics[6u],
        .sequencer_reset = video->data.sequencer[0u],
        .vertical_interrupt = ibmpc_hardware_chips_video_vertical_interrupt(video)
    };
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_video_destroy(ibmpc_hardware_chips_video_device *video)
{
    if (video == LIB_NULL) return;
    ibmpc_hardware_chips_video_finalize(video);
    lib_release(video);
}

/* Execution owner lends a 64 KiB A0000 window until reset or replacement.
 * NULL resumes the original planar decode without touching its latches. */
void ibmpc_hardware_chips_video_set_window(ibmpc_hardware_chips_video_device *video, lib_u8 *window)
{
    video->window = window;
}

static lib_bool ibmpc_hardware_chips_video_in_window(lib_u32 address, lib_size bytes)
{
    return address >= 0xa0000u && address < 0xb0000u && bytes <= 0xb0000u - address;
}

static lib_status ibmpc_hardware_chips_video_memory_read_selected(ibmpc_hardware_chips_video_device *video,
    ibmpc_hardware_chips_video_memory_region region, lib_u32 address, lib_u8 *destination,
    lib_size bytes, lib_bool observe_only)
{
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_CGA && video && video->cga)
        return video->cga->read(video, address, destination, bytes);
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR && video && video->window) {
        if (!destination || !ibmpc_hardware_chips_video_in_window(address, bytes)) return LIB_STATUS_UNSUPPORTED;
        lib_memory_copy(destination, video->window + (address - 0xa0000u), bytes);
        return LIB_STATUS_OK;
    }
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR)
        return ibmpc_hardware_chips_video_ega_planar_read(video, address, destination, bytes,
            observe_only);
    return LIB_STATUS_INVALID_ARGUMENT;
}

lib_status ibmpc_hardware_chips_video_memory_read(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_memory_region region,
    lib_u32 address, lib_u8 *destination, lib_size bytes)
{
    return ibmpc_hardware_chips_video_memory_read_selected(video, region, address, destination,
        bytes, LIB_FALSE);
}

lib_status ibmpc_hardware_chips_video_memory_inspect(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_memory_region region,
    lib_u32 address, lib_u8 *destination, lib_size bytes)
{
    return ibmpc_hardware_chips_video_memory_read_selected(video, region, address, destination,
        bytes, LIB_TRUE);
}

lib_status ibmpc_hardware_chips_video_memory_write(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_memory_region region,
    lib_u32 address, const lib_u8 *source, lib_size bytes)
{
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_CGA && video && video->cga)
        return video->cga->write(video, address, source, bytes);
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR && video && video->window) {
        if (!source || !ibmpc_hardware_chips_video_in_window(address, bytes)) return LIB_STATUS_UNSUPPORTED;
        lib_memory_copy(video->window + (address - 0xa0000u), source, bytes);
        return LIB_STATUS_OK;
    }
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR)
        return ibmpc_hardware_chips_video_ega_planar_write(video, address, source, bytes);
    return LIB_STATUS_INVALID_ARGUMENT;
}

lib_status ibmpc_hardware_chips_video_memory_query(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_memory_region region,
    lib_u32 address, lib_size bytes, lib_bool write)
{
    if (video == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_CGA && video && video->cga)
        return video->cga->query(video, address, bytes, write);
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR && video->window)
        return ibmpc_hardware_chips_video_in_window(address, bytes) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
    if (region == IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR)
        return ibmpc_hardware_chips_video_ega_planar_query(video, address, bytes, write);
    return LIB_STATUS_INVALID_ARGUMENT;
}

void ibmpc_hardware_chips_video_notify_memory_write(ibmpc_hardware_chips_video_device *video, lib_u32 address, lib_size bytes)
{
    ibmpc_hardware_chips_video_ega_write_observer(video, address, bytes);
}
