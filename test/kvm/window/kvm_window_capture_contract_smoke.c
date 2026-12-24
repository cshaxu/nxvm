#include "../fixtures/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/window/presentation.h"
#include "../../lib/window/capture_interface.h"

static kvm_base_frame_exchange *kvm_window_test_frames;
static lib_u32 kvm_window_test_events, kvm_window_test_input_resets;
static lib_bool kvm_window_test_reject_input;

static void kvm_window_test_attach(kvm_window_state *state)
{ state->window = lib_window_test_probe_attach(&kvm_window_events, state); }

static void kvm_window_test_resize_frame(kvm_window_state *c,
    lib_u32 width, lib_u32 height)
{
    lib_window_test_probe_frame(width, height);
    kvm_window_resize_client(c,LIB_TRUE);
}

static void kvm_window_test_check_frame_scale(kvm_window_state *c)
{
    kvm_window_test_resize_frame(c,1280,960);
    lib_test_assert(lib_window_test_host.sized.right==600 && lib_window_test_host.sized.bottom==477);
    lib_window_test_probe_limits();
    lib_window_rect outer = {0,0,1616,1239};
    (void)lib_window_test_probe_size(LIB_WINDOW_EDGE_BOTTOMRIGHT, &outer);
    lib_test_assert(outer.right==1616 && outer.bottom==1239);
    lib_window_test_probe_zoom();
    lib_test_assert(lib_window_test_host.sized.right==1296 && lib_window_test_host.sized.bottom==999);
    /* Frame changes preserve natural scale, including a different aspect. */
    kvm_window_test_resize_frame(c,640,400);
    lib_test_assert(lib_window_test_host.client.right==640 && lib_window_test_host.client.bottom==400);
    kvm_window_test_resize_frame(c,1280,960);
    lib_test_assert(lib_window_test_host.client.right==1280 && lib_window_test_host.client.bottom==960);
    lib_window_test_probe_maximize();
    lib_test_assert(lib_window_test_host.sized.right==600 && lib_window_test_host.sized.bottom==477);
    lib_u32 scale_pixels=c->scale_pixels, scale_source=c->scale_source;
    for (lib_u32 i=0;i<10u;++i) {
        kvm_window_test_resize_frame(c,640,400);
        lib_test_assert(lib_window_test_host.client.right==292 && lib_window_test_host.client.bottom==183);
        kvm_window_test_resize_frame(c,1280,960);
        lib_test_assert(lib_window_test_host.client.right==584 && lib_window_test_host.client.bottom==438);
        lib_test_assert(c->scale_pixels==scale_pixels && c->scale_source==scale_source);
    }
}

static void kvm_window_test_check_user_scale(kvm_window_state *c)
{
    /* A user resize, not a frame transition, chooses the next scale. */
    lib_window_test_host.client=(lib_window_rect){0,0,1600,1200};
    lib_window_test_probe_user_resize();
    kvm_window_test_resize_frame(c,640,400);
    lib_test_assert(lib_window_test_host.client.right==800 && lib_window_test_host.client.bottom==500);
    for (lib_u32 edge=LIB_WINDOW_EDGE_LEFT; edge<=LIB_WINDOW_EDGE_BOTTOMRIGHT; ++edge) {
        lib_window_rect drag = {0,0,816,539};
        lib_window_test_probe_drag(LIB_TRUE);
        lib_test_assert(lib_window_test_probe_size(edge, &drag));
        lib_window_test_probe_resize();
        lib_window_test_probe_drag(LIB_FALSE);
        lib_test_assert(!lib_window_get_metrics(c->window).sizing && c->scale_pixels==800 && c->scale_source==640);
    }
    lib_window_test_probe_frame(320, 240);
    lib_window_test_probe_zoom();
    lib_test_assert(lib_window_test_host.sized.right==336 && lib_window_test_host.sized.bottom==279);
}

static void kvm_window_test_check_resize_policy(kvm_window_state *c)
{
    /* Reproduce snap -> drag restore: an unknown direction is not an edge. */
    lib_window_test_probe_frame(640, 400);
    kvm_window_resize_client(c,LIB_FALSE);
    lib_window_test_host.client=(lib_window_rect){0,0,320,536};
    lib_window_test_probe_user_resize();
    lib_test_assert(lib_window_test_host.client.right==320 && lib_window_test_host.client.bottom==200 && c->scale_pixels==320);
    lib_window_rect outer=(lib_window_rect){-8,-8,648,431};
    lib_window_rect preserved=outer;
    lib_u32 defaults=lib_window_test_host.default_messages;
    c->component->content_policy=KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    lib_window_test_probe_zoom();
    lib_test_assert(lib_window_test_host.default_messages==defaults+1u);
    lib_window_test_probe_maximize();
    lib_test_assert(lib_window_test_host.default_messages==defaults+2u);
    lib_window_test_probe_size(LIB_WINDOW_EDGE_BOTTOMRIGHT, &outer);
    lib_test_assert(lib_window_test_host.default_messages==defaults+3u && !lib_window_get_metrics(c->window).sizing &&
        lib_memory_compare(&outer,&preserved,sizeof(outer))==0);
    defaults=lib_window_test_host.default_messages;
    c->component->content_policy=KVM_TYPES_WINDOW_CONTENT_SCALE;
    lib_window_test_probe_size(LIB_UINT32_MAX, &outer);
    lib_test_assert(lib_window_test_host.default_messages==defaults+1u &&
        outer.left==preserved.left && outer.top==preserved.top &&
        outer.right==preserved.right && outer.bottom==preserved.bottom);
    lib_window_test_host.client=(lib_window_rect){0,0,640,100};
    lib_window_test_probe_user_resize();
    lib_test_assert(lib_window_test_host.client.right==640 && lib_window_test_host.client.bottom==400 && c->scale_pixels==640);
    /* Width wins even when the resulting height extends beyond the desktop. */
    lib_window_test_host.client=(lib_window_rect){0,0,1280,100};
    lib_window_test_probe_user_resize();
    lib_test_assert(lib_window_test_host.client.right==1280 && lib_window_test_host.client.bottom==800 && c->scale_pixels==1280);
    kvm_window_test_resize_frame(c,320,240);
    lib_test_assert(lib_window_test_host.client.right==640 && lib_window_test_host.client.bottom==480);
    lib_u32 scale_pixels=c->scale_pixels, scale_source=c->scale_source;
    lib_window_test_host.client=(lib_window_rect){0,0,0,0};
    lib_window_test_probe_resize();
    lib_test_assert(c->scale_pixels==scale_pixels && c->scale_source==scale_source);
    /* Actual native failure and unrepresentable dimensions remain failures. */
    lib_window_test_host.client=(lib_window_rect){0,0,640,100};
    lib_window_test_host.resize_ok=LIB_FALSE;
    lib_test_assert(kvm_window_enforce_aspect(c,640,400,LIB_WINDOW_SNAP_NONE)==LIB_STATUS_IO_ERROR);
    lib_window_test_host.resize_ok=LIB_TRUE;
    lib_test_assert(kvm_window_enforce_aspect(c,1,LIB_UINT32_MAX,LIB_WINDOW_SNAP_NONE)==LIB_STATUS_IO_ERROR);
}

/* Native regions fit both axes. Restoring from the top keeps width,
   restoring from either side keeps height, without desktop limits. */
static void kvm_window_test_check_native_snap(kvm_window_state *c)
{
    static const struct kvm_window_test_snap_case {
        lib_window_snap axis;
        lib_window_test_point region, fit, resized, restored, next;
    } cases[] = {
        {LIB_WINDOW_SNAP_TOP,  {1200,200}, {320,200}, {160,120}, {1280,960}, {2560,1600}},
        {LIB_WINDOW_SNAP_SIDE, {240,600},  {240,150}, {120,90},  {1200,900}, {2400,1500}}
    };
    for (lib_size i=0; i<sizeof(cases)/sizeof(*cases); ++i) {
        const struct kvm_window_test_snap_case *snap=&cases[i];
        lib_u32 scale_pixels=c->scale_pixels, scale_source=c->scale_source;
        lib_window_test_host.native_zoomed=snap->axis==LIB_WINDOW_SNAP_TOP;
        lib_window_test_host.native_arranged=snap->axis==LIB_WINDOW_SNAP_SIDE;
        lib_window_test_host.client=(lib_window_rect){0,0,snap->region.x,snap->region.y};
        lib_window_test_probe_resize();
        lib_test_assert(lib_window_test_host.client.right==snap->fit.x);
        lib_test_assert(lib_window_test_host.client.bottom==snap->fit.y);
        lib_test_assert(c->layout.snap==snap->axis);
        /* Frame-driven native reentry does not consume the saved snap axis. */
        c->layout.client_surface_width=640;
        kvm_window_test_resize_frame(c,320,240);
        lib_test_assert(c->layout.snap==snap->axis);
        lib_test_assert(lib_window_test_host.client.right==snap->resized.x && lib_window_test_host.client.bottom==snap->resized.y);
        lib_test_assert(c->scale_pixels==scale_pixels && c->scale_source==scale_source);
        lib_window_test_host.native_zoomed=lib_window_test_host.native_arranged=LIB_FALSE;
        lib_window_test_host.client=(lib_window_rect){0,0,1280,900};
        lib_window_test_probe_resize();
        lib_test_assert(lib_window_test_host.client.right==snap->restored.x);
        lib_test_assert(lib_window_test_host.client.bottom==snap->restored.y);
        lib_test_assert(c->layout.snap==LIB_WINDOW_SNAP_NONE);
        kvm_window_test_resize_frame(c,640,400);
        lib_test_assert(lib_window_test_host.client.right==snap->next.x);
        lib_test_assert(lib_window_test_host.client.bottom==snap->next.y);
    }
}

