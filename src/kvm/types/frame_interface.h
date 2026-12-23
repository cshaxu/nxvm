#ifndef KVM_TYPES_FRAME_INTERFACE_H
#define KVM_TYPES_FRAME_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Shared text fields only. Stride/capacity are in cells, not bytes.
 * The producer owns cells; publication makes them immutable until retirement.
 * Palette entries are 0x00RRGGBB.
 * Glyph indices select resources supplied by the receiving leaf's frame.
 * Zero dimensions, insufficient stride/capacity and overflow are invalid.
 * Off-surface/hidden cursors do not invalidate a frame.
 * font_height == 0 means 16 scanlines. Underline uses the cell foreground at
 * underline_row; an out-of-height position draws nothing. Cursor spans are
 * [start, start+height), clipped to the font; zero height is empty. Their union
 * is one cursor. DISABLED hides; HOST delegates blinking; SOURCE supplies phase.
 * Window uses exactly one phase owner. Console approximates shape and uses its
 * native host blinking for both enabled modes, ignoring source phase. */
#define KVM_TEXT_FONT_DEFAULT_HEIGHT 16u

typedef struct kvm_text_cell {
    lib_u8 glyph_index;
    lib_u8 glyph_bank; /* 0 primary, 1 secondary */
    lib_u8 foreground; /* palette index 0..15 */
    lib_u8 background; /* palette index 0..15 */
    lib_u8 underline; /* 0 disabled, 1 enabled */
} kvm_text_cell;

_Static_assert(sizeof(kvm_text_cell) == 5u, "Text cells must have no padding");

typedef struct kvm_text_cursor_span {
    lib_u32 start;
    lib_u32 height;
} kvm_text_cursor_span;

typedef enum kvm_cursor_mode {
    KVM_CURSOR_DISABLED = 0,
    KVM_CURSOR_HOST = 1,
    KVM_CURSOR_SOURCE = 2
} kvm_cursor_mode;

typedef struct kvm_text_frame {
    lib_u32 text_columns;
    lib_u32 text_rows;
    lib_u32 stride;
    lib_size capacity;
    lib_i32 cursor_column;
    lib_i32 cursor_row;
    kvm_text_cursor_span cursor[2];
    lib_u32 underline_row;
    kvm_cursor_mode cursor_mode;
    lib_bool cursor_phase; /* SOURCE only; HOST owns its own phase. */
    kvm_text_cell *cells;
    lib_u32 text_palette[16u]; /* 0x00RRGGBB */
    lib_u32 font_height;
} kvm_text_frame;

/* One BMP character (excluding surrogate code units) per glyph index. Both banks are copied frame data, not
 * resources retained from a caller. Each cell's glyph_bank selects the map. */
typedef struct kvm_console_character_map {
    lib_u16 primary[256u];
    lib_u16 secondary[256u];
} kvm_console_character_map;

typedef struct kvm_console_text_frame {
    kvm_text_frame base;
    kvm_console_character_map *characters;
} kvm_console_text_frame;

#define KVM_WINDOW_FONT_HEIGHT 32u
#define KVM_WINDOW_FONT_GLYPHS 256u

typedef struct kvm_window_text_frame {
    kvm_text_frame base;
    /* Fixed slot stride; active height (zero defaults to 16) is in base. */
    lib_u8 font[KVM_WINDOW_FONT_GLYPHS * KVM_WINDOW_FONT_HEIGHT];
    lib_u8 secondary_font[KVM_WINDOW_FONT_GLYPHS * KVM_WINDOW_FONT_HEIGHT];
} kvm_window_text_frame;

typedef struct kvm_window_graphics_frame {
    lib_u32 width;
    lib_u32 height;
    lib_u32 stride; /* Pixels, including uninterpreted row padding. */
    /* Complete image, numeric 0x00RRGGBB (no alpha); visible high bytes must
     * be zero. Damage is derived by the receiving Window. */
    lib_size capacity; /* Pixels available at pixels. */
    lib_u32 *pixels;
} kvm_window_graphics_frame;

/* Exactly one payload pointer is non-null. Published payloads remain immutable
 * for the complete lifetime of their exchange slot. */
typedef struct kvm_window_frame {
    lib_u32 sequence;
    const kvm_window_text_frame *text;
    const kvm_window_graphics_frame *graphics;
} kvm_window_frame;

/* Producer-owned backing for one reusable slot, not another transport schema.
 * Only the active payload occupies storage. Never shallow-copy this object. */
typedef struct kvm_window_frame_storage {
    kvm_window_frame frame;
    union {
        kvm_window_text_frame *text;
        kvm_window_graphics_frame *graphics;
    } data;
} kvm_window_frame_storage;

typedef lib_status (*kvm_frame_fill)(void *context, kvm_window_frame_storage *window,
    kvm_console_text_frame *console, lib_bool *produced);

/* Executor borrows this output. The returned view lasts until the next
 * capture or invalidation. No new frame leaves the previous one intact. */
typedef struct kvm_frame_output {
    void *context;
    lib_status (*capture)(void *context, lib_u32 generation, kvm_frame_fill fill,
        void *source, const kvm_window_frame **published);
    void (*invalidate)(void *context);
} kvm_frame_output;

#endif
