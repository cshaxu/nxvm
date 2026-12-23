#include "lib/types/atomic_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/console-broker/win32/backend.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_text_interface.h"

static lib_win32_colorref console_broker_colorref_from_rgb(lib_u32 rgb)
{
    return lib_win32_rgb((rgb >> 16u) & 0xffu, (rgb >> 8u) & 0xffu, rgb & 0xffu);
}

static lib_bool console_broker_fit_viewport(lib_win32_small_rect *viewport,
    const lib_win32_small_rect *target, lib_win32_coord buffer,
    lib_win32_coord maximum)
{
    lib_i32 width, height;

    *viewport = *target;
    width = viewport->Right - viewport->Left + 1;
    height = viewport->Bottom - viewport->Top + 1;
    if (width > maximum.X) width = maximum.X;
    if (height > maximum.Y) height = maximum.Y;
    if (width <= 0 || height <= 0 || buffer.X < width || buffer.Y < height)
        return LIB_FALSE;
    if (viewport->Left < 0) viewport->Left = 0;
    if (viewport->Top < 0) viewport->Top = 0;
    if (viewport->Left + width > buffer.X) viewport->Left = buffer.X - width;
    if (viewport->Top + height > buffer.Y) viewport->Top = buffer.Y - height;
    viewport->Right = viewport->Left + width - 1;
    viewport->Bottom = viewport->Top + height - 1;
    return LIB_TRUE;
}

/* Screen-buffer metadata does not reliably restore the visible rectangle on
 * every Console host. Apply that metadata first, then restore the saved,
 * inclusive cell rectangle through its dedicated native operation. The
 * backing buffer is independent from the visible viewport: a narrow desktop
 * may be unable to expose all of an otherwise valid saved buffer. */
