#include "../../lib/window/desktop_interface.h"
#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"
#include "kvm/window/window_interface.h"
#include "../../kvm/fixtures/window_frame_interface.h"

static lib_base_sync_event *shared_integration_test_acknowledged;
static lib_u32 shared_integration_test_retire_count;
/* Worker writes the counters. Only an explicit ACK transfers a snapshot. */
static lib_u32 shared_integration_test_viewport_count, shared_integration_test_reports;
static lib_u64 shared_integration_test_viewport_source;

static lib_bool shared_integration_test_input(void *p, const kvm_types_input_event *e)
{
    (void)p;
    if (e->type == KVM_TYPES_EVENT_WINDOW_VIEWPORT_CHANGED) ++shared_integration_test_viewport_count;
    if (e->type == KVM_TYPES_EVENT_ACK) {
        shared_integration_test_reports = shared_integration_test_viewport_count;
        shared_integration_test_viewport_source = e->origin.identity;
        return lib_base_sync_event_signal(shared_integration_test_acknowledged) == LIB_STATUS_OK;
    }
    if (e->type == KVM_TYPES_EVENT_SOURCE_RETIRED) {
        ++shared_integration_test_retire_count;
    }
    return LIB_TRUE;
}
static void shared_integration_test_failed(void *p, lib_u64 id, lib_status s)
{ (void)p; (void)id; (void)s; lib_test_assert(!"unexpected component failure"); }
static void shared_integration_test_sync_window(kvm_window *window)
{
    lib_test_assert(kvm_window_request_ack(window) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(shared_integration_test_acknowledged, 3000) == LIB_BASE_SYNC_WAIT_SIGNALED);
}

static void shared_integration_test_check_viewport(void)
{
    kvm_base_component_delivery callbacks = {.input_sink=shared_integration_test_input, .failure_sink=shared_integration_test_failed};
    kvm_window_options options = { .content_policy=KVM_TYPES_WINDOW_CONTENT_ADAPTIVE };
    kvm_window *window = LIB_NULL;
    kvm_base_frame_exchange *frames = LIB_NULL;
    kvm_types_window_frame_storage frame = {0};
    lib_window_rect outer, client, restored;
    kvm_types_window_viewport view;
    lib_test_assert(kvm_window_create(&options, &callbacks, "adaptive", LIB_TRUE, &window) == LIB_STATUS_OK);
    lib_window_test_desktop_locate();
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(frame), kvm_base_window_frame_retire,
        &frames) == LIB_STATUS_OK);
    lib_window_test_desktop_resize(640, 400);
    shared_integration_test_sync_window(window);
    lib_test_assert(shared_integration_test_reports == 0u);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE) == LIB_STATUS_OK);
    shared_integration_test_sync_window(window);
    lib_test_assert(shared_integration_test_reports == 1u);
    lib_test_assert(!kvm_window_take_viewport(window, shared_integration_test_viewport_source + 1u, &view));
    lib_window_test_desktop_drag(LIB_TRUE);
    /* Drag defers new reports without revoking the settled one. */
    lib_test_assert(kvm_window_take_viewport(window, shared_integration_test_viewport_source, &view));
    lib_test_assert(view.width == 640 && view.height == 400 && view.revision == 1u);
    lib_test_assert(!kvm_window_take_viewport(window, shared_integration_test_viewport_source, &view));

    for (lib_i32 i = 1; i <= 23; ++i)
        lib_window_test_desktop_resize(640 + i, 471);
    shared_integration_test_sync_window(window);
    lib_test_assert(shared_integration_test_reports == 1u);
    lib_window_test_desktop_drag(LIB_FALSE);
    shared_integration_test_sync_window(window);
    lib_test_assert(shared_integration_test_reports == 2u && kvm_window_take_viewport(window, shared_integration_test_viewport_source, &view));
    lib_test_assert(view.width == 663 && view.height == 471 && view.revision == 2u);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame, 800, 600, 800) == LIB_STATUS_OK);
    lib_test_assert(kvm_fixtures_test_window_frame(window, frames, &frame.frame) == LIB_STATUS_OK);
    shared_integration_test_sync_window(window);
    client = lib_window_test_desktop_rect(LIB_TRUE);
    lib_test_assert(client.right == 663 && client.bottom == 471 && shared_integration_test_reports == 2u);

    /* Two settled changes before the owner reads the first notification. */
    outer = lib_window_test_desktop_rect(LIB_FALSE);
    lib_window_test_desktop_zoom();
    lib_test_assert(lib_window_test_desktop_zoomed());
    lib_window_test_desktop_zoom();
    shared_integration_test_sync_window(window);
    lib_test_assert(!lib_window_test_desktop_zoomed());
    restored = lib_window_test_desktop_rect(LIB_FALSE);
    lib_test_assert(restored.left == outer.left && restored.top == outer.top &&
        restored.right == outer.right && restored.bottom == outer.bottom);
    lib_test_assert(shared_integration_test_reports == 3u && kvm_window_take_viewport(window, shared_integration_test_viewport_source, &view));
    lib_test_assert(view.width == 663 && view.height == 471 && view.revision >= 4u);

    lib_window_test_desktop_maximize();
    lib_test_assert(lib_window_test_desktop_zoomed());
    lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE) == LIB_STATUS_OK);
    shared_integration_test_sync_window(window);
    lib_test_assert(shared_integration_test_reports == 4u && !kvm_window_take_viewport(window, shared_integration_test_viewport_source, &view));
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE) == LIB_STATUS_OK);
    shared_integration_test_sync_window(window);
    lib_test_assert(shared_integration_test_reports == 5u && kvm_window_take_viewport(window, shared_integration_test_viewport_source, &view));
    client = lib_window_test_desktop_rect(LIB_TRUE);
    lib_test_assert(view.width == (lib_u32)client.right && view.height == (lib_u32)client.bottom);
    kvm_base_window_frame_release(&frame);
    lib_test_assert(kvm_window_destroy(window) == LIB_STATUS_OK);
    kvm_base_frame_exchange_destroy(frames);
}

