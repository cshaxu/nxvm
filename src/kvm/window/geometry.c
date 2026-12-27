#include "kvm/window/geometry.h"

/* Ceiling preserves the limiting axis when integer bounds are fitted again. */
static lib_i32 kvm_window_scale_extent(lib_i32 extent, lib_u32 numerator, lib_u32 denominator)
{
    return (lib_i32)(((lib_u64)extent * numerator + denominator - 1u) / denominator);
}

void kvm_window_map_dirty_rect(const lib_window_rect *source, const lib_window_rect *display,
    lib_u32 source_width, lib_u32 source_height, lib_window_rect *out_target)
{
    lib_i32 width;
    lib_i32 height;

    if (source_width == 0u || source_height == 0u) return;
    width = display->right - display->left;
    height = display->bottom - display->top;
    out_target->left = display->left + (lib_i32)((lib_i64)source->left * width / source_width);
    out_target->top = display->top + (lib_i32)((lib_i64)source->top * height / source_height);
    out_target->right = display->left + (lib_i32)(((lib_i64)source->right * width +
        source_width - 1u) / source_width);
    out_target->bottom = display->top + (lib_i32)(((lib_i64)source->bottom * height +
        source_height - 1u) / source_height);
    if (out_target->right <= out_target->left) out_target->right = out_target->left + 1;
    if (out_target->bottom <= out_target->top) out_target->bottom = out_target->top + 1;
}

lib_bool kvm_window_fit_outer_rect(const lib_window_rect *work_area, lib_i32 desired_width,
    lib_i32 desired_height, lib_window_rect *out_fitted)
{
    lib_i32 available_width;
    lib_i32 available_height;
    lib_i32 width;
    lib_i32 height;

    if (!kvm_window_fit_client_size(work_area, 0, 0, desired_width, desired_height,
            &width, &height)) return LIB_FALSE;
    available_width = work_area->right - work_area->left;
    available_height = work_area->bottom - work_area->top;
    out_fitted->left = work_area->left + (available_width - width) / 2;
    out_fitted->top = work_area->top + (available_height - height) / 2;
    out_fitted->right = out_fitted->left + width;
    out_fitted->bottom = out_fitted->top + height;
    return LIB_TRUE;
}

lib_bool kvm_window_fit_client_size(const lib_window_rect *work_area, lib_i32 decoration_width,
    lib_i32 decoration_height, lib_i32 desired_width, lib_i32 desired_height,
    lib_i32 *out_width, lib_i32 *out_height)
{
    lib_i32 available_width;
    lib_i32 available_height;

    if (decoration_width < 0 || decoration_height < 0 || desired_width <= 0 ||
        desired_height <= 0) return LIB_FALSE;
    available_width = (work_area->right - work_area->left) - decoration_width;
    available_height = (work_area->bottom - work_area->top) - decoration_height;
    if (available_width <= 0 || available_height <= 0) return LIB_FALSE;
    if (desired_width <= available_width && desired_height <= available_height) {
        *out_width = desired_width;
        *out_height = desired_height;
        return LIB_TRUE;
    }
    return kvm_window_fit_aspect_size(available_width, available_height,
        (lib_u32)desired_width, (lib_u32)desired_height, out_width,
        out_height);
}

lib_bool kvm_window_fit_aspect_size(lib_i32 available_width, lib_i32 available_height,
    lib_u32 source_width, lib_u32 source_height, lib_i32 *out_width,
    lib_i32 *out_height)
{
    if (available_width <= 0 || available_height <= 0 || source_width == 0u ||
        source_height == 0u)
        return LIB_FALSE;
    if ((lib_u64)available_width * source_height <=
        (lib_u64)available_height * source_width) {
        *out_width = available_width;
        *out_height = kvm_window_scale_extent(available_width, source_height, source_width);
    } else {
        *out_height = available_height;
        *out_width = kvm_window_scale_extent(available_height, source_width, source_height);
    }
    return LIB_TRUE;
}

