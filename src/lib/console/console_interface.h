#ifndef LIB_CONSOLE_INTERFACE_H
#define LIB_CONSOLE_INTERFACE_H

/* Sink callbacks must not synchronously reenter sink replacement or destroy
 * on the same Console. Detach waits for callbacks; output replacement waits
 * for writes. These gates block instead of busy-waiting. */

#include "lib/types/input_interface.h"

/* A logical Console is a synchronous endpoint.  It deliberately has no
 * native handle, process ownership, reader, or presentation policy. Console
 * Broker alone binds a logical object to native Console I/O. */

typedef enum lib_console_mode {
    LIB_CONSOLE_RAW_EVENTS,
    LIB_CONSOLE_COOKED_LINES
} lib_console_mode;

/* Standard streams before any Console or Broker exists. The second query also
 * requires a single process, line input, console stderr and no hidden startup. */
lib_bool lib_console_is_attached(void);
lib_bool lib_console_is_interactive_and_unshared(void);
void lib_console_wait_line(void);

/* Best effort on the active host desktop. Binding an input reader never requests focus. */
void lib_console_request_focus(void);

typedef struct lib_console lib_console;

#define LIB_CONSOLE_LINE_CAPACITY 1024u

typedef enum lib_console_event_kind {
    LIB_CONSOLE_EVENT_RAW_KEY,
    LIB_CONSOLE_EVENT_RAW_MOUSE,
    LIB_CONSOLE_EVENT_COOKED_LINE,
    LIB_CONSOLE_EVENT_REJECTED_LINE,
    /* Unexpected reader failure; cancellation during replacement is not failure. */
    LIB_CONSOLE_EVENT_IO_FAILURE,
    /* Binding succeeded. Receivers may wake output workers; callbacks must
     * not synchronously reenter the broker or render into the binding. */
    LIB_CONSOLE_EVENT_ACTIVATED,
    /* New binding input begins after this synchronous callback returns.
     * Clear local input state only: no output, broker reentry or destruction.
     * This is not activation success or permanent source retirement. */
    LIB_CONSOLE_EVENT_INPUT_RESET,
    /* Host output changed. Schedule a repaint without resetting input. */
    LIB_CONSOLE_EVENT_REDRAW
} lib_console_event_kind;

typedef struct lib_console_raw_mouse {
    /* Absolute zero-based screen-buffer cells, not relative pixel motion.
     * buttons uses LIB_MOUSE_BUTTON_*; no native input-record bits escape. */
    lib_i32 column;
    lib_i32 row;
    /* Signed sub-detent deltas, 120 per detent, positive right/up. */
    lib_i32 wheel_x;
    lib_i32 wheel_y;
    lib_u32 buttons;
    lib_bool double_click; /* Host-reported second press, never a held state. */
} lib_console_raw_mouse;

typedef struct lib_console_line {
    /* UTF-8 bytes excluding NUL and CR/LF, at most CAPACITY-1. Invalid or
     * oversized native lines are drained and delivered as REJECTED_LINE. */
    lib_u32 length;
    char text[LIB_CONSOLE_LINE_CAPACITY];
} lib_console_line;

typedef struct lib_console_event {
    lib_console_event_kind kind;
    lib_u32 binding_generation;
    union {
        lib_key_record raw_key;
        lib_console_raw_mouse raw_mouse;
        lib_console_line line;
    } value;
} lib_console_event;

typedef struct lib_console_cell {
    lib_u16 character; /* UTF-16 unit. Pairs never cross a row. */
    lib_u8 attribute; /* foreground low nibble, background high nibble */
    lib_u8 underline; /* 0 or 1 */
} lib_console_cell;

_Static_assert(sizeof(lib_console_cell) == 4u &&
    lib_offsetof(lib_console_cell, attribute) == 2u &&
    lib_offsetof(lib_console_cell, underline) == 3u, "Console cell layout");

/* Project a validated scalar to one cell, or two when out_tail is supplied.
 * A wide BMP character reserves a blank continuation. A supplementary scalar
 * cannot displace the next cell if only one was allocated. */
static inline lib_console_cell lib_console_project_cell(lib_u32 scalar,
    lib_u8 attribute, lib_bool underline, lib_console_cell *out_tail)
{
    lib_console_cell lead = { (lib_u16)scalar, attribute, underline };
    if (out_tail) {
        *out_tail = lead;
        out_tail->character = ' ';
        if (scalar >= 0x10000u) {
            scalar -= 0x10000u;
            lead.character = (lib_u16)(0xd800u + (scalar >> 10));
            out_tail->character = (lib_u16)(0xdc00u + (scalar & 0x3ffu));
        }
    } else if (scalar >= 0x10000u) {
        lead.character = 0xfffdu;
    }
    return lead;
}

/* Borrowed until write returns. The producer validates cell values
 * before publication. Palette entries use 0x00RRGGBB. */
typedef struct lib_console_text_frame {
    lib_u32 columns;
    lib_u32 rows;
    lib_u32 stride; /* Array elements per row. */
    lib_size capacity; /* Cell count including stride padding. */
    /* Cells equal the preceding successful frame on this logical Console.
     * The caller serializes that comparison and its frame writes. This only
     * permits reuse: binding/geometry changes still require complete output.
     * False is always safe. Palette and cursor are applied independently. */
    lib_bool cells_unchanged;
    lib_console_cell *cells;
    lib_u32 palette[16u];
    lib_i32 cursor_column;
    lib_i32 cursor_row;
    lib_u8 cursor_top;
    lib_u8 cursor_bottom;
    /* The producer supplies an in-frame visible cursor. The host owns blink. */
    lib_bool cursor_visible;
    lib_u32 font_height;
} lib_console_text_frame;

/* Borrow the producer's event only during the call. Copy any value
 * needed by a later callback or queue consumer. */
typedef void (*lib_console_event_sink)(void *context,
    const lib_console_event *event);

lib_status lib_console_create(lib_console **out_console);
lib_console *lib_console_retain(lib_console *console);
/* Reference release is private ownership bookkeeping.  It never creates a
 * caller-visible half-Console. Sink setters require a live Console. */
void lib_console_release(lib_console *console);
void lib_console_set_event_sink(lib_console *console,
    lib_console_event_sink sink, void *context);
/* Each write is a complete UTF-8 sequence, length in bytes; malformed input
 * returns INVALID_ARGUMENT before output. Native I/O failure may have emitted
 * a prefix. No rollback or replay. Empty writes succeed without a sink.
 * Nonempty writes return INVALID_STATE for unbound or superseded output. */
lib_status lib_console_write_text(lib_console *console,
    const char *text, lib_size length);
/* INVALID_STATE indicates a skipped frame (unbound or superseded binding). */
lib_status lib_console_write_text_frame(lib_console *console,
    const lib_console_text_frame *frame);

#endif
