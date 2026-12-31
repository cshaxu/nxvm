#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "probe.h"
#include "emulator/machine/machine_interface.h"
#include "kvm/window/window_interface.h"
#include "lib/types/win32/clock_interface.h"

typedef struct app_default_test_diagnostic_linear_session {
    app_default_test_diagnostic_linear_linear_surface *surface;
    emulator_machine *machine;
    kvm_window *window;
    kvm_base_frame_exchange *frames;
    emulator_machine_executor_callback callback;
    void *context;
    HANDLE wake, published, ack;
    lib_u32 sequence;
    lib_u64 delivered;
    lib_bool ready, full;
} app_default_test_diagnostic_linear_session;

static lib_u64 app_default_test_diagnostic_linear_now(void)
{
    LARGE_INTEGER t;
    lib_test_assert(QueryPerformanceCounter(&t));
    return (lib_u64)t.QuadPart;
}

static void app_default_test_diagnostic_linear_wait_event(HANDLE event)
{
    lib_test_assert(WaitForSingleObject(event, 5000u) == WAIT_OBJECT_0);
}

static lib_bool app_default_test_diagnostic_linear_reset(void *owner)
{
    app_default_test_diagnostic_linear_session *s = owner;
    s->ready = LIB_TRUE;
    return LIB_TRUE;
}

static void app_default_test_diagnostic_linear_notify(void *owner)
{
    app_default_test_diagnostic_linear_session *s = owner;
    lib_test_assert(SetEvent(s->wake));
}

static void app_default_test_diagnostic_linear_heartbeat(void *owner, lib_bool enabled)
{
    if (enabled) app_default_test_diagnostic_linear_notify(owner);
}

static void app_default_test_diagnostic_linear_install(void *owner, emulator_machine_executor_callback callback, void *context)
{
    app_default_test_diagnostic_linear_session *s = owner;
    s->callback = callback;
    s->context = context;
}

static lib_bool app_default_test_diagnostic_linear_run(void *owner)
{
    app_default_test_diagnostic_linear_session *s = owner;
    DWORD result = WaitForSingleObject(s->wake, 1000u);
    lib_test_assert(result == WAIT_OBJECT_0 || result == WAIT_TIMEOUT);
    s->callback(s->context);
    return LIB_TRUE;
}

static void app_default_test_diagnostic_linear_deliver(void *owner, const kvm_types_input_event *event)
{
    app_default_test_diagnostic_linear_session *s = owner;
    lib_test_assert(event->type == KVM_TYPES_EVENT_KEY && event->data.key.pressed);
    s->delivered = app_default_test_diagnostic_linear_now();
    s->full = event->data.key.scalar == 'F';
    s->surface->pixels[40960] ^= 0xffu;
    app_default_test_diagnostic_linear_linear_damage(s->surface, 40960u, 1u);
    s->ready = LIB_TRUE;
}

static lib_status app_default_test_diagnostic_linear_copy(void *owner, kvm_types_window_frame_storage *writer,
    lib_bool *produced)
{
    app_default_test_diagnostic_linear_session *s = owner;
    lib_u32 changed;
    *produced = s->ready;
    s->ready = LIB_FALSE;
    if (!*produced) return LIB_STATUS_OK;
    return app_default_test_diagnostic_linear_linear_copy(s->surface, writer, s->full, &changed);
}

static void app_default_test_diagnostic_linear_publish(void *owner, lib_u32 sequence, lib_bool graphics, lib_u32 generation)
{
    app_default_test_diagnostic_linear_session *s = owner;
    lib_test_assert(graphics && sequence == s->sequence + 1u && generation);
    s->sequence = sequence;
    lib_test_assert(kvm_window_publish_frame(s->window,
        s->frames) == LIB_STATUS_OK);
    lib_test_assert(SetEvent(s->published));
}

static lib_bool app_default_test_diagnostic_linear_sink(void *owner, const kvm_types_input_event *event)
{
    app_default_test_diagnostic_linear_session *s = owner;
    if (event->type == KVM_TYPES_EVENT_ACK) lib_test_assert(SetEvent(s->ack));
    return LIB_TRUE;
}

static void app_default_test_diagnostic_linear_failure(void *owner, lib_u64 identity, lib_status status)
{
    (void)owner;
    (void)identity;
    lib_test_assert(status == LIB_STATUS_OK);
}

static void app_default_test_diagnostic_linear_consume(app_default_test_diagnostic_linear_session *s)
{
    app_default_test_diagnostic_linear_wait_event(s->published);
    lib_test_assert(kvm_window_request_ack(s->window) == LIB_STATUS_OK);
    app_default_test_diagnostic_linear_wait_event(s->ack);
}

