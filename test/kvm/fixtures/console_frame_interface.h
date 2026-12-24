#ifndef KVM_FIXTURES_TEST_CONSOLE_FRAME_H
#define KVM_FIXTURES_TEST_CONSOLE_FRAME_H

#include "lib/types/memory_interface.h"
#include "kvm/console/console_interface.h"

static lib_status kvm_fixtures_test_console_frame_copy(kvm_types_text_frame *writer,
    const kvm_types_text_frame *value)
{
    lib_status status;
    if (writer == LIB_NULL || value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = kvm_base_text_frame_validate(value);
    if (status != LIB_STATUS_OK) return status;
    status = kvm_base_console_frame_prepare(writer, value->text_columns,
        value->text_rows, value->stride, value->font != LIB_NULL);
    if (status != LIB_STATUS_OK) return status;
    kvm_types_text_cell *cells = writer->cells;
    lib_size capacity = writer->capacity;
    kvm_types_text_font *font = writer->font;
    *writer = *value;
    writer->font = font;
    writer->cells = cells;
    writer->capacity = capacity;
    if (value->font) *font = *value->font;
    lib_memory_copy(cells, value->cells, capacity * sizeof(*cells));
    return LIB_STATUS_OK;
}

static lib_status kvm_fixtures_test_console_frame(kvm_console *console, kvm_base_frame_exchange *frames,
    const kvm_types_text_frame *value)
{
    if (console == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_status status = kvm_fixtures_test_console_frame_copy(kvm_base_frame_exchange_writer(frames), value);
    if (status != LIB_STATUS_OK) return status;
    status = kvm_base_console_frame_commit(frames);
    return status == LIB_STATUS_OK ? kvm_console_publish_frame(console, frames) : status;
}

#endif
