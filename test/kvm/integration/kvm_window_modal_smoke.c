#include "../../lib/window/desktop_interface.h"
#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"
#include "kvm/window/window_interface.h"
#include "../fixtures/window_frame_interface.h"

static base_sync_event *acknowledged;
static lib_u32 retire_count;
/* Worker writes the counters. Only an explicit ACK transfers a snapshot. */
static lib_u32 viewport_count, reports;
static lib_u64 viewport_source;

static lib_bool input(void *p, const kvm_input_event *e)
{
    (void)p;
    if (e->type == KVM_EVENT_WINDOW_VIEWPORT_CHANGED) ++viewport_count;
    if (e->type == KVM_EVENT_ACK) {
        reports = viewport_count;
        viewport_source = e->origin.identity;
        return base_sync_event_signal(acknowledged) == LIB_STATUS_OK;
    }
    if (e->type == KVM_EVENT_SOURCE_RETIRED) {
        ++retire_count;
    }
    return LIB_TRUE;
}
static void failed(void *p, lib_u64 id, lib_status s)
{ (void)p; (void)id; (void)s; lib_test_assert(!"unexpected component failure"); }
static void sync_window(kvm_window *window)
{
    lib_test_assert(kvm_window_request_ack(window) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(acknowledged, 3000) == BASE_SYNC_WAIT_SIGNALED);
}

static void check_viewport(void)
{
    kvm_component_delivery callbacks = {.input_sink=input, .failure_sink=failed};
    kvm_window_options options = { .content_policy=KVM_WINDOW_CONTENT_ADAPTIVE };
    kvm_window *window = LIB_NULL;
    kvm_frame_exchange *frames = LIB_NULL;
    kvm_window_frame_storage frame = {0};
    lib_window_rect outer, client, restored;
    kvm_window_viewport view;
    lib_test_assert(kvm_window_create(&options, &callbacks, "adaptive", LIB_TRUE, &window) == LIB_STATUS_OK);
    lib_test_window_locate();
    lib_test_assert(kvm_frame_exchange_create(sizeof(frame), kvm_window_frame_retire,
        &frames) == LIB_STATUS_OK);
    lib_test_window_resize(640, 400);
    sync_window(window);
    lib_test_assert(reports == 0u);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE) == LIB_STATUS_OK);
    sync_window(window);
    lib_test_assert(reports == 1u);
    lib_test_assert(!kvm_window_take_viewport(window, viewport_source + 1u, &view));
    lib_test_window_drag(LIB_TRUE);
    /* Drag defers new reports without revoking the settled one. */
    lib_test_assert(kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(view.width == 640 && view.height == 400 && view.revision == 1u);
    lib_test_assert(!kvm_window_take_viewport(window, viewport_source, &view));

    for (lib_i32 i = 1; i <= 23; ++i)
        lib_test_window_resize(640 + i, 471);
    sync_window(window);
    lib_test_assert(reports == 1u);
    lib_test_window_drag(LIB_FALSE);
    sync_window(window);
    lib_test_assert(reports == 2u && kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(view.width == 663 && view.height == 471 && view.revision == 2u);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 800, 600, 800) == LIB_STATUS_OK);
    lib_test_assert(test_window_frame(window, frames, &frame.frame) == LIB_STATUS_OK);
    sync_window(window);
    client = lib_test_window_rect(LIB_TRUE);
    lib_test_assert(client.right == 663 && client.bottom == 471 && reports == 2u);

    /* Two settled changes before the owner reads the first notification. */
    outer = lib_test_window_rect(LIB_FALSE);
    lib_test_window_zoom();
    lib_test_assert(lib_test_window_zoomed());
    lib_test_window_zoom();
    sync_window(window);
    lib_test_assert(!lib_test_window_zoomed());
    restored = lib_test_window_rect(LIB_FALSE);
    lib_test_assert(restored.left == outer.left && restored.top == outer.top &&
        restored.right == outer.right && restored.bottom == outer.bottom);
    lib_test_assert(reports == 3u && kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(view.width == 663 && view.height == 471 && view.revision >= 4u);

    lib_test_window_maximize();
    lib_test_assert(lib_test_window_zoomed());
    lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE) == LIB_STATUS_OK);
    sync_window(window);
    lib_test_assert(reports == 4u && !kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE) == LIB_STATUS_OK);
    sync_window(window);
    lib_test_assert(reports == 5u && kvm_window_take_viewport(window, viewport_source, &view));
    client = lib_test_window_rect(LIB_TRUE);
    lib_test_assert(view.width == (lib_u32)client.right && view.height == (lib_u32)client.bottom);
    kvm_window_frame_release(&frame);
    lib_test_assert(kvm_window_destroy(window) == LIB_STATUS_OK);
    kvm_frame_exchange_destroy(frames);
}