static void kvm_window_test_check_sizing_policy(void)
{
    lib_window_rect saved_client=lib_window_test_host.client;
    static kvm_window owner_window;
    kvm_window_state c = { .component = &owner_window };

    kvm_window_test_attach(&c);
    lib_window_test_host.sizing_messages=LIB_TRUE;
    lib_window_test_probe_zoom();
    lib_test_assert(lib_window_test_host.client.right == saved_client.right && lib_window_test_host.client.bottom == saved_client.bottom);
    /* A native minimum must not become a 15x scale for later frames. */
    lib_window_test_host.minimum_client_width=120;
    kvm_window_test_resize_frame(&c,8,1);
    lib_test_assert(lib_window_test_host.client.right==120 && c.scale_pixels==8 && c.scale_source==8);
    /* Showing the window can repeat size notification without changing its client. */
    lib_window_test_probe_resize();
    lib_test_assert(c.scale_pixels==8 && c.scale_source==8);
    kvm_window_test_resize_frame(&c,640,400);
    lib_test_assert(lib_window_test_host.client.right==640 && lib_window_test_host.client.bottom==400);
    lib_window_test_host.client=(lib_window_rect){0,0,800,500};
    lib_window_test_probe_resize();
    lib_test_assert(c.scale_pixels==8 && c.scale_source==8);
    lib_window_test_host.minimum_client_width=0;
    c=(kvm_window_state){.component=&owner_window};
    kvm_window_test_attach(&c);
    kvm_window_test_check_frame_scale(&c);
    kvm_window_test_check_user_scale(&c);
    kvm_window_test_check_resize_policy(&c);
    lib_window_test_probe_frame(640, 400);
    kvm_window_test_check_native_snap(&c);
    /* Minimize must not consume a pending side restore; explicit natural and
       maximize commands do clear it, without becoming a top-snap state. */
    c.layout.snap=LIB_WINDOW_SNAP_SIDE; lib_window_test_host.native_minimized=LIB_TRUE;
    lib_window_test_host.client=(lib_window_rect){0,0,0,0}; lib_window_test_probe_resize();
    lib_test_assert(c.layout.snap==LIB_WINDOW_SNAP_SIDE);
    lib_window_test_host.native_minimized=LIB_FALSE; lib_window_test_host.native_zoomed=LIB_TRUE;
    lib_window_test_probe_zoom();
    lib_test_assert(c.layout.snap==LIB_WINDOW_SNAP_NONE && lib_window_test_host.client.right==640 && lib_window_test_host.client.bottom==400);
    lib_window_test_host.native_zoomed=LIB_TRUE; c.layout.snap=LIB_WINDOW_SNAP_TOP;
    lib_window_test_probe_maximize();
    lib_test_assert(c.layout.snap==LIB_WINDOW_SNAP_NONE && lib_window_test_host.client.right==584 && lib_window_test_host.client.bottom==365);
    lib_window_test_host.native_arranged=LIB_TRUE; c.layout.snap=LIB_WINDOW_SNAP_SIDE;
    lib_window_test_probe_zoom();
    lib_test_assert(!lib_window_test_host.native_arranged && c.layout.snap==LIB_WINDOW_SNAP_NONE && lib_window_test_host.client.right==640 && lib_window_test_host.client.bottom==400);
    lib_window_test_host.arranged_available=LIB_FALSE; lib_window_test_host.native_arranged=LIB_TRUE;
    lib_test_assert(lib_window_get_snap(c.window, &c.layout.snap) && c.layout.snap==LIB_WINDOW_SNAP_NONE);
    lib_window_test_host.arranged_available=LIB_TRUE; lib_window_test_host.native_arranged=LIB_FALSE;
    lib_window_test_host.sizing_messages=LIB_FALSE;
    lib_window_test_host.client=saved_client;
}
static void kvm_window_test_check_adaptive_drag(void)
{
    static kvm_window window = { .content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE };

    kvm_window_state c = { .component=&window, .mode.frozen=LIB_TRUE };
    kvm_window_test_attach(&c);
    lib_window_test_probe_frame(8, 16);
    const lib_window_rect saved = lib_window_test_host.client;
    const lib_window_test_point start = lib_window_test_host.origin;
    const struct { lib_window_edge edge; lib_i32 left, top, dw, dh; } cases[] = {
        {LIB_WINDOW_EDGE_LEFT, 6,0,-6,0}, {LIB_WINDOW_EDGE_RIGHT, 0,0,-6,0},
        {LIB_WINDOW_EDGE_TOP, 0,6,0,-6}, {LIB_WINDOW_EDGE_BOTTOM, 0,0,0,-6},
        {LIB_WINDOW_EDGE_TOPLEFT, -6,-6,6,6}, {LIB_WINDOW_EDGE_TOPRIGHT, 0,6,6,-6},
        {LIB_WINDOW_EDGE_BOTTOMLEFT, 6,0,-6,6}, {LIB_WINDOW_EDGE_BOTTOMRIGHT, 0,0,6,6}
    };
    for (lib_size i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        lib_window_test_host.origin = start;
        lib_window_test_host.client = (lib_window_rect){0,0,12,20};
        lib_window_test_probe_resize();
        lib_window_test_probe_drag(LIB_TRUE);
        lib_window_test_probe_size(cases[i].edge, &lib_window_test_host.client);
        lib_window_test_host.origin.x += cases[i].left;
        lib_window_test_host.origin.y += cases[i].top;
        lib_window_test_host.client.right += cases[i].dw;
        lib_window_test_host.client.bottom += cases[i].dh;
        lib_window_test_probe_resize();
        lib_window_test_probe_size(cases[i].edge, &lib_window_test_host.client);
        lib_window_rect display;
        lib_test_assert(kvm_window_display_rect(&c, &display));
        lib_test_assert(display.left + lib_window_test_host.origin.x == start.x + 2);
        lib_test_assert(display.top + lib_window_test_host.origin.y == start.y + 2);
        lib_test_assert(display.right - display.left == 8 && display.bottom - display.top == 16);
        lib_u32 before = lib_window_test_host.full_invalidations;
        lib_window_test_probe_drag(LIB_FALSE);
        lib_test_assert(lib_window_test_host.full_invalidations == before + 1u);
        lib_test_assert(kvm_window_display_rect(&c, &display));
        lib_test_assert(display.left == (cases[i].dw < 0 ? 0 : 2 + cases[i].dw / 2));
        lib_test_assert(display.top == (cases[i].dh < 0 ? 0 : 2 + cases[i].dh / 2));
    }
    lib_window_test_probe_drag(LIB_TRUE);
    lib_window_test_host.origin.x += 50;
    lib_window_test_probe_move();
    lib_window_rect display;
    lib_test_assert(kvm_window_display_rect(&c, &display) && display.left == 5);
    lib_window_test_probe_drag(LIB_FALSE);
    lib_window_test_host.origin = start;
    lib_window_test_host.client = saved;
}

