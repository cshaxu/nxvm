#ifndef KVM_CONSOLE_FRAME_INTERFACE_H
#define KVM_CONSOLE_FRAME_INTERFACE_H

#include "lib/types/memory_interface.h"
#include "kvm/base/frame_interface.h"
#include "kvm/base/frame_exchange_interface.h"

static inline void kvm_console_frame_release(kvm_text_frame *frame)
{
    lib_release(frame->cells);
    *frame = (kvm_text_frame){0};
}

static inline void kvm_console_frame_retire(void *slot, const void *latest)
{
    kvm_text_frame *frame = slot;
    const kvm_text_frame *current = latest;
    if (current == LIB_NULL || frame->text_columns != current->text_columns ||
        frame->text_rows != current->text_rows || frame->stride != current->stride)
        kvm_console_frame_release(frame);
}

/* Unheld writer only, initially zero-initialized. Equal specifications reuse
 * storage; allocation failure empties only this writer. */
static inline lib_status kvm_console_frame_prepare(kvm_text_frame *frame,
    lib_u32 columns, lib_u32 rows, lib_u32 stride, lib_bool with_font)
{
    lib_size bytes, extra = with_font ? sizeof(kvm_text_font) : 0;
    if (frame == LIB_NULL || kvm_frame_extent(columns, rows, stride,
            sizeof(kvm_text_cell), &bytes) != LIB_STATUS_OK ||
        bytes > LIB_SIZE_MAX - extra) return LIB_STATUS_INVALID_ARGUMENT;
    if ((frame->font != LIB_NULL) == with_font && frame->text_columns == columns &&
        frame->text_rows == rows && frame->stride == stride) return LIB_STATUS_OK;
    kvm_console_frame_release(frame);
    frame->cells = lib_allocate_zero(1u, bytes + extra);
    if (frame->cells == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    frame->text_columns = columns; frame->text_rows = rows;
    frame->stride = stride;
    frame->capacity = bytes / sizeof(kvm_text_cell);
    if (with_font) frame->font = (kvm_text_font *)(frame->cells + frame->capacity);
    return LIB_STATUS_OK;
}

static inline lib_status kvm_console_frame_commit(kvm_frame_exchange *frames)
{
    lib_status status;
    if (frames == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = kvm_text_frame_validate(kvm_frame_exchange_writer(frames));
    if (status == LIB_STATUS_OK) kvm_frame_exchange_publish(frames);
    return status;
}

#endif
