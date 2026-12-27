#include "lib/types/memory_interface.h"
#include "kvm/window/render.h"

lib_bool kvm_window_frame_size(const kvm_types_window_frame *frame, lib_u32 *out_width, lib_u32 *out_height)
{
    if (frame == LIB_NULL || (frame->text == LIB_NULL && frame->graphics == LIB_NULL) || !out_width || !out_height) return LIB_FALSE;
    if (frame->graphics) {
        *out_width = frame->graphics->width; *out_height = frame->graphics->height;
    } else {
        lib_u32 font_height = frame->text->font_height ?
            frame->text->font_height : KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT;
        if (frame->text->text_columns > LIB_INT32_MAX / 8u ||
            frame->text->text_rows > LIB_INT32_MAX / font_height) return LIB_FALSE;
        *out_width = frame->text->text_columns * 8u;
        *out_height = frame->text->text_rows * font_height;
    }
    if (*out_width == 0u || *out_height == 0u || *out_width > LIB_INT32_MAX || *out_height > LIB_INT32_MAX ||
        (lib_size)*out_width > LIB_SIZE_MAX / *out_height / sizeof(lib_u32)) return LIB_FALSE;
    return LIB_TRUE;
}

/* The displayed surface is the baseline even when the exchange drops frames.
 * Copy only between the first and last changed pixel of each row. */
static void kvm_window_render_graphics(const kvm_types_window_graphics_frame *image,
    lib_u32 *pixels, lib_bool valid, lib_window_rect *damage)
{
    lib_u32 width = image->width;
    for (lib_u32 y = 0; y < image->height; ++y) {
        lib_u32 *row = pixels + (lib_size)y * width;
        const lib_u32 *source = image->pixels + (lib_size)y * image->stride;
        lib_u32 left = 0u, right = width;
        if (valid) {
            /* Skip equal groups without aliasing or alignment assumptions. */
            while (width - left >= 4u) {
                lib_u32 difference = 0u;
                for (lib_u32 i = 0u; i < 4u; ++i)
                    difference |= row[left + i] ^ source[left + i];
                if (difference) break;
                left += 4u;
            }
            while (left < width && row[left] == source[left]) ++left;
            if (left == width) continue;
            while (row[right - 1u] == source[right - 1u]) --right;
        }
        lib_memory_copy(row + left, source + left, (right - left) * sizeof(*row));
        if ((lib_i32)left < damage->left) damage->left = (lib_i32)left;
        if ((lib_i32)right > damage->right) damage->right = (lib_i32)right;
        if (!damage->bottom) damage->top = (lib_i32)y;
        damage->bottom = (lib_i32)y + 1;
    }
}

/* Cursor state is painted separately. Compare only immutable raster inputs. */
lib_bool kvm_window_same_text_image(const kvm_types_text_frame *a, const kvm_types_text_frame *b)
{
    return b && a->text_columns == b->text_columns && a->text_rows == b->text_rows &&
        a->stride == b->stride && a->font_height == b->font_height &&
        a->underline_row == b->underline_row &&
        !lib_memory_compare(a->cells, b->cells, (lib_size)a->stride * a->text_rows * sizeof(*a->cells)) &&
        !lib_memory_compare(a->text_palette, b->text_palette, sizeof(a->text_palette)) &&
        (a->font == b->font || (a->font && b->font &&
            !lib_memory_compare(a->font, b->font, sizeof(*a->font))));
}

/* Compare one eight-pixel scan at a time. Only its changed endpoints can
 * extend the damage rectangle. */
static inline void kvm_window_render_draw_scan(lib_u32 *pixels, const lib_u32 colours[2],
    lib_u8 bits, lib_i32 x, lib_i32 y, lib_bool valid, lib_window_rect *damage)
{
    lib_u32 scan[8];
    for (lib_u32 i = 0u; i < 8u; ++i)
        scan[i] = colours[(bits >> (7u - i)) & 1u];
    lib_i32 left = 0, right = 8;
    if (valid) {
        while (left < 8 && pixels[left] == scan[left]) ++left;
        if (left == 8) return;
        while (pixels[right - 1] == scan[right - 1]) --right;
    }
    lib_memory_copy(pixels, scan, sizeof(scan));
    if (x + left < damage->left) damage->left = x + left;
    if (x + right > damage->right) damage->right = x + right;
    if (y < damage->top) damage->top = y;
    if (y + 1 > damage->bottom) damage->bottom = y + 1;
}

/* One host strip may mix narrow and wide scalars. Apply palette and
 * decoration here, with exactly the same pixel comparison as VGA glyphs. */