static void kvm_window_test_check_split_paint(void)
{
    static kvm_types_window_frame_storage frame;
    lib_test_assert(kvm_base_window_frame_prepare_text(&frame, 1u, 1u, 1u, LIB_TRUE) == LIB_STATUS_OK);
    kvm_types_text_frame *text = frame.data.text;
    text->text_columns = text->text_rows = 1u;
    text->cursor_mode = KVM_TYPES_CURSOR_SOURCE;
    text->cursor_phase = LIB_TRUE;
    text->cursor[0] = (kvm_types_text_cursor_span){0u, 2u};
    text->cursor[1] = (kvm_types_text_cursor_span){12u, 4u};
    static kvm_window owner_window;
    kvm_window_state c = {.component = &owner_window, .frame = &frame.frame, };
    kvm_window_test_attach(&c);
    lib_window_test_probe_surface(LIB_TRUE);
    lib_window_test_probe_frame(8, 16);
    lib_window_test_probe_measure(8, 16);
    for (lib_u32 step = 0; step < 3u; ++step) {
        if (step == 1u) text->cursor[1].height = 0u;
        if (step == 2u) text->cursor_phase = LIB_FALSE;
        lib_window_paint plan;
        lib_test_assert(kvm_window_prepare_paint(&c, &plan) && plan.count == 2u - step);
        lib_test_assert(lib_window_test_probe_paint());
        for (lib_u32 pixel = 0; pixel < 128u; ++pixel)
            lib_test_assert(lib_window_test_host.painted[pixel] == (step < 2u && (pixel < 16u || (step == 0u && pixel >= 96u))));
    }
    owner_window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    text->cursor_phase = LIB_TRUE;
    const lib_i32 sizes[][5] = {
        {8,16,0,0,0}, {6,12,0,0,0}, {11,12,1,0,2}, {6,20,0,2,2}, {11,20,1,2,4}
    };
    for (lib_size i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        lib_window_test_probe_measure(sizes[i][0], sizes[i][1]);
        lib_window_test_host.paint_x = sizes[i][2];
        lib_window_test_host.paint_y = sizes[i][3];
        lib_window_test_host.margins = 0;
        lib_test_assert(lib_window_test_probe_paint());
        lib_test_assert(lib_window_test_host.margins == (lib_u32)sizes[i][4]);
        lib_test_assert(lib_window_test_host.painted[15] && !lib_window_test_host.painted[16]);
    }
    lib_window_test_host.fail_margin = LIB_TRUE;
    lib_test_assert(!lib_window_test_probe_paint());
    kvm_base_window_frame_release(&frame);
}
static lib_status kvm_window_test_immediate_notification(void *p)
{ (void)p; lib_window_test_probe_wake(); return 0; }
typedef struct kvm_window_test_ack_probe {
    const kvm_window_state *window;
    lib_u32 count, pixel;
    lib_bool frozen, captured;
} kvm_window_test_ack_probe;

static void kvm_window_test_title_notification(void *state)
{
    kvm_window_state *c = state;
    const kvm_window_test_ack_probe *ack = c->component->base.delivery.input_context;
    lib_test_assert(lib_window_test_probe_consuming() && c->mode.frozen);
    lib_test_assert(kvm_window_request_ack(c->component)==LIB_STATUS_OK);
    lib_test_assert(!ack->count);
    lib_test_assert(kvm_window_set_frozen(c->component, LIB_FALSE)==0);
    lib_test_assert(c->mode.frozen); /* Nested notification must not drain ahead of this control. */
}
static lib_i32 kvm_window_test_mouse_dx, kvm_window_test_mouse_dy;
static kvm_types_input_event kvm_window_test_last_mouse, kvm_window_test_previous_mouse;
static lib_bool kvm_window_test_input(void *p,const kvm_types_input_event *e)
{
    if (e->type == KVM_TYPES_EVENT_WINDOW_VIEWPORT_CHANGED) {
        const kvm_window_state *c = ((kvm_window_test_ack_probe *)p)->window;
        lib_test_assert(e->origin.identity == c->component->base.origin.identity);
        lib_test_assert(!c->mode.frozen && kvm_window_adaptive(c->component, c->mode) && c->component->viewport_pending);
        return !kvm_window_test_reject_input;
    }
    if (e->type == KVM_TYPES_EVENT_ACK) {
        kvm_window_test_ack_probe *ack = p;
        const kvm_window_state *c = ack->window;
        lib_test_assert(e->origin.identity == c->component->base.origin.identity);
        ++ack->count;
        ack->frozen = c->mode.frozen;
        ack->captured = lib_window_test_probe_captured();
        ack->pixel = lib_window_test_host.surface_bits[0];
        return !kvm_window_test_reject_input;
    }
    if (e->type == KVM_TYPES_EVENT_INPUT_RESET) { ++kvm_window_test_input_resets; return !kvm_window_test_reject_input; }
    lib_test_assert(e->type == KVM_TYPES_EVENT_MOUSE);
    kvm_window_test_previous_mouse = kvm_window_test_last_mouse;
    kvm_window_test_last_mouse = *e;
    kvm_window_test_mouse_dx = e->data.mouse.delta_x;
    kvm_window_test_mouse_dy = e->data.mouse.delta_y;
    ++kvm_window_test_events;
    return !kvm_window_test_reject_input;
}
static void kvm_window_test_failure(void *p,lib_u64 id,lib_status status)
{ (void)p;(void)id;(void)status; }
static lib_status kvm_window_test_join(kvm_base_component *p)
{ (void)p; return LIB_STATUS_OK; }
static void kvm_window_test_dispose(kvm_base_component *p) { kvm_base_component_mailboxes_destroy(&p->mailboxes); }
static lib_u32 kvm_window_test_control_failures;
static void kvm_window_test_invalid_control_failure(void *p, lib_u64 id, lib_status status)
{ (void)p; lib_test_assert(id && status==LIB_STATUS_INVALID_ARGUMENT); ++kvm_window_test_control_failures; }
static void kvm_window_test_check_unknown_control(void)
{
    static kvm_window window;
    static kvm_window_state c;
    kvm_base_component_options options = {0};
    kvm_base_component_delivery callbacks = {.input_sink=kvm_window_test_input,.failure_sink=kvm_window_test_invalid_control_failure};
    kvm_base_component_control command={.kind=LIB_UINT32_MAX};
    lib_test_assert(kvm_base_component_initialize(&window.base, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_window_test_join, kvm_window_test_dispose)==0);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&window.base.mailboxes,LIB_NULL,LIB_NULL)==0);
    kvm_window_test_attach(&c);
    c.component=&window;
    lib_test_assert(kvm_base_component_enqueue_control(&window.base,&command)==0);
    lib_test_assert(!kvm_window_consume_mailboxes(&c));
    lib_test_assert(window.base.stopping && window.base.mailboxes.closed);
    lib_test_assert(kvm_window_test_control_failures==1);
    lib_test_assert(kvm_base_component_destroy(&window.base)==0);
}
static void kvm_window_test_check_freeze_ack(kvm_window_state *c)
{
    kvm_window_test_ack_probe *ack = c->component->base.delivery.input_context;
    lib_window_test_host.focus_requests=lib_window_test_host.foreground_requests=0;
    lib_test_assert(kvm_window_set_frozen(c->component, LIB_FALSE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(c));
    lib_test_assert(lib_window_test_host.focus_requests==0 && lib_window_test_host.foreground_requests==0);
    lib_window_test_host.clip_ok=1;
    lib_test_assert(lib_window_capture(c->window)==LIB_STATUS_OK);
    lib_window_test_host.focus_requests=lib_window_test_host.foreground_requests=0;
    lib_u32 releases_before_freeze=lib_window_test_host.releases;
    lib_test_assert(kvm_window_set_frozen(c->component, LIB_TRUE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(c->component)==LIB_STATUS_OK);
    lib_test_assert(lib_window_test_probe_captured() && !c->mode.frozen);
    lib_test_assert(!ack->count);
    lib_test_assert(kvm_window_consume_mailboxes(c));
    lib_test_assert(c->mode.frozen && !lib_window_test_probe_captured() && lib_window_test_host.releases==releases_before_freeze+1);
    lib_test_assert(ack->count==1);
    lib_test_assert(ack->frozen);
    lib_test_assert(!ack->captured);
    ack->count=0;
    lib_test_assert(kvm_window_set_frozen(c->component, LIB_TRUE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(c->component)==LIB_STATUS_OK);
    lib_test_assert(lib_window_test_host.focus_requests==0 && lib_window_test_host.foreground_requests==0);
    lib_test_assert(kvm_window_set_frozen(c->component, LIB_FALSE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(c));
    lib_test_assert(lib_window_test_host.focus_requests==1 && lib_window_test_host.foreground_requests==1 && !lib_window_test_probe_captured());
    lib_test_assert(ack->count==1);
    lib_test_assert(ack->frozen);
    lib_test_assert(!c->mode.frozen);
    ack->count=0;
    lib_test_assert(kvm_window_request_ack(c->component)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(c->component)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(c));
    lib_test_assert(ack->count==2);
    lib_test_assert(!ack->frozen);
}

static void kvm_window_test_init_window_probe(kvm_window *window, kvm_window_state *c,
    kvm_window_test_ack_probe *ack, kvm_base_mailbox_notify_fn notify)
{
    kvm_base_component_options options = {0};
    kvm_base_component_delivery callbacks = {.input_sink=kvm_window_test_input,.input_context=ack,.failure_sink=kvm_window_test_failure};
    *ack=(kvm_window_test_ack_probe){.window=c};
    if (!c->window) kvm_window_test_attach(c);
    c->component=window;
    lib_test_assert(kvm_base_component_initialize(&window->base, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_window_test_join,kvm_window_test_dispose)==LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&window->base.mailboxes,
        notify,c)==LIB_STATUS_OK);
}

static void kvm_window_test_check_fullscreen(kvm_types_window_content_policy policy, lib_bool frozen)
{
    static kvm_window window;
    kvm_window_state c = {  .mode.frozen = frozen,
        .layout = { .client_surface_width = 320, .client_surface_height = 200 },
        .scale_pixels = 640, .scale_source = 320 };
    kvm_window_test_ack_probe ack;
    lib_window_rect display;
    const lib_window_rect saved = lib_window_test_host.client;
    window.content_policy = policy;
    kvm_window_test_attach(&c);
    lib_window_test_probe_frame(320, 200);
    kvm_window_test_init_window_probe(&window, &c, &ack, LIB_NULL);
    lib_window_test_host.client = (lib_window_rect){ 0, 0, 640, 400 };
    lib_test_assert(kvm_window_set_fullscreen(&window, LIB_TRUE) == LIB_STATUS_OK && !c.mode.fullscreen);
    lib_test_assert(kvm_window_consume_mailboxes(&c));
    lib_test_assert(lib_window_test_probe_captured() == !frozen);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c));
    lib_test_assert(!lib_window_test_probe_captured() && !lib_window_test_probe_owner());
    lib_test_assert(kvm_window_set_frozen(&window, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c));
    lib_test_assert(ack.captured && !ack.frozen);
    lib_test_assert(lib_window_test_probe_hidden());
    lib_test_assert(lib_window_test_host.clipped.right - lib_window_test_host.clipped.left == lib_window_test_host.client.right - lib_window_test_host.client.left &&
        lib_window_test_host.clipped.bottom - lib_window_test_host.clipped.top == lib_window_test_host.client.bottom - lib_window_test_host.client.top);
    lib_test_assert(kvm_window_release_mouse(&window) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_fullscreen(&window, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c));
    lib_test_assert(!lib_window_test_probe_captured() && !lib_window_test_probe_owner());
    lib_test_assert(c.mode.fullscreen && window.content_policy == policy);
    lib_test_assert(lib_window_test_probe_no_border());
    lib_test_assert(kvm_window_display_rect(&c, &display));
    lib_test_assert(display.left == 352 && display.top == 284 && display.right == 672);
    lib_test_assert(kvm_window_set_fullscreen(&window, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c));
    lib_test_assert(!c.mode.fullscreen && window.content_policy == policy);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c));
    lib_test_assert(!lib_window_test_probe_captured() && !lib_window_test_probe_owner());
    lib_test_assert(lib_window_test_probe_border());
    lib_test_assert(kvm_window_display_rect(&c, &display));
    lib_test_assert(display.left == (policy == KVM_TYPES_WINDOW_CONTENT_SCALE ? 0 : 160));
    lib_test_assert(c.scale_pixels == 640 && c.scale_source == 320);
    lib_window_test_host.resize_ok = 0;
    lib_test_assert(kvm_window_set_fullscreen(&window, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c));
    lib_test_assert(window.base.failure == LIB_STATUS_IO_ERROR && !lib_window_test_probe_captured());
    lib_test_assert(!c.mode.fullscreen && window.content_policy == policy);
    lib_window_test_host.resize_ok = 1;
    lib_test_assert(kvm_base_component_destroy(&window.base) == LIB_STATUS_OK);
    lib_window_test_host.client = saved;
}