static void app_default_test_diagnostic_linear_visible(const char *title, const app_default_test_diagnostic_linear_linear_surface *surface)
{
    /* ACK is a consumption barrier only. Wait separately for actual paint. */
    for (lib_u32 i = 0u; i < 40u; ++i) {
        HWND hwnd = FindWindowA(LIB_NULL, title);
        DWORD pid = 0u;
        RECT r;
        if (hwnd && GetWindowThreadProcessId(hwnd, &pid) && pid == GetCurrentProcessId() &&
            IsWindowVisible(hwnd) && GetClientRect(hwnd, &r) && r.right && r.bottom) {
            HDC dc = CreateCompatibleDC(LIB_NULL);
            BITMAPINFO info = {0};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = r.right;
            info.bmiHeader.biHeight = -r.bottom;
            info.bmiHeader.biPlanes = 1u;
            info.bmiHeader.biBitCount = 32u;
            void *bits;
            HBITMAP image = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, LIB_NULL, 0);
            lib_test_assert(dc && image && bits);
            HGDIOBJ old = SelectObject(dc, image);
            lib_test_assert(old && old != HGDI_ERROR);
            lib_test_assert(PrintWindow(hwnd, dc, PW_CLIENTONLY) && GdiFlush());
            COLORREF top = GetPixel(dc, r.right / 2, r.bottom / 160);
            COLORREF bottom = GetPixel(dc, r.right / 2, r.bottom / 2);
            lib_bool match = r.right == 640 && r.bottom == 480;
            if (i == 10u) lib_c_printf("window %ld %ld\n", r.right, r.bottom);
            if (match) {
                const lib_u32 *image_pixels = bits;
                for (lib_u32 k = 0u; k < 640u * 480u; ++k) {
                    lib_u32 expected;
                    lib_memory_copy(&expected, surface->pixels + 4u * k, 4u);
                    if ((image_pixels[k] & 0xffffffu) != (expected & 0xffffffu)) {
                        if (i == 10u) lib_c_printf("pixel %u expected %x got %x\n", k, expected, image_pixels[k]);
                        match = LIB_FALSE;
                        break;
                    }
                }
            }
            lib_test_assert(SelectObject(dc, old) == image && DeleteObject(image) && DeleteDC(dc));
            if (match && top == RGB(240,144,48) && bottom == RGB(0,0,0)) {
                lib_c_printf("paint %ld %ld %lx %lx\n", r.right, r.bottom, top, bottom);
                return;
            }
        }
        Sleep(10u);
    }
    lib_test_assert(LIB_FALSE);
}

void app_default_test_diagnostic_linear_probe_window(app_default_test_diagnostic_linear_linear_surface *surface)
{
    app_default_test_diagnostic_linear_session s = {.surface = surface};
    s.wake = CreateEventW(LIB_NULL, FALSE, FALSE, LIB_NULL);
    s.published = CreateEventW(LIB_NULL, FALSE, FALSE, LIB_NULL);
    s.ack = CreateEventW(LIB_NULL, FALSE, FALSE, LIB_NULL);
    lib_test_assert(s.wake && s.published && s.ack);
    static const char title[] = "NXVM linear display qualification";
    const kvm_window_options options = {0};
    const kvm_base_component_delivery delivery = {
        .input_context = &s, .input_sink = app_default_test_diagnostic_linear_sink, .failure_sink = app_default_test_diagnostic_linear_failure
    };
    const emulator_machine_driver driver = {
        .context = &s, .reset = app_default_test_diagnostic_linear_reset, .run = app_default_test_diagnostic_linear_run, .request_stop = app_default_test_diagnostic_linear_notify,
        .request_wake = app_default_test_diagnostic_linear_notify, .set_heartbeat = app_default_test_diagnostic_linear_heartbeat, .set_executor_callback = app_default_test_diagnostic_linear_install,
        .deliver_input = app_default_test_diagnostic_linear_deliver, .copy_frame = app_default_test_diagnostic_linear_copy
    };
    lib_test_assert(kvm_window_create(&options, &delivery, title, LIB_TRUE, &s.window) == LIB_STATUS_OK);
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    s.frames = publisher.frames;
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &s.machine) == LIB_STATUS_OK);
    emulator_machine_set_frame_sink(s.machine, app_default_test_diagnostic_linear_publish, &s);
    lib_test_assert(emulator_machine_start(s.machine));
    app_default_test_diagnostic_linear_consume(&s);
    app_default_test_diagnostic_linear_visible(title, surface);
    for (lib_u32 i = 0u; i < 64u; ++i) {
        const lib_u32 key = i % 4u == 0u || i % 4u == 3u ? 'F' : 'D';
        const kvm_types_input_event event = {.type = KVM_TYPES_EVENT_KEY, .data.key.pressed = LIB_TRUE, .data.key.scalar = key};
        const lib_u64 start = app_default_test_diagnostic_linear_now();
        lib_test_assert(emulator_machine_enqueue_input(s.machine, &event) == LIB_STATUS_OK);
        app_default_test_diagnostic_linear_consume(&s);
        lib_test_assert(s.sequence == i + 2u);
        lib_c_printf("input,%u,%llu,%llu\n", key, s.delivered - start, app_default_test_diagnostic_linear_now() - start);
    }
    /* Publish an odd burst without waiting for the consumer. The final
     * client image must include the new pixel even if frames coalesced. */
    for (lib_u32 i = 0u; i < 17u; ++i) {
        const kvm_types_input_event event = {.type = KVM_TYPES_EVENT_KEY, .data.key.pressed = LIB_TRUE, .data.key.scalar = 'D'};
        lib_test_assert(emulator_machine_enqueue_input(s.machine, &event) == LIB_STATUS_OK);
        app_default_test_diagnostic_linear_wait_event(s.published);
    }
    lib_test_assert(kvm_window_request_ack(s.window) == LIB_STATUS_OK);
    app_default_test_diagnostic_linear_wait_event(s.ack);
    lib_test_assert(s.sequence == 82u && surface->pixels[40960] == 0xffu);
    app_default_test_diagnostic_linear_visible(title, surface);
    lib_test_assert(emulator_machine_shutdown(s.machine) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_destroy(s.window) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(s.machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(CloseHandle(s.wake) && CloseHandle(s.published) && CloseHandle(s.ack));
}