static lib_status console_broker_apply_display(lib_win32_handle output,
    const lib_win32_console_screen_buffer_infoex *source, lib_bool restore_cursor)
{
    lib_win32_console_screen_buffer_infoex display = *source;
    lib_win32_console_screen_buffer_info current;
    lib_win32_small_rect temporary, viewport;

    if (!lib_win32_get_console_screen_buffer_info(output, &current) ||
        !console_broker_fit_viewport(&temporary, &source->srWindow,
            display.dwSize, current.dwMaximumWindowSize)) return LIB_STATUS_IO_ERROR;
    display.srWindow = temporary;
    /* This metadata setter takes exclusive right/bottom endpoints. */
    ++display.srWindow.Right;
    ++display.srWindow.Bottom;
    /* This optional extended metadata operation is the only palette-specific
     * capability boundary. A caller may retain text output when it is absent. */
    if (!lib_win32_set_console_screen_buffer_info_ex(output, &display))
        return LIB_STATUS_UNSUPPORTED;
    /* A handoff cannot recover discarded cells by regrowing its buffer. */
    if (restore_cursor) {
        /* Setting the cooked echo cursor can scroll the viewport. */
        if (!lib_win32_get_console_screen_buffer_info(output, &current) ||
            current.dwSize.X != source->dwSize.X || current.dwSize.Y != source->dwSize.Y ||
            !lib_win32_set_console_cursor_position(output, source->dwCursorPosition))
            return LIB_STATUS_IO_ERROR;
    }
    /* The temporary rectangle only made metadata legal. Rebuild the final
     * rectangle from the saved target after cursor movement and the new
     * backing buffer are active. */
    if (!lib_win32_get_console_screen_buffer_info(output, &current) ||
        !console_broker_fit_viewport(&viewport, &source->srWindow,
            current.dwSize, current.dwMaximumWindowSize) ||
        !lib_win32_set_console_window_info(output, LIB_WIN32_TRUE, &viewport))
        return LIB_STATUS_IO_ERROR;
    /* Some hosts couple viewport and buffer size. A screen handoff must not
     * report restoration after that final operation silently changed capacity.
     * Palette-only writes instead establish their text extent below. */
    if (restore_cursor &&
        (!lib_win32_get_console_screen_buffer_info(output, &current) ||
         current.dwSize.X != source->dwSize.X || current.dwSize.Y != source->dwSize.Y))
        return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

static lib_bool console_broker_ensure_text_surface(console_broker_backend *backend,
    lib_u32 columns, lib_u32 rows, lib_win32_coord *cursor)
{
    lib_win32_handle output = backend->output;
    lib_win32_console_screen_buffer_info info;
    lib_win32_coord required;

    if (output == LIB_NULL || output == LIB_WIN32_INVALID_HANDLE_VALUE ||
        !lib_win32_get_console_screen_buffer_info(output, &info)) return LIB_FALSE;
    required.X = info.dwSize.X < (lib_win32_short)columns ?
        (lib_win32_short)columns : info.dwSize.X;
    required.Y = info.dwSize.Y < (lib_win32_short)rows ?
        (lib_win32_short)rows : info.dwSize.Y;
    /* A host may shrink backing storage between frames without making the
     * next frame itself need growth. The cache is invalid, but only rows that
     * still exist can remain part of the next frame's clearing coverage. */
    if (backend->coverage_rows > (lib_u16)info.dwSize.Y) {
        backend->previous_columns = backend->previous_rows = 0u;
        backend->coverage_rows = (lib_u16)info.dwSize.Y;
    }
    if (backend->coverage_columns > (lib_u16)info.dwSize.X) {
        backend->previous_columns = backend->previous_rows = 0u;
        backend->coverage_columns = (lib_u16)info.dwSize.X;
    }
    /* Frame storage is independent of the host's visible window. Preserve its
     * font and scroll position, including when the whole frame cannot fit. */
    if (required.X != info.dwSize.X || required.Y != info.dwSize.Y) {
        /* Surface geometry changed, so no completed-frame cache is valid. */
        backend->previous_columns = backend->previous_rows = 0u;
        if (!lib_win32_set_console_screen_buffer_size(output, required)) return LIB_FALSE;
    }
    if (!lib_win32_get_console_screen_buffer_info(output, &info)) return LIB_FALSE;
    *cursor = info.dwCursorPosition;
    return info.dwSize.X >= required.X && info.dwSize.Y >= required.Y;
}

lib_status console_broker_select_output(console_broker_backend *backend,
    lib_win32_handle output)
{
    lib_win32_console_screen_buffer_infoex *previous, *next;
    if (backend->output == output) return LIB_STATUS_OK;
    previous = backend->output == backend->cooked_output ?
        &backend->cooked_display : &backend->raw_display;
    next = output == backend->cooked_output ? &backend->cooked_display : &backend->raw_display;
    /* A failed metadata restore must not replace that buffer's saved state
     * with its half-restored state when the broker rolls back. */
    if (backend->output_ready) {
        previous->cbSize = sizeof(*previous);
        if (!lib_win32_get_console_screen_buffer_info_ex(backend->output, previous))
            return LIB_STATUS_IO_ERROR;
    }
    if (!lib_win32_set_console_active_screen_buffer(output)) return LIB_STATUS_IO_ERROR;
    backend->output = output;
    backend->output_ready = LIB_FALSE;
    if (next->cbSize != 0u) {
        /* Cooked owns native history and cursor. Raw restores metadata here;
         * its retained complete frame establishes capacity, cells and cursor
         * after all potentially destructive native geometry operations. */
        lib_status status = console_broker_apply_display(output, next,
            output == backend->cooked_output);
        if (status != LIB_STATUS_OK)
            return status == LIB_STATUS_UNSUPPORTED ? LIB_STATUS_IO_ERROR : status;
    }
    backend->output_ready = LIB_TRUE;
    return LIB_STATUS_OK;
}

void console_broker_backend_lock_output(console_broker_backend *backend)
{
    base_sync_mutex_lock(backend->output_lock);
}

void console_broker_backend_unlock_output(console_broker_backend *backend)
{
    base_sync_mutex_unlock(backend->output_lock);
}

lib_status console_broker_backend_write_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation, const char *text,
    lib_size length)
{
    console_broker_backend *backend = context;
    lib_win32_dword written = 0u;
    lib_i32 count;
    lib_win32_wchar *wide;
    lib_status status;
    if (length > (lib_size)LIB_INT32_MAX) return LIB_STATUS_INVALID_ARGUMENT;
    count = lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, text, (lib_i32)length, LIB_NULL, 0);
    if (count == 0) return LIB_STATUS_INVALID_ARGUMENT;
    if ((lib_size)count > LIB_SIZE_MAX / sizeof(*wide)) return LIB_STATUS_LIMIT_EXCEEDED;
    wide = lib_allocate((lib_size)count * sizeof(*wide));
    if (wide == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
            LIB_WIN32_MB_ERR_INVALID_CHARS, text, (lib_i32)length, wide, count) != count) {
        lib_release(wide);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    console_broker_backend_lock_output(backend);
    status = LIB_STATUS_OK;
    if (console_broker_bound(backend->console, backend->generation, expected_console, expected_generation)) {
        /* A stream write invalidates copied cells, but does not discard the
         * former frame extent that a following frame must clear. */
        backend->previous_columns = backend->previous_rows = 0u;
        status = lib_win32_write_console_w(backend->output, wide, (lib_win32_dword)count,
            &written, LIB_NULL) && written == (lib_win32_dword)count ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
    }
    console_broker_backend_unlock_output(backend);
    lib_release(wide);
    return status;
}