static void kvm_window_test_check_ack_dispatch(void)
{
    static kvm_window window;
    static kvm_window_state c;
    kvm_window_test_ack_probe ack;
    kvm_window_test_init_window_probe(&window,&c,&ack,LIB_NULL);
    lib_window_test_host.title_ok=0;
    lib_test_assert(kvm_window_set_title(&window,"rejected")==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c));
    lib_test_assert(window.base.stopping);
    lib_test_assert(!ack.count);
    lib_test_assert(kvm_base_component_destroy(&window.base) == LIB_STATUS_OK);
    kvm_window_test_init_window_probe(&window,&c,&ack,kvm_window_test_immediate_notification);
    c.mode.frozen=1; lib_window_test_host.title_ok=1; lib_window_test_host.reenter_title=1; lib_window_test_host.on_title=kvm_window_test_title_notification;
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&window.base.mailboxes,
        kvm_window_test_immediate_notification,&c) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!window.base.mailboxes.wake);
    lib_test_assert(kvm_window_set_title(&window,"reentrant notification")==0);
    lib_test_assert(!c.mode.frozen);
    lib_test_assert(!lib_window_test_probe_consuming());
    lib_test_assert(!window.base.mailboxes.control_count);
    lib_test_assert(ack.count==1);
    lib_test_assert(ack.frozen);
    lib_test_assert(kvm_base_component_destroy(&window.base) == LIB_STATUS_OK);

    /* Sink rejection must stop the FIFO before the next control executes. */
    kvm_window_test_init_window_probe(&window,&c,&ack,LIB_NULL);
    kvm_window_test_reject_input=1;
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_TRUE)==LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c));
    lib_test_assert(ack.count==1);
    lib_test_assert(window.base.failure==LIB_STATUS_IO_ERROR);
    lib_test_assert(window.base.mailboxes.control_count==1);
    lib_test_assert(!c.mode.frozen);
    kvm_window_test_reject_input=0;
    lib_test_assert(kvm_base_component_destroy(&window.base)==0);
}

static void kvm_window_test_present_frame(kvm_window_state *c, const kvm_types_window_frame *frame)
{
    lib_test_assert(kvm_fixtures_test_window_frame(c->component,kvm_window_test_frames,frame)==LIB_STATUS_OK);
    kvm_window_consume_frame(c);
}

static lib_bool kvm_window_test_damage_is(lib_i32 left, lib_i32 top, lib_i32 right, lib_i32 bottom)
{
    return lib_window_test_host.invalidated.left == left && lib_window_test_host.invalidated.top == top &&
        lib_window_test_host.invalidated.right == right && lib_window_test_host.invalidated.bottom == bottom;
}

static void kvm_window_test_check_cursor_damage(kvm_window_state *c,
    kvm_types_window_frame_storage *frame)
{
    /* Same black bitmap, but a new cursor overlay must still invalidate. */
    kvm_base_window_frame_release(frame);
    lib_test_assert(kvm_base_window_frame_prepare_text(frame, 1u, 2u, 1u, LIB_TRUE) == LIB_STATUS_OK);
    frame->data.text->font_height=4;
    frame->data.text->cursor_mode=KVM_TYPES_CURSOR_HOST;
    frame->data.text->cursor[0]=(kvm_types_text_cursor_span){3u,1u};
    c->cursor_blink_visible=1;
    lib_u32 before=lib_window_test_host.invalidations;
    kvm_window_test_present_frame(c,&frame->frame);
    lib_test_assert(lib_window_test_host.invalidations==before+1 && lib_window_test_host.invalidated.top==3 && lib_window_test_host.invalidated.bottom==4);
    frame->data.text->cursor_row=1;
    kvm_window_test_present_frame(c,&frame->frame);
    lib_test_assert(lib_window_test_host.invalidations==before+3 && lib_window_test_host.previous_invalidated.top==3 && lib_window_test_host.previous_invalidated.bottom==4);
    lib_test_assert(lib_window_test_host.invalidated.top==7 && lib_window_test_host.invalidated.bottom==8);
    kvm_window_test_present_frame(c,&frame->frame);
    lib_test_assert(lib_window_test_host.invalidations==before+3); /* Identical bitmap and cursor. */
    c->cursor_blink_due=lib_window_test_host.ticks+250;
    lib_window_test_host.ticks+=250;
    kvm_window_advance_cursor_blink(c);
    lib_test_assert(!c->cursor_blink_visible && lib_window_test_host.invalidations==before+4 && lib_window_test_host.invalidated.top==7);
    lib_window_test_host.ticks+=250;
    kvm_window_advance_cursor_blink(c);
    lib_test_assert(c->cursor_blink_visible && lib_window_test_host.invalidations==before+5);
    /* Source phases redraw an unchanged bitmap and ignore every host tick. */
    frame->data.text->cursor_mode=KVM_TYPES_CURSOR_SOURCE;
    frame->data.text->cursor_phase=LIB_TRUE;
    kvm_window_test_present_frame(c,&frame->frame);
    lib_test_assert(kvm_window_cursor_visible(c));
    lib_u32 source_before=lib_window_test_host.invalidations;
    c->cursor_blink_visible=LIB_FALSE;
    lib_u32 source_due=c->cursor_blink_due;
    lib_window_test_host.ticks+=1000;
    kvm_window_advance_cursor_blink(c);
    lib_test_assert(kvm_window_cursor_visible(c) &&
        c->cursor_blink_due==source_due && lib_window_test_host.invalidations==source_before);
    frame->data.text->cursor_phase=LIB_FALSE;
    kvm_window_test_present_frame(c,&frame->frame);
    lib_test_assert(!kvm_window_cursor_visible(c) && lib_window_test_host.invalidations==source_before+1);
    frame->data.text->cursor_mode=KVM_TYPES_CURSOR_HOST;
    kvm_window_test_present_frame(c,&frame->frame);
    lib_test_assert(kvm_window_cursor_visible(c) && c->cursor_blink_due==lib_window_test_host.ticks+250);
    /* HOST ignores the source's false phase and starts a fresh bright interval. */
    before=lib_window_test_host.invalidations;
    frame->data.text->cursor_mode=KVM_TYPES_CURSOR_DISABLED;
    kvm_window_test_present_frame(c,&frame->frame);
    lib_test_assert(lib_window_test_host.invalidations==before+1 && lib_window_test_host.invalidated.top==7);
}