static void check_frame_scale(void)
{
    kvm_window *window=LIB_NULL;
    kvm_component_delivery callbacks = {.input_sink=input,.failure_sink=failed};
    kvm_window_options options = {0};
    kvm_frame_exchange *frames=LIB_NULL;
    kvm_window_frame_storage frame={0};
    lib_window_rect client;
    lib_u32 width=lib_test_window_screen(LIB_TRUE)+200u;
    lib_u32 height=lib_test_window_screen(LIB_FALSE)+200u;
    lib_test_assert(kvm_window_create(&options, &callbacks, "oversized-scale", LIB_FALSE, &window)==LIB_STATUS_OK);
    lib_test_window_locate();
    lib_test_window_observe();
    lib_test_assert(kvm_frame_exchange_create(sizeof(frame), kvm_window_frame_retire,
        &frames)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame,width,height,width)==LIB_STATUS_OK);
    lib_test_assert(test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
    lib_test_window_wake();
    lib_test_window_zoom();
    client = lib_test_window_rect(LIB_TRUE);
    lib_test_assert(client.right==(lib_i32)width && client.bottom==(lib_i32)height);
    for(lib_u32 i=0;i<6u;++i) {
        if(i%2u) lib_test_assert(kvm_window_frame_prepare_graphics(&frame,width,height,width)==LIB_STATUS_OK);
        else {
            lib_test_assert(kvm_window_frame_prepare_text(&frame,80u,25u,80u, LIB_TRUE)==LIB_STATUS_OK);
            frame.data.text->font_height=16u;
        }
        lib_test_assert(test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
        lib_test_window_wake();
        client = lib_test_window_rect(LIB_TRUE);
        lib_test_assert(client.right==(i%2u ? (lib_i32)width : 640) &&
            client.bottom==(i%2u ? (lib_i32)height : 400));
    }
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame,640u,400u,640u)==LIB_STATUS_OK);
    lib_test_assert(test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
    lib_test_window_wake();
    lib_test_window_edges();
    lib_test_window_maximize();
    lib_test_window_check_work_area();
    lib_test_window_zoom();
    client = lib_test_window_rect(LIB_TRUE);
    lib_test_assert(client.right==640 && client.bottom==400);
    sync_window(window);
    lib_test_assert(reports == 0u);
    kvm_window_frame_release(&frame);
    /* The Window borrows the exchange until destroy. */
    lib_test_assert(kvm_window_destroy(window)==LIB_STATUS_OK);
    kvm_frame_exchange_destroy(frames);
}
int main(void)
{
    lib_test_window_watch();
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &acknowledged) == LIB_STATUS_OK);
    check_frame_scale();
    check_viewport();
    for (lib_u32 i = 0; i < 3u; ++i) {
        kvm_window *w = LIB_NULL;
        kvm_window_options o = { 0 };
        kvm_component_delivery callbacks = {0};
        retire_count = 0;
        callbacks.input_sink = input; callbacks.failure_sink = failed;
        lib_test_assert(kvm_window_create(&o, &callbacks, "modal-before", LIB_FALSE, &w) == LIB_STATUS_OK);
        lib_test_window_enter_modal(i);
        /* The host may leave a synthetic move/size/menu loop immediately when
         * no physical input follows.  Entering the loop is the contract; a
         * cursor-timer delay is not.  Control delivery remains valid through
         * either the native loop or the ordinary queue that follows it. */
        lib_test_assert(kvm_window_set_frozen(w, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(kvm_window_set_title(w, "modal-after") == LIB_STATUS_OK);
        sync_window(w);
        lib_test_window_check_title("modal-after");
        /* Closure must unwind the nested loop without an external cancel/Enter. */
        lib_test_assert(kvm_window_destroy(w)==LIB_STATUS_OK);
        lib_test_window_check_exit();
        lib_test_assert(retire_count == 1 && !lib_test_window_alive());
    }
    base_sync_event_destroy(acknowledged);
    lib_test_window_unwatch();
    return 0;
}