static const lib_u32 *kvm_window_render_raster_strip(lib_window *window,
    const kvm_types_text_cell *cells, lib_u32 columns, lib_u32 height, lib_u32 *out_covered)
{
    lib_u32 scalars[LIB_WINDOW_MASK_WIDTH / 8u];
    lib_u32 edges[LIB_WINDOW_MASK_WIDTH / 8u + 1u] = {0};
    lib_u32 count = 0u, i = 0u;
    while (i < columns) {
        lib_u32 symbol = kvm_base_text_symbol(cells[i]);
        lib_u32 next = i + (kvm_base_text_width(cells[i]) == KVM_TYPES_TEXT_WIDE ? 2u : 1u);
        if (symbol >= KVM_TYPES_TEXT_GLYPH_BASE || next > LIB_WINDOW_MASK_WIDTH / 8u) break;
        scalars[count++] = symbol ? symbol : 32u;
        edges[count] = next * 8u;
        i = next;
    }
    *out_covered = i;
    return lib_window_raster(window, scalars, edges, count, height);
}

static inline lib_u8 kvm_window_render_mask_bits(const lib_u32 *mask)
{
    lib_u8 bits = 0u;
    for (lib_u32 i = 0u; i < 8u; ++i)
        bits = (lib_u8)((bits << 1) | ((mask[i] & 0xffffffu) == 0u));
    return bits;
}

static lib_bool kvm_window_render_text(const kvm_types_text_frame *text,
    lib_u32 *pixels, lib_u32 width, lib_bool valid, lib_window_rect *damage,
    lib_window *window)
{
    const lib_u32 height = text->font_height ? text->font_height : KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT;
    for (lib_u32 row = 0u; row < text->text_rows; ++row) {
        const kvm_types_text_cell *cells = text->cells + (lib_size)row * text->stride;
        const lib_u32 *strip = LIB_NULL;
        lib_u32 remaining = 0u;
        for (lib_u32 column = 0u; column < text->text_columns; ++column) {
            lib_u32 symbol = kvm_base_text_symbol(cells[column]);
            lib_u32 attr = kvm_base_text_attribute(kvm_base_text_width(cells[column]) == KVM_TYPES_TEXT_TAIL ?
                cells[column - 1u] : cells[column]);
            lib_u32 colours[] = {text->text_palette[(attr >> 4) & 15u], text->text_palette[attr & 15u]};
            lib_u32 underline = (attr & 256u) ? text->underline_row : height;
            const lib_u8 *glyph = LIB_NULL;
            if (symbol >= KVM_TYPES_TEXT_GLYPH_BASE) {
                const lib_u8 *bank = (symbol & 256u) ? text->font->secondary : text->font->primary;
                glyph = bank + (symbol & 255u) * KVM_TYPES_WINDOW_FONT_HEIGHT;
            } else if (!remaining && symbol && symbol != 32u) {
                strip = kvm_window_render_raster_strip(window, cells + column, text->text_columns - column, height, &remaining);
                if (!strip) return LIB_FALSE;
            }
            for (lib_u32 scan = 0; scan < height; ++scan) {
                lib_u32 y = row * height + scan;
                lib_u8 bits = remaining ? kvm_window_render_mask_bits(strip + scan * LIB_WINDOW_MASK_WIDTH) :
                    glyph ? glyph[scan] : 0u;
                kvm_window_render_draw_scan(pixels + (lib_size)y * width + column * 8u, colours,
                    scan == underline ? 0xffu : bits, (lib_i32)column * 8, (lib_i32)y, valid, damage);
            }
            if (remaining) {
                strip += 8u;
                --remaining;
            }
        }
    }
    return LIB_TRUE;
}

lib_bool kvm_window_render_frame(const kvm_types_window_frame *frame, lib_u32 *pixels,
    lib_u32 width, lib_u32 height, lib_bool *valid,
    lib_window *window, lib_window_rect *out_changed)
{
    lib_window_rect damage = {(lib_i32)width, (lib_i32)height, 0, 0};
    /* Compare against the rendered surface even after dropped frames. */
    if (frame->graphics)
        kvm_window_render_graphics(frame->graphics, pixels, *valid, &damage);
    else if (!kvm_window_render_text(frame->text, pixels, width, *valid, &damage, window)) {
        *valid = LIB_FALSE;
        return LIB_FALSE;
    }
    *valid = LIB_TRUE;
    if (damage.right == 0) return LIB_FALSE;
    *out_changed = damage;
    return LIB_TRUE;
}