static void kvm_window_test_check_surface_damage(void)
{
    static kvm_window window;
    static kvm_window_state c;
    static kvm_types_window_frame_storage frame;
    kvm_window_test_ack_probe ack;
    kvm_window_test_init_window_probe(&window,&c,&ack,LIB_NULL);
    lib_window_test_probe_surface(LIB_FALSE);
    lib_window_test_probe_frame(8, 8);
    c.layout.client_surface_width=c.layout.client_surface_height=8;
    lib_window_test_probe_measure(8, 8);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame, 8u, 8u, 8u) == LIB_STATUS_OK);
    /* A reentrant resize invalidating surface geometry must not touch pixels. */
    lib_window_rect saved_client=lib_window_test_host.client;
    c.layout.client_surface_width=0;
    lib_window_test_host.surface_bits[0]=0x123456;
    lib_window_test_probe_reenter(LIB_TRUE);
    lib_window_test_host.sizing_messages=LIB_TRUE;
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_get_metrics(c.window).width==1 && !lib_window_test_probe_valid() && lib_window_test_host.surface_bits[0]==0x123456 && !c.frame);
    lib_window_test_probe_reenter(LIB_FALSE);
    lib_window_test_probe_frame(8, 8);
    c.layout.client_surface_width=0;
    lib_window_test_host.notify_during_size=LIB_TRUE;
    lib_test_assert(kvm_fixtures_test_window_frame(&window, kvm_window_test_frames, &frame.frame)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    kvm_window_test_immediate_notification(LIB_NULL);
    lib_test_assert(!lib_window_test_host.notify_during_size && !lib_window_test_probe_consuming() && ack.count==1 && ack.pixel==0);
    ack.count=0;
    lib_window_test_host.sizing_messages=LIB_FALSE;
    lib_window_test_host.client=saved_client;
    lib_test_assert(lib_window_test_probe_valid() && lib_window_test_host.invalidated.right==8 && lib_window_test_host.invalidated.bottom==8);
    lib_u32 before=lib_window_test_host.invalidations;
    /* Two updates before paint must each invalidate, not replace the first. */
    frame.data.graphics->pixels[0]=0x123456;
    lib_test_assert(kvm_fixtures_test_window_frame(&window, kvm_window_test_frames,&frame.frame)==0);
    lib_test_assert(!ack.count);
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c));
    lib_test_assert(ack.count==1);
    lib_test_assert(ack.pixel==0x123456);
    lib_test_assert(kvm_window_test_damage_is(0, 0, 1, 1));
    frame.data.graphics->pixels[63]=0x123456;
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_host.invalidations==before+2 && lib_window_test_host.invalidated.left==7 && lib_window_test_host.invalidated.top==7);
    lib_test_assert(lib_window_test_host.surface_bits[0]==0x123456 && lib_window_test_host.surface_bits[63]==0x123456);
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_host.invalidations==before+2);
    kvm_base_window_frame_release(&frame);
    lib_test_assert(kvm_base_window_frame_prepare_text(&frame, 1u, 1u, 1u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->font_height=8; /* Same pixel dimensions as graphics. */
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_probe_valid() && lib_window_test_host.invalidations==before+3);
    kvm_base_window_frame_release(&frame);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&frame, 8u, 8u, 8u) == LIB_STATUS_OK);
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_probe_valid() && lib_window_test_host.invalidations==before+3);
    lib_test_assert(kvm_window_test_damage_is(0, 0, 8, 8));
    kvm_window_test_check_cursor_damage(&c, &frame);
    before=lib_window_test_host.invalidations;
    /* Font-only and palette-only changes go through the same pixel damage. */
    frame.data.text->cells[0] = kvm_base_text_glyph(0u, 1u);
    frame.data.text->text_palette[1]=0x123456;
    frame.data.text->font->primary[0]=0x80;
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_host.invalidations==before+1 && kvm_window_test_damage_is(0, 0, 1, 1) && lib_window_test_host.surface_bits[0]==0x123456);
    frame.data.text->text_palette[1]=0x654321;
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_host.invalidations==before+2 && lib_window_test_host.surface_bits[0]==0x654321);
    frame.data.text->font->primary[0]=0;
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_host.invalidations==before+3 && lib_window_test_host.surface_bits[0]==0);
    /* Text A is skipped by latest-wins; B's full bitmap contains both edits. */
    frame.data.text->font->primary[0]=0x80;
    lib_test_assert(kvm_fixtures_test_window_frame(&window, kvm_window_test_frames,&frame.frame)==0);
    frame.data.text->cells[frame.data.text->stride] = kvm_base_text_glyph(0u, 1u);
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_host.invalidations==before+4 && kvm_window_test_damage_is(0, 0, 1, 5));
    lib_test_assert(lib_window_test_host.surface_bits[0]==0x654321 && lib_window_test_host.surface_bits[32]==0x654321);
    lib_window_test_probe_invalidate(); /* Recreated surface must invalidate fully, even same RGB. */
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_host.invalidations==before+5 && lib_window_test_host.invalidated.right==8 && lib_window_test_host.invalidated.bottom==8);
    /* A changed gap must redraw even when the outer cursor bounds are equal. */
    frame.data.text->cursor_mode=KVM_TYPES_CURSOR_SOURCE;
    frame.data.text->cursor_phase=LIB_TRUE;
    frame.data.text->cursor[0]=(kvm_types_text_cursor_span){0u,1u};
    frame.data.text->cursor[1]=(kvm_types_text_cursor_span){3u,1u};
    kvm_window_test_present_frame(&c,&frame.frame);
    before=lib_window_test_host.invalidations;
    frame.data.text->cursor[0].height=2u;
    kvm_window_test_present_frame(&c,&frame.frame);
    lib_test_assert(lib_window_test_host.invalidations==before+2 && lib_window_test_host.previous_invalidated.top==lib_window_test_host.invalidated.top &&
        lib_window_test_host.previous_invalidated.bottom==lib_window_test_host.invalidated.bottom);
    lib_u32 full = lib_window_test_host.full_invalidations;
    window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    lib_window_test_probe_measure(16, 16);
    frame.data.text->cursor_phase = LIB_FALSE;
    frame.data.text->text_rows = 1;
    kvm_window_test_present_frame(&c, &frame.frame);
    lib_test_assert(lib_window_test_host.full_invalidations == full + 1u);
    frame.data.text->font->primary[0] = 0;
    kvm_window_test_present_frame(&c, &frame.frame);
    lib_test_assert(lib_window_test_host.full_invalidations == full + 1u && kvm_window_test_damage_is(4, 6, 5, 7));
    /* A failed HOST timer transition follows the existing terminal path. */
    frame.data.text->cursor_mode=KVM_TYPES_CURSOR_HOST;
    lib_window_test_host.timer_ok=0;
    ack.count=0;
    lib_test_assert(kvm_fixtures_test_window_frame(&window, kvm_window_test_frames,&frame.frame)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c));
    lib_test_assert(!ack.count);
    lib_test_assert(window.base.stopping && window.base.failure==LIB_STATUS_IO_ERROR);
    lib_window_test_host.timer_ok=1;
    lib_test_assert(kvm_base_component_destroy(&window.base)==0);
    kvm_base_window_frame_release(&frame);
}
static void kvm_window_test_check_capture_bounds(kvm_window *window, kvm_window_state *c, kvm_window_test_ack_probe *ack)
{
    kvm_window_test_init_window_probe(window,c,ack,LIB_NULL);
    lib_test_assert(lib_window_test_probe_refresh() && lib_window_test_host.clips==0);
    lib_test_assert(lib_window_capture(c->window) == LIB_STATUS_OK);
    lib_test_assert(lib_window_test_host.clipped.left==100 && lib_window_test_host.clipped.top==200 && lib_window_test_host.clipped.right==740 && lib_window_test_host.clipped.bottom==680);
    lib_window_test_host.origin.x=-300; lib_window_test_host.origin.y=50;
    lib_window_test_probe_move();
    lib_test_assert(lib_window_test_host.clipped.left==-300 && lib_window_test_host.clipped.top==50);
    lib_window_test_host.client.right=320; lib_window_test_host.client.bottom=240;
    lib_window_test_probe_resize();
    lib_test_assert(lib_window_test_host.clipped.right==20 && lib_window_test_host.clipped.bottom==290);
    c->mouse_buttons=LIB_MOUSE_BUTTON_LEFT; c->motion.remainder_x=7;
    lib_window_test_probe_set_owner(2); lib_window_test_probe_loss();
    lib_test_assert(!lib_window_test_probe_captured() && !c->mouse_buttons && !c->motion.valid);
    lib_test_assert(!c->motion.remainder_x && lib_window_test_host.releases==0 && kvm_window_test_events==1 && lib_window_test_probe_owner() == 2);
    lib_window_test_probe_loss(); lib_test_assert(kvm_window_test_events==1 && lib_window_test_host.releases==0);
    lib_test_assert(lib_window_capture(c->window) == LIB_STATUS_OK);
    c->mouse_buttons=LIB_MOUSE_BUTTON_RIGHT; kvm_window_drop_capture(c);
    lib_test_assert(lib_window_test_host.releases==1 && kvm_window_test_events==2 && !lib_window_test_probe_captured() && !c->mouse_buttons);
    lib_test_assert(lib_window_capture(c->window) == LIB_STATUS_OK);
    lib_window_test_host.clip_ok=0; lib_window_test_probe_move();
    lib_test_assert(!lib_window_test_probe_captured() && lib_window_test_host.releases==2);
    lib_u32 previous=lib_window_test_host.clips;
    lib_window_test_probe_move(); lib_test_assert(lib_window_test_host.clips==previous);
    lib_window_test_host.resize_ok=0;
    kvm_window_test_resize_frame(c,640,480);
    lib_test_assert(c->layout.client_surface_width==0 && window->base.stopping);
    lib_test_assert(kvm_base_component_destroy(&window->base)==LIB_STATUS_OK);
    kvm_window_test_init_window_probe(window,c,ack,LIB_NULL);
    lib_window_test_host.resize_ok=1;
    kvm_window_test_resize_frame(c,640,480);
    lib_test_assert(c->layout.client_surface_width==640 && c->layout.client_surface_height==480);
    kvm_window_test_check_freeze_ack(c);
    lib_window_test_probe_measure(320, 240); lib_window_test_host.client_ok=0;
    lib_window_measure(c->window);
    lib_test_assert(lib_window_get_metrics(c->window).client_width==320 && lib_window_get_metrics(c->window).client_height==240 && window->base.stopping);
    lib_test_assert(kvm_base_component_destroy(&window->base)==LIB_STATUS_OK);
}

