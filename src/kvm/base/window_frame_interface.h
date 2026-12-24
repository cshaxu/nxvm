#ifndef KVM_BASE_WINDOW_FRAME_INTERFACE_H
#define KVM_BASE_WINDOW_FRAME_INTERFACE_H

#include "lib/types/memory_interface.h"
#include "kvm/base/frame_interface.h"
#include "kvm/base/frame_exchange_interface.h"

static inline void kvm_base_window_frame_release(kvm_types_window_frame_storage *storage)
{
    lib_release(storage->data.text); /* Each variant is one owned allocation. */
    *storage = (kvm_types_window_frame_storage){0};
}

static inline lib_bool kvm_base_window_frame_same_spec(const kvm_types_window_frame *a,
    const kvm_types_window_frame *b)
{
    if (a->text && b->text)
        return a->text->text_columns == b->text->text_columns &&
            a->text->text_rows == b->text->text_rows &&
            a->text->stride == b->text->stride;
    return a->graphics && b->graphics &&
        a->graphics->width == b->graphics->width &&
        a->graphics->height == b->graphics->height &&
        a->graphics->stride == b->graphics->stride;
}

static inline void kvm_base_window_frame_retire(void *slot, const void *latest)
{
    kvm_types_window_frame_storage *storage = slot;
    if (latest == LIB_NULL || !kvm_base_window_frame_same_spec(&storage->frame, latest))
        kvm_base_window_frame_release(storage);
}

/* Only call on an unheld writer, initially zero-initialized. Equal
 * specifications reuse their allocation. Invalid arguments leave it unchanged;
 * allocation failure empties the writer, never a held publication. */
static inline lib_status kvm_base_window_frame_prepare_text(
    kvm_types_window_frame_storage *storage, lib_u32 columns, lib_u32 rows, lib_u32 stride, lib_bool with_font)
{
    lib_size bytes, extra = with_font ? sizeof(kvm_types_text_font) : 0;
    kvm_types_text_frame *text;
    if (storage == LIB_NULL || kvm_base_frame_extent(columns, rows, stride,
            sizeof(kvm_types_text_cell), &bytes) != LIB_STATUS_OK ||
        bytes > LIB_SIZE_MAX - sizeof(*text) - extra) return LIB_STATUS_INVALID_ARGUMENT;
    if (storage->frame.text && (storage->frame.text->font != LIB_NULL) == with_font &&
        storage->frame.text->text_columns == columns &&
        storage->frame.text->text_rows == rows && storage->frame.text->stride == stride)
        return LIB_STATUS_OK;
    kvm_base_window_frame_release(storage);
    text = lib_allocate_zero(1u, sizeof(*text) + bytes + extra);
    if (text == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    text->text_columns = columns;
    text->text_rows = rows;
    text->stride = stride;
    text->capacity = bytes / sizeof(kvm_types_text_cell);
    text->cells = (kvm_types_text_cell *)(text + 1);
    if (with_font) text->font = (kvm_types_text_font *)(text->cells + text->capacity);
    storage->data.text = text;
    storage->frame.text = text;
    return LIB_STATUS_OK;
}

static inline lib_status kvm_base_window_frame_prepare_graphics(
    kvm_types_window_frame_storage *storage, lib_u32 width, lib_u32 height, lib_u32 stride)
{
    lib_size bytes;
    kvm_types_window_graphics_frame *image;
    if (storage == LIB_NULL || kvm_base_frame_extent(width, height, stride,
            sizeof(lib_u32), &bytes) != LIB_STATUS_OK ||
        bytes > LIB_SIZE_MAX - sizeof(*image)) return LIB_STATUS_INVALID_ARGUMENT;
    if (storage->frame.graphics && storage->frame.graphics->width == width &&
        storage->frame.graphics->height == height && storage->frame.graphics->stride == stride)
        return LIB_STATUS_OK;
    kvm_base_window_frame_release(storage);
    image = lib_allocate_zero(1u, sizeof(*image) + bytes);
    if (image == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    image->width = width; image->height = height; image->stride = stride;
    image->capacity = bytes / sizeof(lib_u32);
    image->pixels = (lib_u32 *)(image + 1);
    storage->data.graphics = image;
    storage->frame.graphics = image;
    return LIB_STATUS_OK;
}

static inline lib_status kvm_base_window_frame_validate(const kvm_types_window_frame *frame)
{
    lib_status status;
    if (frame == LIB_NULL || (frame->text == LIB_NULL) == (frame->graphics == LIB_NULL)) return LIB_STATUS_INVALID_ARGUMENT;
    if (frame->graphics != LIB_NULL) {
        const kvm_types_window_graphics_frame *image = frame->graphics;
        lib_size bytes;
        lib_u32 bits = 0;
        if (image->pixels == LIB_NULL ||
            kvm_base_frame_extent(image->width, image->height, image->stride,
                sizeof(lib_u32), &bytes) != LIB_STATUS_OK ||
            image->capacity < bytes / sizeof(lib_u32))
            return LIB_STATUS_INVALID_ARGUMENT;
        for (lib_u32 row = 0; row < image->height; ++row) {
            const lib_u32 *pixels = image->pixels + (lib_size)row * image->stride;
            for (lib_u32 column = 0; column < image->width; ++column)
                bits |= pixels[column];
        }
        return (bits & 0xff000000u) ? LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_OK;
    }
    status = kvm_base_text_frame_validate(frame->text);
    if (status != LIB_STATUS_OK) return status;
    return frame->text->font_height > KVM_TYPES_WINDOW_FONT_HEIGHT ?
        LIB_STATUS_UNSUPPORTED : LIB_STATUS_OK;
}

/* Explicit diagnostic/fixture copy only, never presentation transport.
 * Destination owns its backing; source pointers must not survive in it. */
static inline lib_bool kvm_base_window_frame_copy(kvm_types_window_frame_storage *destination,
    const kvm_types_window_frame *source)
{
    if (destination == LIB_NULL || kvm_base_window_frame_validate(source) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (&destination->frame == source) return LIB_TRUE;
    if (source->graphics != LIB_NULL) {
        const kvm_types_window_graphics_frame *image = source->graphics;
        if (kvm_base_window_frame_prepare_graphics(destination, image->width,
                image->height, image->stride) != LIB_STATUS_OK) return LIB_FALSE;
        lib_memory_copy(destination->data.graphics->pixels, image->pixels,
            (lib_size)image->stride * image->height * sizeof(lib_u32));
    } else {
        const kvm_types_text_frame *text = source->text;
        kvm_types_text_cell *cells;
        if (kvm_base_window_frame_prepare_text(destination, text->text_columns,
                text->text_rows, text->stride, text->font != LIB_NULL) != LIB_STATUS_OK) return LIB_FALSE;
        cells = destination->data.text->cells;
        kvm_types_text_font *font = destination->data.text->font;
        *destination->data.text = *text;
        destination->data.text->font = font;
        if (font) *font = *text->font;
        destination->data.text->cells = cells;
        destination->data.text->capacity = (lib_size)text->stride * text->text_rows;
        lib_memory_copy(cells, text->cells, destination->data.text->capacity * sizeof(*cells));
    }
    destination->frame.sequence = source->sequence;
    return LIB_TRUE;
}

/* Producer commit: validate before replacing the last complete publication. */
static inline lib_status kvm_base_window_frame_commit(kvm_base_frame_exchange *frames)
{
    lib_status status;
    if (frames == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = kvm_base_window_frame_validate(kvm_base_frame_exchange_writer(frames));
    if (status == LIB_STATUS_OK) kvm_base_frame_exchange_publish(frames);
    return status;
}

#endif