lib_u32 kvm_window_cursor_rects(const kvm_types_window_frame *frame, const lib_window_rect *display,
    lib_window_rect out_cursors[2])
{
    lib_i32 width, height, cell_top, cell_bottom;
    lib_u32 font_height, count, written = 0u;
    kvm_types_text_cursor_span spans[2];
    if (frame == LIB_NULL || frame->text == LIB_NULL || frame->graphics)
        return 0u;
    count = kvm_base_text_cursor_shape(frame->text, &font_height, spans);
    if (!count) return 0u;
    width = display->right - display->left;
    height = display->bottom - display->top;
    if (width <= 0 || height <= 0) return 0u;
    cell_top = (lib_i32)((lib_i64)frame->text->cursor_row*height/frame->text->text_rows);
    cell_bottom = (lib_i32)(((lib_i64)frame->text->cursor_row+1)*height/frame->text->text_rows);
    for (lib_u32 i = 0u; i < count; ++i) {
        lib_window_rect *cursor = &out_cursors[written];
        lib_u32 top = spans[i].start, bottom = top + spans[i].height;
        cursor->left = display->left+(lib_i32)((lib_i64)frame->text->cursor_column*width/frame->text->text_columns);
        cursor->right = display->left+(lib_i32)(((lib_i64)frame->text->cursor_column+1)*width/frame->text->text_columns);
        cursor->top = display->top+cell_top+(lib_i32)(
            (lib_i64)(cell_bottom-cell_top)*top/font_height);
        cursor->bottom = display->top+cell_top+(lib_i32)(
            ((lib_i64)(cell_bottom-cell_top)*bottom+font_height-1u)/font_height);
        if (cursor->right <= cursor->left || cursor->bottom <= cursor->top) continue;
        /* Scaling can join disjoint scanlines. Invert each output pixel once. */
        if (written && cursor->top <= out_cursors[0].bottom) out_cursors[0].bottom = cursor->bottom;
        else ++written;
    }
    return written;
}

lib_bool kvm_window_cursor_rect(const kvm_types_window_frame *frame, const lib_window_rect *display,
    lib_window_rect *out_cursor)
{
    lib_window_rect spans[2];
    lib_u32 count = kvm_window_cursor_rects(frame, display, spans);
    if (!count) return LIB_FALSE;
    *out_cursor = spans[0];
    out_cursor->bottom = spans[count - 1u].bottom;
    return LIB_TRUE;
}

void kvm_window_constrain_sizing(lib_window_rect *outer, lib_window_edge edge,
    lib_i32 frame_width, lib_i32 frame_height, lib_u32 source_width, lib_u32 source_height)
{
    lib_i32 client_width, client_height, target_width, target_height;
    if (!source_width || !source_height ||
        frame_width < 0 || frame_height < 0) return;
    target_width = outer->right - outer->left;
    target_height = outer->bottom - outer->top;
    client_width = target_width - frame_width;
    client_height = target_height - frame_height;
    if (client_width <= 0 || client_height <= 0) return;
    /* Corners follow the larger scale. A single edge fixes its own axis. */
    lib_bool use_width = edge == LIB_WINDOW_EDGE_LEFT || edge == LIB_WINDOW_EDGE_RIGHT ||
        (edge != LIB_WINDOW_EDGE_TOP && edge != LIB_WINDOW_EDGE_BOTTOM &&
         (lib_u64)client_width * source_height >= (lib_u64)client_height * source_width);
    if (use_width) {
        client_height = kvm_window_scale_extent(client_width, source_height, source_width);
    } else {
        client_width = kvm_window_scale_extent(client_height, source_width, source_height);
    }
    target_width = client_width + frame_width;
    target_height = client_height + frame_height;
    if (edge == LIB_WINDOW_EDGE_LEFT || edge == LIB_WINDOW_EDGE_TOPLEFT || edge == LIB_WINDOW_EDGE_BOTTOMLEFT)
        outer->left = outer->right - target_width;
    else
        outer->right = outer->left + target_width;
    if (edge == LIB_WINDOW_EDGE_TOP || edge == LIB_WINDOW_EDGE_TOPLEFT || edge == LIB_WINDOW_EDGE_TOPRIGHT)
        outer->top = outer->bottom - target_height;
    else
        outer->bottom = outer->top + target_height;
}