static void kvm_window_test_check_blink_and_controls(kvm_window *window, kvm_window_state *c, kvm_window_test_ack_probe *ack,
    kvm_types_window_frame_storage *cursor_frame)
{
    kvm_window_test_init_window_probe(window,c,ack,LIB_NULL);
    lib_window_test_host.client_ok=1;
    c->frame = &cursor_frame->frame;
    lib_test_assert(kvm_base_window_frame_prepare_text(cursor_frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK); cursor_frame->data.text->text_columns=80; cursor_frame->data.text->text_rows=25;
    cursor_frame->data.text->cursor_mode=KVM_TYPES_CURSOR_HOST; cursor_frame->data.text->font_height=16;
    c->cursor_blink_due=250; c->cursor_blink_visible=1;
    for (lib_window_test_host.ticks=0;lib_window_test_host.ticks<250;++lib_window_test_host.ticks) lib_window_test_probe_timer();
    lib_test_assert(c->cursor_blink_visible);
    lib_window_test_probe_timer();
    lib_test_assert(!c->cursor_blink_visible && c->cursor_blink_due==500);
    /* Delayed delivery preserves phase against the original 250ms grid. */
    c->cursor_blink_due=250; c->cursor_blink_visible=1;
    const lib_u32 delayed[]={260,500,750,1000};
    for (lib_u32 i=0;i<4;++i) {
        lib_window_test_host.ticks=delayed[i];
        lib_window_test_probe_timer();
        lib_test_assert(c->cursor_blink_visible == (i % 2 != 0));
        lib_test_assert(c->cursor_blink_due == (i+2)*250);
    }
    c->cursor_blink_visible=0; c->cursor_blink_due=500;
    /* A repeated unfreeze must not restart the native timer or reset phase. */
    lib_u32 starts_before=lib_window_test_host.timer_starts, stops_before=lib_window_test_host.timer_stops;
    for (lib_window_test_host.ticks=300;lib_window_test_host.ticks<500;lib_window_test_host.ticks+=50) {
        lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==LIB_STATUS_OK);
        lib_test_assert(kvm_window_consume_mailboxes(c));
        lib_test_assert(!c->cursor_blink_visible && c->cursor_blink_due==500);
        lib_test_assert(lib_window_test_host.timer_starts==starts_before && lib_window_test_host.timer_stops==stops_before);
    }
    c->mode.frozen=1; lib_window_test_host.ticks=500; lib_window_test_probe_timer();
    lib_test_assert(!c->cursor_blink_visible);
    c->mode.frozen=0; c->cursor_blink_due=10; lib_window_test_host.ticks=0xfffffff0u;
    lib_window_test_probe_timer(); lib_test_assert(!c->cursor_blink_visible);
    lib_window_test_host.ticks=10; lib_window_test_probe_timer(); lib_test_assert(c->cursor_blink_visible);
    cursor_frame->data.text->cursor_mode=KVM_TYPES_CURSOR_DISABLED; lib_window_test_host.ticks=1000;
    lib_window_test_probe_timer(); lib_test_assert(c->cursor_blink_visible);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(c));
    lib_test_assert(lib_window_test_host.focus_requests==1 && lib_window_test_host.foreground_requests==1 && !lib_window_test_probe_captured());
    lib_test_assert(kvm_base_component_destroy(&window->base) == LIB_STATUS_OK);
    /* A release callback faults mid-FIFO: later controls and frame stay untouched. */
    kvm_window_test_init_window_probe(window,c,ack,LIB_NULL);
    c->mode.frozen=0; c->mouse_buttons=LIB_MOUSE_BUTTON_LEFT;
    kvm_window_test_reject_input=1; lib_window_test_host.foreground_requests=0;
    lib_test_assert(kvm_window_release_mouse(window)==0);
    lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE)==0);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==0);
    lib_test_assert(kvm_fixtures_test_window_frame(window, kvm_window_test_frames,c->frame)==0);
    lib_window_test_probe_wake();
    lib_test_assert(window->base.stopping && !c->mode.frozen && !lib_window_test_host.foreground_requests);
    lib_test_assert(window->base.mailboxes.control_count==2);
    lib_test_assert(kvm_base_component_mailboxes_take_frame(&window->base.mailboxes, LIB_NULL) != LIB_NULL);
    kvm_base_component_mailboxes_finish_frame(&window->base.mailboxes, LIB_FALSE);
    lib_test_assert(kvm_base_component_destroy(&window->base) == LIB_STATUS_OK);
    kvm_window_test_init_window_probe(window,c,ack,LIB_NULL);
    c->mouse_buttons=0; kvm_window_test_reject_input=0;
    lib_window_test_probe_force_capture();
    lib_window_test_host.release_ok=0;
    lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(c));
    /* A native release failure is terminal before the freeze state changes. */
    lib_test_assert(!c->mode.frozen && window->base.mailboxes.control_count==1);
    lib_test_assert(window->base.failure==LIB_STATUS_IO_ERROR && window->base.stopping);
    lib_test_assert(!lib_window_test_probe_captured());
    lib_test_assert(kvm_base_component_destroy(&window->base)==LIB_STATUS_OK);
}

