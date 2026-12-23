#include "kvm/window/worker.h"

lib_bool kvm_window_constrains_sizing(const kvm_window_state *state)
{
    return !kvm_window_adaptive(state->component, state->mode);
}

static void remember_scale(kvm_window_state *state, lib_bool initial)
{
    kvm_window_metrics m = kvm_window_platform_metrics(state);
    if (m.client_width <= 0 || m.client_height <= 0 || !m.width) return;
    /* A native minimum is not an initial user-selected enlargement. */
    lib_u32 pixels = (lib_u32)m.client_width;
    state->scale_pixels = initial && pixels > m.width ? m.width : pixels;
    state->scale_source = m.width;
}

void kvm_window_end_move(kvm_window_state *state, lib_bool sizing)
{
    if (kvm_window_constrains_sizing(state)) {
        if (sizing) remember_scale(state, LIB_FALSE);
        return;
    }
    if (sizing) (void)kvm_window_platform_damage(state, LIB_NULL);
    kvm_window_report_viewport(state);
}

lib_status kvm_window_enforce_aspect(kvm_window_state *state, lib_u32 width,
    lib_u32 height, kvm_window_snap previous)
{
    kvm_window_rect client;
    lib_i32 dw, dh, w, h;
    if (!kvm_window_platform_bounds(state, &client, &dw, &dh))
        return LIB_STATUS_IO_ERROR;
    lib_i32 cw = client.right - client.left, ch = client.bottom - client.top;
    if (cw <= 0 || ch <= 0) return LIB_STATUS_OK;
    /* A native snap fits both axes. Side restore keeps height, other restores
       and ordinary user sizing keep width, without a desktop cap. */
    lib_bool restore = state->layout.snap == KVM_WINDOW_SNAP_NONE;
    lib_bool keep_height = restore && previous == KVM_WINDOW_SNAP_SIDE;
    lib_bool keep_width = restore && !keep_height;
    if (cw > LIB_INT32_MAX - dw || ch > LIB_INT32_MAX - dh ||
        !kvm_window_fit_aspect_size(keep_height ? LIB_INT32_MAX - dw : cw,
            keep_width ? LIB_INT32_MAX - dh : ch, width, height, &w, &h) ||
        (keep_width && w != cw) || (keep_height && h != ch)) return LIB_STATUS_IO_ERROR;
    if (w == cw && h == ch) return LIB_STATUS_OK;
    return kvm_window_platform_place(state, w + dw, h + dh, LIB_NULL);
}

void kvm_window_size_changed(kvm_window_state *state)
{
    if (!kvm_window_constrains_sizing(state)) {
        kvm_window_report_viewport(state);
        return;
    }
    kvm_window_layout *layout = &state->layout;
    kvm_window_metrics m = kvm_window_platform_metrics(state);
    kvm_window_snap previous = layout->snap;
    if (layout->correcting_aspect || !m.width || !m.height ||
        !kvm_window_platform_snap(state, &layout->snap)) return;
    /* Nested notifications must not consume the pending restore. */
    layout->correcting_aspect = LIB_TRUE;
    lib_status status = kvm_window_enforce_aspect(state, m.width, m.height, previous);
    layout->correcting_aspect = LIB_FALSE;
    if (status != LIB_STATUS_OK) kvm_component_fail(&state->component->base, status);
    if (previous != KVM_WINDOW_SNAP_NONE && layout->snap == KVM_WINDOW_SNAP_NONE)
        remember_scale(state, LIB_FALSE);
}

static lib_bool scaled_size(lib_u32 *width, lib_u32 *height, lib_u32 pixels, lib_u32 source)
{
    lib_u64 w = ((lib_u64)*width * pixels + source / 2u) / source;
    lib_u64 h = ((lib_u64)*height * pixels + source / 2u) / source;
    if (w > LIB_INT32_MAX || h > LIB_INT32_MAX) return LIB_FALSE;
    *width = w ? (lib_u32)w : 1u;
    *height = h ? (lib_u32)h : 1u;
    return LIB_TRUE;
}