static lib_status console_broker_prepare_surface_locked(console_broker_backend *backend,
    const lib_console_text_frame *frame, lib_win32_coord *cursor)
{
    if (lib_memory_compare(frame->palette, backend->previous_palette,
            sizeof(frame->palette)) != 0) {
        lib_win32_console_screen_buffer_infoex info;
        lib_u32 index;

        lib_memory_set(&info, 0, sizeof(info));
        info.cbSize = sizeof(info);
        if (lib_win32_get_console_screen_buffer_info_ex(backend->output, &info)) {
            /* Applying metadata may discard cells through a temporary shrink,
             * even when the final backing dimensions are restored. */
            backend->previous_columns = backend->previous_rows = 0u;
            for (index = 0u; index < 16u; ++index)
                info.ColorTable[index] = console_broker_colorref_from_rgb(
                    frame->palette[index]);
            lib_status status = console_broker_apply_display(backend->output, &info,
                LIB_FALSE);
            if (status == LIB_STATUS_OK)
                lib_memory_copy(backend->previous_palette, frame->palette,
                    sizeof(frame->palette));
            else if (status != LIB_STATUS_UNSUPPORTED) return status;
        }
        /* Some terminal hosts cannot apply a palette. Do not mark it applied:
         * another frame may retry while text output remains usable. */
    }
    /* Palette application can also change native buffer/viewport geometry.
     * Establish the write surface after that operation, never before it. */
    if (!console_broker_ensure_text_surface(backend, frame->columns, frame->rows, cursor))
        return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

static lib_status console_broker_write_cells_locked(console_broker_backend *backend,
    const lib_console_text_frame *frame)
{
    lib_win32_coord size = { 0, 0 };
    lib_win32_coord position = { 0, 0 };
    lib_win32_small_rect region = { 0, 0, 0, 0 };
    lib_u32 row;

    /* Clear only this frame plus a possible tail written by the prior frame.
     * Host viewport height is not frame content: a 30-row Terminal must not
     * turn every 25-row DOS frame into a 30-row terminal update. */
    if (backend->coverage_rows > frame->rows)
        size.Y = (lib_win32_short)backend->coverage_rows;
    else
        size.Y = (lib_win32_short)frame->rows;
    size.X = (lib_win32_short)(backend->coverage_columns > frame->columns ?
        backend->coverage_columns : frame->columns);
    region.Right = size.X - 1;
    region.Bottom = size.Y - 1;
    lib_size count = (lib_size)size.X * (lib_size)size.Y;
    if (count != backend->cell_count) {
        lib_win32_char_info *cells = lib_allocate(count * sizeof(*cells));
        if (cells == LIB_NULL)
            return LIB_STATUS_NO_MEMORY;
        lib_release(backend->cells);
        backend->cells = cells;
        backend->cell_count = count;
    }
    for (row = 0u; row < (lib_u32)size.Y; ++row) {
        lib_u32 column;
        for (column = 0u; column < (lib_u32)size.X; ++column) {
            lib_size offset = (lib_size)row * (lib_size)size.X + column;
            lib_size source = (lib_size)row * frame->stride + column;
            lib_win32_char_info *cell = &backend->cells[offset];
            if (row < frame->rows && column < frame->columns) {
                cell->Char.UnicodeChar = frame->cells[source].character;
                cell->Attributes = (lib_win32_word)(frame->cells[source].attribute |
                    (frame->cells[source].underline ? LIB_WIN32_COMMON_LVB_UNDERSCORE : 0u));
            } else {
                cell->Char.UnicodeChar = ' ';
                cell->Attributes = 0;
            }
        }
    }
    /* A failed or clipped write may already have changed some cells. The
     * completed-frame cache is invalid, but its former coverage remains
     * part of the next retry's rectangle. */
    backend->previous_columns = backend->previous_rows = 0u;
    backend->coverage_rows = (lib_u16)size.Y;
    backend->coverage_columns = (lib_u16)size.X;
    if (!lib_win32_write_console_output_w(backend->output, backend->cells, size, position,
            &region) || region.Left != 0 || region.Top != 0 ||
            region.Right != size.X - 1 ||
            region.Bottom != size.Y - 1) {
        return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_OK;
}

static lib_status console_broker_write_cursor_locked(console_broker_backend *backend,
    const lib_console_text_frame *frame, lib_win32_coord current)
{
    lib_win32_coord position = { 0, 0 };
    lib_win32_console_cursor_info cursor;
    cursor.dwSize = frame->cursor_bottom >= frame->cursor_top &&
        frame->font_height != 0u ? (lib_win32_dword)((frame->cursor_bottom -
            frame->cursor_top + 1u) * 100u / frame->font_height) : 100u;
    if (cursor.dwSize == 0u || cursor.dwSize > 100u) cursor.dwSize = 100u;
    cursor.bVisible = frame->cursor_visible != 0u && frame->cursor_phase != 0u &&
        frame->cursor_column >= 0 && frame->cursor_row >= 0 &&
        frame->cursor_column < (lib_i32)frame->columns &&
        frame->cursor_row < (lib_i32)frame->rows;
    if (cursor.bVisible) {
        position.X = (lib_win32_short)frame->cursor_column;
        position.Y = (lib_win32_short)frame->cursor_row;
        if ((position.X != current.X || position.Y != current.Y) &&
            !lib_win32_set_console_cursor_position(backend->output, position))
            return LIB_STATUS_IO_ERROR;
    }
    if (!lib_win32_set_console_cursor_info(backend->output, &cursor))
        return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

static lib_status console_broker_write_text_frame_locked(console_broker_backend *backend,
    const lib_console_text_frame *frame)
{
    lib_win32_coord cursor;
    /* Consume before querying geometry so a racing resize requests another pass. */
    if (lib_atomic_i32_exchange_explicit(&backend->redraw_pending, 0, LIB_MEMORY_ORDER_RELAXED))
        backend->previous_columns = backend->previous_rows = 0u;
    lib_status status = console_broker_prepare_surface_locked(backend, frame, &cursor);
    if (status != LIB_STATUS_OK) return status;
    if (!frame->cells_unchanged || backend->previous_columns != frame->columns ||
        backend->previous_rows != frame->rows) {
        status = console_broker_write_cells_locked(backend, frame);
        if (status != LIB_STATUS_OK) return status;
    }
    status = console_broker_write_cursor_locked(backend, frame, cursor);
    if (status != LIB_STATUS_OK) return status;
    /* Reuse refers to a fully successful output, including its cursor. */
    backend->previous_columns = frame->columns;
    backend->previous_rows = frame->rows;
    backend->coverage_rows = frame->rows;
    backend->coverage_columns = frame->columns;
    return LIB_STATUS_OK;
}

lib_status console_broker_backend_write_text_frame_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation,
    const lib_console_text_frame *frame)
{
    console_broker_backend *backend = context;
    lib_status status = LIB_STATUS_INVALID_STATE;

    /* COORD/SMALL_RECT use signed 16-bit coordinates. This is a backend
     * capability boundary, not a public text-frame storage limit. */
    if (frame->columns > LIB_INT16_MAX || frame->rows > LIB_INT16_MAX)
        return LIB_STATUS_UNSUPPORTED;
    console_broker_backend_lock_output(backend);
    if (console_broker_bound(backend->console, backend->generation, expected_console, expected_generation))
        status = console_broker_write_text_frame_locked(backend, frame);
    console_broker_backend_unlock_output(backend);
    return status;
}