static void kvm_window_test_check_button_and_wheel_order(kvm_window_state *c)
{
    /* Buttons retain their legacy route and do not re-read/double motion. */
    for (lib_size i = 0; i < 5; ++i) {
        const lib_u32 reads_before = lib_window_test_host.raw_reads, before = kvm_window_test_events;
        lib_window_test_probe_button(i, 0);
        lib_test_assert(c->mouse_buttons == (1u << i) && kvm_window_test_last_mouse.data.mouse.buttons == (1u << i));
        lib_test_assert(!kvm_window_test_last_mouse.data.mouse.double_click);
        lib_window_test_probe_button(i, 1);
        lib_window_test_probe_button(i, 1);
        lib_test_assert(!c->mouse_buttons && !kvm_window_test_last_mouse.data.mouse.buttons);
        lib_test_assert(kvm_window_test_events==before+2 && lib_window_test_host.raw_reads==reads_before);
        lib_test_assert(kvm_window_queue_mouse(c, 1, 0));
        lib_test_assert(!kvm_window_queue_mouse(c, 2, 0));
        lib_window_test_probe_button(i, 2);
        lib_test_assert(kvm_window_test_events == before + 4 && kvm_window_test_previous_mouse.data.mouse.delta_x == 3 &&
            !kvm_window_test_previous_mouse.data.mouse.buttons && !kvm_window_test_previous_mouse.data.mouse.double_click);
        lib_test_assert(kvm_window_test_last_mouse.data.mouse.buttons == (1u << i) && kvm_window_test_last_mouse.data.mouse.double_click);
        lib_window_test_probe_button(i, 1);
        lib_test_assert(kvm_window_test_events == before + 5 && !kvm_window_test_last_mouse.data.mouse.buttons &&
            !kvm_window_test_last_mouse.data.mouse.double_click && lib_window_test_host.raw_reads == reads_before);
    }
    lib_window_test_probe_button(2, 0);
    const lib_u32 before = kvm_window_test_events;
    lib_test_assert(kvm_window_queue_mouse(c, 3, -1));
    lib_test_assert(!kvm_window_queue_mouse(c, 4, -2));
    lib_window_test_probe_wheel(LIB_FALSE, 30);
    lib_test_assert(kvm_window_test_events == before + 2 && kvm_window_test_previous_mouse.data.mouse.delta_x == 7 &&
        kvm_window_test_previous_mouse.data.mouse.delta_y == -3 && kvm_window_test_previous_mouse.data.mouse.buttons == LIB_MOUSE_BUTTON_MIDDLE);
    lib_test_assert(kvm_window_test_last_mouse.data.mouse.wheel_y == 30 && !kvm_window_test_last_mouse.data.mouse.wheel_x &&
        !kvm_window_test_mouse_dx && !kvm_window_test_mouse_dy && kvm_window_test_last_mouse.data.mouse.buttons == LIB_MOUSE_BUTTON_MIDDLE);
    lib_window_test_probe_wheel(LIB_TRUE, -60);
    lib_test_assert(kvm_window_test_last_mouse.data.mouse.wheel_x == -60 && !kvm_window_test_last_mouse.data.mouse.wheel_y);
    lib_window_test_probe_button(3, 0);
    lib_test_assert(kvm_window_test_last_mouse.data.mouse.buttons == (LIB_MOUSE_BUTTON_MIDDLE | LIB_MOUSE_BUTTON_X1));
}

static void kvm_window_test_flush_raw_packet(kvm_window_state *c)
{
    lib_window_test_probe_packet(2, LIB_WINDOW_TEST_RELATIVE, 4, -2);
    kvm_window_flush_mouse(c);
}

static void kvm_window_test_check_raw_delivery(kvm_window *window, kvm_window_state *c)
{
    /* Legacy coordinates never deliver motion; raw input is the one entry. */
    lib_u32 before=kvm_window_test_events, reads_before=lib_window_test_host.raw_reads;
    lib_window_test_probe_legacy();
    lib_test_assert(kvm_window_test_events==before && lib_window_test_host.raw_reads==reads_before);
    kvm_window_test_flush_raw_packet(c);
    lib_test_assert(kvm_window_test_events==before+1 && lib_window_test_host.raw_reads==reads_before+1);
    lib_window_test_probe_measure(1280, 960);
    kvm_window_test_flush_raw_packet(c);
    lib_test_assert(kvm_window_test_mouse_dx == 2 && kvm_window_test_mouse_dy == -1);
    c->component->content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    kvm_window_test_flush_raw_packet(c);
    lib_test_assert(kvm_window_test_mouse_dx == 4 && kvm_window_test_mouse_dy == -2);
    c->component->content_policy = KVM_TYPES_WINDOW_CONTENT_SCALE;
    lib_window_test_probe_measure(640, 480);
    kvm_window_test_check_button_and_wheel_order(c);
    /* Clipping loss is detected on the next raw packet; no later content. */
    lib_window_test_host.clipped.right+=100;
    lib_window_test_probe_packet(2, LIB_WINDOW_TEST_RELATIVE, 4, -2);
    lib_test_assert(!lib_window_test_probe_captured() && lib_window_test_probe_bound()==0 && !kvm_window_test_last_mouse.data.mouse.buttons);
    before=kvm_window_test_events;
    lib_window_test_probe_packet(2, LIB_WINDOW_TEST_RELATIVE, 4, -2);
    lib_test_assert(kvm_window_test_events==before);
    lib_test_assert(lib_window_capture(c->window)==0);
    lib_window_test_probe_unfocus(LIB_TRUE);
    lib_test_assert(!lib_window_test_probe_captured());
    lib_test_assert(lib_window_capture(c->window)==0);
    c->mode.fullscreen = LIB_TRUE;
    lib_window_test_probe_unfocus(LIB_FALSE);
    lib_window_test_probe_unfocus(LIB_TRUE);
    lib_test_assert(lib_window_test_probe_captured() && !window->keep_mouse_capture_on_unfocus);
    c->mode.fullscreen = LIB_FALSE;
    lib_window_test_probe_unfocus(LIB_FALSE);
    lib_test_assert(!lib_window_test_probe_captured());
    lib_test_assert(lib_window_capture(c->window)==0);
    window->keep_mouse_capture_on_unfocus = LIB_TRUE;
    lib_window_test_probe_button(0, 2);
    lib_test_assert(kvm_window_test_last_mouse.data.mouse.double_click);
    before = kvm_window_test_events;
    c->motion.valid = LIB_TRUE;
    lib_u32 resets = kvm_window_test_input_resets;
    lib_window_test_probe_unfocus(LIB_FALSE);
    lib_window_test_probe_unfocus(LIB_TRUE);
    lib_test_assert(lib_window_test_probe_captured() && lib_window_test_probe_owner() == 1 && lib_window_test_probe_bound());
    lib_test_assert(!c->mouse_buttons && !c->motion.valid && !kvm_window_test_last_mouse.data.mouse.double_click);
    lib_test_assert(kvm_window_test_events == before + 1u && kvm_window_test_input_resets == resets + 2u);
    lib_window_test_probe_set_owner(2);
    lib_window_test_probe_loss();
    lib_test_assert(!lib_window_test_probe_captured() && lib_window_test_probe_owner() == 2 && !lib_window_test_probe_bound());
    lib_window_test_probe_set_owner(0);
    before = kvm_window_test_events;
    lib_test_assert(lib_window_capture(c->window)==0);
    lib_window_test_host.raw_read_ok=0;
    lib_window_test_probe_packet(2, LIB_WINDOW_TEST_RELATIVE, 4, -2);
    lib_test_assert(!lib_window_test_probe_captured() && kvm_window_test_events==before);
    lib_window_test_host.raw_read_ok=1;
    lib_test_assert(lib_window_capture(c->window)==0);
    lib_window_test_probe_short_record();
    lib_test_assert(lib_window_release(c->window)==0);
}

static void kvm_window_test_expect_motion(kvm_window_state *c, lib_u32 device, lib_window_test_coordinates kind,
    lib_i32 x, lib_i32 y, lib_i32 dx, lib_i32 dy)
{
    lib_u32 before = kvm_window_test_events;
    lib_window_test_probe_packet(device, kind, x, y);
    kvm_window_flush_mouse(c);
    lib_test_assert(lib_window_test_probe_captured() && kvm_window_test_events == before + (dx || dy));
    if (dx || dy) lib_test_assert(kvm_window_test_mouse_dx == dx && kvm_window_test_mouse_dy == dy);
}