void kvm_window_resize_client(kvm_window_state *state, lib_bool automatic)
{
    kvm_window_layout *layout = &state->layout;
    kvm_window_metrics m = kvm_window_platform_metrics(state);
    if (!kvm_window_constrains_sizing(state) || !m.width || !m.height ||
        (layout->client_surface_width == m.width && layout->client_surface_height == m.height)) return;
    lib_u32 width = m.width, height = m.height;
    lib_bool initial = !state->scale_source;
    if (automatic && !initial) {
        /* Use the snapped region without changing the saved user scale. */
        lib_bool snapped = layout->snap != KVM_WINDOW_SNAP_NONE && m.client_width > 0 &&
            layout->client_surface_width != 0u;
        if (!scaled_size(&width, &height, snapped ? (lib_u32)m.client_width : state->scale_pixels,
                snapped ? layout->client_surface_width : state->scale_source)) {
            kvm_component_fail(&state->component->base, LIB_STATUS_UNSUPPORTED);
            return;
        }
    }
    lib_i32 dw, dh, w = (lib_i32)width, h = (lib_i32)height;
    if (!kvm_window_platform_border(state, w, h, &dw, &dh)) {
        kvm_component_fail(&state->component->base, LIB_STATUS_IO_ERROR);
        return;
    }
    kvm_window_rect work;
    if (initial && automatic && kvm_window_platform_work_area(state, &work))
        (void)kvm_window_fit_client_size(&work, dw, dh, w, h, &w, &h);
    layout->correcting_aspect = LIB_TRUE;
    lib_status status = kvm_window_platform_place(state, w + dw, h + dh, LIB_NULL);
    layout->correcting_aspect = LIB_FALSE;
    if (status != LIB_STATUS_OK) {
        kvm_component_fail(&state->component->base, status);
        return;
    }
    layout->client_surface_width = m.width;
    layout->client_surface_height = m.height;
    if (initial || !automatic) {
        kvm_window_platform_measure(state);
        remember_scale(state, initial && automatic);
    }
}

static lib_status maximize(kvm_window_state *state, kvm_window_metrics m)
{
    kvm_window_rect work;
    lib_i32 dw, dh, w, h;
    if (!kvm_window_platform_bounds(state, LIB_NULL, &dw, &dh) ||
        !kvm_window_platform_work_area(state, &work) ||
        !kvm_window_fit_aspect_size(work.right - work.left - dw, work.bottom - work.top - dh,
            m.width, m.height, &w, &h)) return LIB_STATUS_IO_ERROR;
    work.left += (work.right - work.left - w - dw) / 2;
    work.top += (work.bottom - work.top - h - dh) / 2;
    return kvm_window_platform_place(state, w + dw, h + dh, &work);
}

lib_bool kvm_window_zoom(kvm_window_state *state, lib_bool natural)
{
    if (!kvm_window_constrains_sizing(state)) return LIB_FALSE;
    kvm_window_metrics m = kvm_window_platform_metrics(state);
    if (!natural && (!m.width || !m.height)) return LIB_TRUE;
    kvm_window_layout *layout = &state->layout;
    layout->snap = KVM_WINDOW_SNAP_NONE;
    layout->correcting_aspect = LIB_TRUE;
    kvm_window_platform_restore(state);
    lib_status status = natural ? LIB_STATUS_OK : maximize(state, m);
    layout->correcting_aspect = LIB_FALSE;
    if (natural) {
        layout->client_surface_width = layout->client_surface_height = 0u;
        kvm_window_resize_client(state, LIB_FALSE);
    } else {
        kvm_window_platform_measure(state);
        if (status == LIB_STATUS_OK) remember_scale(state, LIB_FALSE);
        else kvm_component_fail(&state->component->base, status);
    }
    return LIB_TRUE;
}
