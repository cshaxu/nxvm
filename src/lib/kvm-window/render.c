#include "lib/types/memory_interface.h"
#include "lib/kvm-window/render.h"

lib_bool kvm_window_frame_size(const kvm_window_frame *frame, lib_u32 *width, lib_u32 *height)
{
    if (frame == LIB_NULL || (frame->text == LIB_NULL && frame->graphics == LIB_NULL) || !width || !height) return LIB_FALSE;
    if (frame->graphics) {
        *width = frame->graphics->width; *height = frame->graphics->height;
    } else {
        lib_u32 font_height = frame->text->base.font_height ?
            frame->text->base.font_height : KVM_TEXT_FONT_DEFAULT_HEIGHT;
        if (frame->text->base.text_columns > LIB_INT32_MAX / 8u ||
            frame->text->base.text_rows > LIB_INT32_MAX / font_height) return LIB_FALSE;
        *width = frame->text->base.text_columns * 8u;
        *height = frame->text->base.text_rows * font_height;
    }
    if (*width == 0u || *height == 0u || *width > LIB_INT32_MAX || *height > LIB_INT32_MAX ||
        (lib_size)*width > LIB_SIZE_MAX / *height / sizeof(lib_u32)) return LIB_FALSE;
    return LIB_TRUE;
}

static inline void kvm_window_update_pixel(lib_u32 *destination, lib_u32 colour,
    lib_u32 x, lib_u32 y, lib_bool valid, kvm_window_rect *damage)
{
    if (valid && *destination == colour) return;
    *destination = colour;
    if ((lib_i32)x < damage->left) damage->left = (lib_i32)x;
    if ((lib_i32)y < damage->top) damage->top = (lib_i32)y;
    if ((lib_i32)x + 1 > damage->right) damage->right = (lib_i32)x + 1;
    if ((lib_i32)y + 1 > damage->bottom) damage->bottom = (lib_i32)y + 1;
}

/* The displayed surface is the baseline even when the exchange drops frames.
 * Copy only between the first and last changed pixel of each row. */
static void kvm_window_render_graphics(const kvm_window_graphics_frame *image,
    lib_u32 *pixels, lib_bool valid, kvm_window_rect *damage)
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

static void kvm_window_render_text(const kvm_window_text_frame *text,
    lib_u32 *pixels, lib_u32 width, lib_u32 height, lib_bool valid, kvm_window_rect *damage)
{
    const lib_u32 cell_height = text->base.font_height ?
        text->base.font_height : KVM_TEXT_FONT_DEFAULT_HEIGHT;
    for (lib_u32 row = 0u; row < height; ++row) {
        lib_u32 *destination = pixels + (lib_size)row * width;
        const kvm_text_cell *cells = text->base.cells + (lib_size)(row / cell_height) * text->base.stride;
        lib_u32 scan = row % cell_height;
        lib_bool underline = scan == text->base.underline_row;
        for (lib_u32 column = 0u; column < text->base.text_columns; ++column) {
            const kvm_text_cell *cell = &cells[column];
            const lib_u8 *font = cell->glyph_bank ? text->secondary_font : text->font;
            lib_u8 bits = underline && cell->underline ? 0xffu :
                font[(lib_size)cell->glyph_index * KVM_WINDOW_FONT_HEIGHT + scan];
            lib_u32 foreground = text->base.text_palette[cell->foreground];
            lib_u32 background = text->base.text_palette[cell->background];
            for (lib_u32 bit = 0u; bit < 8u; ++bit) {
                lib_u32 x = column * 8u + bit;
                lib_u32 colour = (bits & (0x80u >> bit)) ? foreground : background;
                kvm_window_update_pixel(&destination[x], colour, x, row, valid, damage);
            }
        }
    }
}

lib_bool kvm_window_render_frame(const kvm_window_frame *frame, lib_u32 *pixels,
    lib_u32 width, lib_u32 height, lib_bool *valid, kvm_window_rect *changed)
{
    kvm_window_rect damage = {(lib_i32)width, (lib_i32)height, 0, 0};
    lib_u32 frame_width, frame_height;
    if (!pixels || !valid || !changed ||
        !kvm_window_frame_size(frame, &frame_width, &frame_height) ||
        width != frame_width || height != frame_height) return LIB_FALSE;
    /* Compare against the rendered surface even after dropped frames. */
    if (frame->graphics)
        kvm_window_render_graphics(frame->graphics, pixels, *valid, &damage);
    else
        kvm_window_render_text(frame->text, pixels, width, height, *valid, &damage);
    *valid = LIB_TRUE;
    if (damage.right == 0) return LIB_FALSE;
    *changed = damage;
    return LIB_TRUE;
}