static void kvm_window_test_check_absolute_motion(kvm_window_state *c)
{
    lib_window_test_host.desktop = (lib_window_test_point){65535,65535};
    lib_window_test_probe_measure(640, 480);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_DESKTOP, 40209, 30969, 0, 0);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_DESKTOP, 40209, 30969, 0, 0);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_DESKTOP, 40072, 30969, -137, 0);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_DESKTOP, 39936, 30969, -136, 0);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_DESKTOP, 39936, 30969, 0, 0);
    lib_window_test_probe_measure(320, 240);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_DESKTOP, 39946, 30959, 20, -20);
    /* Device, absolute coordinate space and desktop size changes cannot jump. */
    lib_window_test_probe_measure(640, 480);
    kvm_window_test_expect_motion(c, 2, LIB_WINDOW_TEST_DESKTOP, 100, 30959, 0, 0);
    kvm_window_test_expect_motion(c, 2, LIB_WINDOW_TEST_ABSOLUTE, 500, 30959, 0, 0);
    lib_window_test_host.desktop = (lib_window_test_point){1920,1080};
    kvm_window_test_expect_motion(c, 2, LIB_WINDOW_TEST_ABSOLUTE, 32768, 32768, 0, 0);
    kvm_window_test_expect_motion(c, 2, LIB_WINDOW_TEST_ABSOLUTE, 65535, 65535, 960, 540);
    lib_u32 before = kvm_window_test_events;
    lib_window_test_probe_packet(2, LIB_WINDOW_TEST_ABSOLUTE, 65536, 65535);
    lib_test_assert(!lib_window_test_probe_captured() && kvm_window_test_events == before);
    lib_test_assert(lib_window_capture(c->window) == LIB_STATUS_OK);
    kvm_window_test_expect_motion(c, 2, LIB_WINDOW_TEST_ABSOLUTE, 65535, 65535, 0, 0);
    lib_window_test_host.client.right = 320;
    lib_window_test_host.origin.x = 100;
    lib_window_test_probe_move();
    lib_window_test_probe_measure(320, 480);
    kvm_window_test_expect_motion(c, 2, LIB_WINDOW_TEST_ABSOLUTE, 100, 65535, 0, 0);
    kvm_window_drop_capture(c);
    lib_test_assert(!lib_window_test_probe_captured() && !lib_window_test_probe_bound());
    lib_test_assert(lib_window_capture(c->window) == LIB_STATUS_OK);
    kvm_window_test_expect_motion(c, 2, LIB_WINDOW_TEST_ABSOLUTE, 30000, 65535, 0, 0);
    lib_window_test_probe_measure(640, 480);
    kvm_window_test_expect_motion(c, 2, LIB_WINDOW_TEST_RELATIVE, 4, -2, 4, -2);
}

static void kvm_window_test_check_raw_motion(kvm_window *window, kvm_window_state *c, kvm_window_test_ack_probe *ack)
{
    lib_window_test_host.release_ok = lib_window_test_host.clip_ok = 1;
    lib_window_test_host.client = (lib_window_rect){0,0,640,480};
    lib_window_test_host.origin = (lib_window_test_point){-900,80};
    kvm_base_component_options options = {0};
    kvm_base_component_delivery callbacks = {.input_sink=kvm_window_test_input,.input_context=ack,.failure_sink=kvm_window_test_failure};
    lib_test_assert(kvm_base_component_initialize(&window->base, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_window_test_join, kvm_window_test_dispose)==0);
    window->content_policy = KVM_TYPES_WINDOW_CONTENT_SCALE;
    *c = (kvm_window_state){.component = window};
    kvm_window_test_attach(c);
    lib_window_test_probe_measure(640, 480);
    lib_window_test_probe_frame(640, 480);
    lib_test_assert(lib_window_capture(c->window) == LIB_STATUS_OK && lib_window_test_probe_bound());
    /* Relative packets continue even at a clipped pointer edge, without warps. */
    lib_i32 total = 0;
    for (lib_u32 i = 0; i < 100; ++i) {
        kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_RELATIVE, 20, -10, 20, -10);
        total += kvm_window_test_mouse_dx;
    }
    lib_test_assert(total == 2000);
    lib_window_test_probe_measure(1280, 960);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_RELATIVE, 1, 0, 0, 0);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_RELATIVE, 1, 0, 1, 0);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_RELATIVE, -1, 0, 0, 0);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_RELATIVE, -1, 0, -1, 0);
    kvm_window_test_check_absolute_motion(c);
    kvm_window_test_check_raw_delivery(window, c);

    /* Clipping to a smaller RDP desktop must not scale the data. */
    lib_window_test_host.clip_to_desktop = LIB_TRUE;
    lib_window_test_host.client = (lib_window_rect){0,0,1280,960};
    lib_window_test_host.origin = (lib_window_test_point){100,100};
    lib_window_test_probe_frame(1280, 960);
    lib_window_test_probe_measure(1280, 960);
    lib_test_assert(lib_window_capture(c->window) == LIB_STATUS_OK);
    lib_test_assert(lib_window_test_host.clipped.right == 600 && lib_window_test_host.clipped.bottom == 500);
    kvm_window_test_expect_motion(c, 1, LIB_WINDOW_TEST_RELATIVE, 2, 0, 2, 0);
    lib_test_assert(lib_window_release(c->window) == LIB_STATUS_OK);
    lib_window_test_host.clip_to_desktop = LIB_FALSE;
}

int main(int argc, char **argv)
{
    kvm_base_component_delivery callbacks = { .input_sink = kvm_window_test_input, .failure_sink = kvm_window_test_failure };
    kvm_window_options lifetime_options = {0};
    kvm_window *instance = LIB_NULL;
    if (argc == 2) {
        lib_window_test_probe_lifetime((lib_u32)(argv[1][0] - '0'));
        (void)kvm_window_create(&lifetime_options, &callbacks, "", LIB_FALSE, &instance);
        (void)kvm_window_destroy(instance);
        return 90;
    }
    lib_test_assert(kvm_window_create(&lifetime_options, &callbacks, "", LIB_FALSE, &instance) == LIB_STATUS_IO_ERROR);
    lib_test_assert(instance == LIB_NULL && lib_window_test_host.closed_handles == 3u);
    lib_window_test_probe_lifetime(5);
    lib_test_assert(kvm_window_create(&lifetime_options, &callbacks, "", LIB_FALSE, &instance) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_destroy(instance) == LIB_STATUS_IO_ERROR && lib_window_test_host.closed_handles == 6u);
    /* Ready, stop and thread failures close only the preceding handles. */
    for (lib_u32 fault = 6u; fault <= 8u; ++fault) {
        lib_u32 closed = lib_window_test_host.closed_handles;
        lib_window_test_probe_lifetime(fault);
        lib_test_assert(kvm_window_create(&lifetime_options, &callbacks, "", LIB_FALSE, &instance) == LIB_STATUS_IO_ERROR);
        lib_test_assert(!instance && lib_window_test_host.closed_handles == closed + fault - 6u);
    }
    lib_window_test_probe_lifetime(9u);
    lib_test_assert(kvm_window_create(&lifetime_options, &callbacks, "", LIB_FALSE, &instance) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(!instance && lib_window_test_host.closed_handles == 9u);
    lib_window_test_probe_lifetime(0);
    kvm_window_test_check_sizing_policy();
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_window_frame_storage),
        kvm_base_window_frame_retire, &kvm_window_test_frames) == LIB_STATUS_OK);
    lib_window_test_probe_title();
    kvm_window_test_check_unknown_control();
    lib_window_test_probe_cleanup();
    static kvm_window window;
    static kvm_window_state c;
    kvm_window_test_ack_probe ack;
    static kvm_types_window_frame_storage cursor_frame;
    kvm_window_test_check_capture_bounds(&window, &c, &ack);
    kvm_window_test_check_blink_and_controls(&window, &c, &ack, &cursor_frame);
    kvm_window_test_check_raw_motion(&window, &c, &ack);
    lib_window_test_probe_registration();
    lib_test_assert(kvm_base_component_destroy(&window.base) == LIB_STATUS_OK);
    kvm_window_test_check_fullscreen(KVM_TYPES_WINDOW_CONTENT_SCALE, LIB_TRUE);
    kvm_window_test_check_fullscreen(KVM_TYPES_WINDOW_CONTENT_ADAPTIVE, LIB_TRUE);
    kvm_window_test_check_fullscreen(KVM_TYPES_WINDOW_CONTENT_SCALE, LIB_FALSE);
    kvm_window_test_check_fullscreen(KVM_TYPES_WINDOW_CONTENT_ADAPTIVE, LIB_FALSE);
    kvm_window_test_check_ack_dispatch();
    kvm_window_test_check_surface_damage();
    kvm_window_test_check_adaptive_drag();
    kvm_window_test_check_split_paint();
    kvm_base_frame_exchange_destroy(kvm_window_test_frames);
    kvm_base_window_frame_release(&cursor_frame);
    return 0;
}