static void shared_integration_test_check_frame_scale(void)
{
    kvm_window *window=LIB_NULL;
    kvm_base_component_delivery callbacks = {.input_sink=shared_integration_test_input,.failure_sink=shared_integration_test_failed};
    kvm_window_options options = {0};
    kvm_base_frame_exchange *frames=LIB_NULL;
    kvm_types_window_frame_storage frame={0};
    lib_window_rect client;
    lib_u32 width=lib_window_test_desktop_screen(LIB_TRUE)+200u;
    lib_u32 height=lib_window_test_desktop_screen(LIB_FALSE)+200u;
    lib_test_assert(kvm_window_create(&options, &callbacks, "oversized-scale", LIB_FALSE, &window)==LIB_STATUS_OK);
    lib_window_test_desktop_locate();
    lib_window_test_desktop_observe();
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(frame), kvm_base_window_frame_retire,
        &frames)==LIB_STATUS_OK);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame,width,height,width)==LIB_STATUS_OK);
    lib_test_assert(kvm_fixtures_test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
    lib_window_test_desktop_wake();
    lib_window_test_desktop_zoom();
    client = lib_window_test_desktop_rect(LIB_TRUE);
    lib_test_assert(client.right==(lib_i32)width && client.bottom==(lib_i32)height);
    for(lib_u32 i=0;i<6u;++i) {
        if(i%2u) lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame,width,height,width)==LIB_STATUS_OK);
        else {
            lib_test_assert(kvm_base_window_frame_prepare_text(&frame,80u,25u,80u, LIB_TRUE)==LIB_STATUS_OK);
            frame.data.text->font_height=16u;
        }
        lib_test_assert(kvm_fixtures_test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
        lib_window_test_desktop_wake();
        client = lib_window_test_desktop_rect(LIB_TRUE);
        lib_test_assert(client.right==(i%2u ? (lib_i32)width : 640) &&
            client.bottom==(i%2u ? (lib_i32)height : 400));
    }
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame,640u,400u,640u)==LIB_STATUS_OK);
    lib_test_assert(kvm_fixtures_test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
    lib_window_test_desktop_wake();
    lib_window_test_desktop_edges();
    lib_window_test_desktop_maximize();
    lib_window_test_desktop_check_work_area();
    lib_window_test_desktop_zoom();
    client = lib_window_test_desktop_rect(LIB_TRUE);
    lib_test_assert(client.right==640 && client.bottom==400);
    shared_integration_test_sync_window(window);
    lib_test_assert(shared_integration_test_reports == 0u);
    kvm_base_window_frame_release(&frame);
    /* The Window borrows the exchange until destroy. */
    lib_test_assert(kvm_window_destroy(window)==LIB_STATUS_OK);
    kvm_base_frame_exchange_destroy(frames);
}
int main(void)
{
    lib_window_test_desktop_watch();
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &shared_integration_test_acknowledged) == LIB_STATUS_OK);
    shared_integration_test_check_frame_scale();
    shared_integration_test_check_viewport();
    for (lib_u32 i = 0; i < 3u; ++i) {
        kvm_window *w = LIB_NULL;
        kvm_window_options o = { 0 };
        kvm_base_component_delivery callbacks = {0};
        shared_integration_test_retire_count = 0;
        callbacks.input_sink = shared_integration_test_input; callbacks.failure_sink = shared_integration_test_failed;
        lib_test_assert(kvm_window_create(&o, &callbacks, "modal-before", LIB_FALSE, &w) == LIB_STATUS_OK);
        lib_window_test_desktop_enter_modal(i);
        /* The host may leave a synthetic move/size/menu loop immediately when
         * no physical input follows.  Entering the loop is the contract; a
         * cursor-timer delay is not.  Control delivery remains valid through
         * either the native loop or the ordinary queue that follows it. */
        lib_test_assert(kvm_window_set_frozen(w, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(kvm_window_set_title(w, "modal-after") == LIB_STATUS_OK);
        shared_integration_test_sync_window(w);
        lib_window_test_desktop_check_title("modal-after");
        /* Closure must unwind the nested loop without an external cancel/Enter. */
        lib_test_assert(kvm_window_destroy(w)==LIB_STATUS_OK);
        lib_window_test_desktop_check_exit();
        lib_test_assert(shared_integration_test_retire_count == 1 && !lib_window_test_desktop_alive());
    }
    lib_base_sync_event_destroy(shared_integration_test_acknowledged);
    lib_window_test_desktop_unwatch();
    return 0;
}
