#ifndef KVM_TYPES_FRAME_INTERFACE_H
#define KVM_TYPES_FRAME_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Shared text fields only. Stride/capacity are in cells, not bytes.
 * The producer owns cells; publication makes them immutable until retirement.
 * Palette entries are 0x00RRGGBB.
 * Glyph references select the optional font. Direct scalars need no font.
 * Zero dimensions, insufficient stride/capacity and overflow are invalid.
 * Off-surface/hidden cursors do not invalidate a frame.
 * font_height == 0 means 16 scanlines. Underline uses the cell foreground at
 * underline_row; an out-of-height position draws nothing. Cursor spans are
 * [start, start+height), clipped to the font; zero height is empty. Their union
 * is one cursor. DISABLED hides; HOST delegates blinking; SOURCE supplies phase.
 * Window uses exactly one phase owner. Console approximates shape and uses its
 * native host blinking for both enabled modes, ignoring source phase. */
#define KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT 16u

/* Bits 0..20 encode a scalar or banked glyph. Bits 21..29 hold VGA
 * foreground, background and underline. Width occupies the top two bits.
 * Producer arguments must fit their fields. A wide scalar owns the following
 * tail in the same row. Padding is never interpreted. */
#define KVM_TYPES_TEXT_GLYPH_BASE 0x110000u
enum { KVM_TYPES_TEXT_NARROW, KVM_TYPES_TEXT_WIDE, KVM_TYPES_TEXT_TAIL };
typedef lib_u32 kvm_types_text_cell;

#define KVM_TYPES_WINDOW_FONT_HEIGHT 32u
#define KVM_TYPES_WINDOW_FONT_GLYPHS 256u

typedef struct kvm_types_console_character_map {
    lib_u16 primary[256u];
    lib_u16 secondary[256u];
} kvm_types_console_character_map;

typedef struct kvm_types_text_font {
    lib_u8 primary[KVM_TYPES_WINDOW_FONT_GLYPHS * KVM_TYPES_WINDOW_FONT_HEIGHT];
    lib_u8 secondary[KVM_TYPES_WINDOW_FONT_GLYPHS * KVM_TYPES_WINDOW_FONT_HEIGHT];
    kvm_types_console_character_map characters;
} kvm_types_text_font;

typedef struct kvm_types_text_cursor_span {
    lib_u32 start;
    lib_u32 height;
} kvm_types_text_cursor_span;

typedef enum kvm_types_cursor_mode {
    KVM_TYPES_CURSOR_DISABLED = 0,
    KVM_TYPES_CURSOR_HOST = 1,
    KVM_TYPES_CURSOR_SOURCE = 2
} kvm_types_cursor_mode;

typedef struct kvm_types_text_frame {
    lib_u32 text_columns;
    lib_u32 text_rows;
    lib_u32 stride;
    lib_size capacity;
    lib_i32 cursor_column;
    lib_i32 cursor_row;
    kvm_types_text_cursor_span cursor[2];
    lib_u32 underline_row;
    kvm_types_cursor_mode cursor_mode;
    lib_bool cursor_phase; /* SOURCE only; HOST owns its own phase. */
    kvm_types_text_cell *cells;
    lib_u32 text_palette[16u]; /* 0x00RRGGBB */
    lib_u32 font_height;
    kvm_types_text_font *font;
} kvm_types_text_frame;

typedef struct kvm_types_window_graphics_frame {
    lib_u32 width;
    lib_u32 height;
    lib_u32 stride; /* Pixels, including uninterpreted row padding. */
    /* Complete image, numeric 0x00RRGGBB (no alpha); visible high bytes must
     * be zero. Damage is derived by the receiving Window. */
    lib_size capacity; /* Pixels available at pixels. */
    lib_u32 *pixels;
} kvm_types_window_graphics_frame;

/* Exactly one payload pointer is non-null. Published payloads remain immutable
 * for the complete lifetime of their exchange slot. */
typedef struct kvm_types_window_frame {
    lib_u32 sequence;
    const kvm_types_text_frame *text;
    const kvm_types_window_graphics_frame *graphics;
} kvm_types_window_frame;

/* Producer-owned backing for one reusable slot, not another transport schema.
 * Only the active payload occupies storage. Never shallow-copy this object. */
typedef struct kvm_types_window_frame_storage {
    kvm_types_window_frame frame;
    union {
        kvm_types_text_frame *text;
        kvm_types_window_graphics_frame *graphics;
    } data;
} kvm_types_window_frame_storage;

typedef lib_status (*kvm_types_frame_fill)(void *context, kvm_types_window_frame_storage *window,
    lib_bool *out_produced);

/* Executor borrows this output. The returned view lasts until the next
 * capture or invalidation. No new frame leaves the previous one intact. */
typedef struct kvm_types_frame_output {
    lib_status (*capture)(void *context, lib_u32 generation, kvm_types_frame_fill fill,
        void *source, const kvm_types_window_frame **out_published);
    void (*invalidate)(void *context);
    void *context;
} kvm_types_frame_output;

#endif
