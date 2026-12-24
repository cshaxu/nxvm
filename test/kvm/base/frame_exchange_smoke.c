#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/frame_exchange_interface.h"
#include "lib/base/sync_interface.h"

static lib_u32 kvm_base_test_allocation, kvm_base_test_fail_at, kvm_base_test_live_allocations;
static lib_bool kvm_base_test_fail_mutex;
static lib_status kvm_base_test_create_mutex(lib_base_sync_mutex **out_mutex)
{
    if (!kvm_base_test_fail_mutex) return lib_base_sync_mutex_create(out_mutex);
    *out_mutex = LIB_NULL;
    return LIB_STATUS_IO_ERROR;
}
static void *kvm_base_test_allocate_frame(lib_size count, lib_size size)
{
    if (++kvm_base_test_allocation == kvm_base_test_fail_at) return LIB_NULL;
    void *memory = lib_allocate_zero(count, size);
    if (memory != LIB_NULL) ++kvm_base_test_live_allocations;
    return memory;
}
static void kvm_base_test_release_frame(void *memory)
{
    if (memory != LIB_NULL) { lib_test_assert(kvm_base_test_live_allocations > 0u); --kvm_base_test_live_allocations; }
    lib_release(memory);
}
#define lib_allocate_zero kvm_base_test_allocate_frame
#define lib_release kvm_base_test_release_frame
#define lib_base_sync_mutex_create kvm_base_test_create_mutex
#include "kvm/base/frame_exchange.c"
#undef lib_base_sync_mutex_create
#undef lib_allocate_zero
#undef lib_release

typedef struct kvm_base_test_frame { lib_u32 serial, complement; } kvm_base_test_frame;

static void kvm_base_test_publish(kvm_base_frame_exchange *exchange, lib_u32 serial)
{
    kvm_base_test_frame *frame = kvm_base_frame_exchange_writer(exchange);
    lib_test_assert(frame != LIB_NULL);
    frame->serial = serial;
    frame->complement = ~serial;
    kvm_base_frame_exchange_publish(exchange);
}

static void kvm_base_test_check(const kvm_base_test_frame *frame, lib_u32 serial)
{
    lib_test_assert(frame != LIB_NULL && frame->serial == serial &&
        frame->complement == ~serial);
}

typedef struct kvm_base_test_latest_check { lib_u32 serial; lib_bool matched; } kvm_base_test_latest_check;

static void kvm_base_test_check_latest(void *opaque, const void *frame)
{
    kvm_base_test_latest_check *check_context = opaque;
    kvm_base_test_check((const kvm_base_test_frame *)frame, check_context->serial);
    check_context->matched = LIB_TRUE;
}

static lib_bool kvm_base_test_latest_is(kvm_base_frame_exchange *exchange, lib_u32 serial)
{
    kvm_base_test_latest_check check_context = { serial, LIB_FALSE };
    return kvm_base_frame_exchange_observe_latest(exchange, kvm_base_test_check_latest,
        &check_context) && check_context.matched;
}

static void kvm_base_test_check_latest_at_least(void *opaque, const void *frame)
{
    kvm_base_test_latest_check *check_context = opaque;
    const kvm_base_test_frame *latest = frame;
    lib_test_assert(latest->serial >= check_context->serial);
    kvm_base_test_check(latest, latest->serial);
    check_context->matched = LIB_TRUE;
}

static void kvm_base_test_exercise(void)
{
    kvm_base_frame_exchange *exchange = LIB_NULL;
    const kvm_base_test_frame *processing, *displayed;
    void *slots[4] = { 0 };
    lib_u32 count = 0u;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_base_test_frame), LIB_NULL,
        &exchange) == LIB_STATUS_OK);
    lib_u32 initial_allocations = kvm_base_test_allocation;
    lib_test_assert(kvm_base_frame_exchange_take(exchange, LIB_NULL) == LIB_NULL);
    lib_test_assert(!kvm_base_frame_exchange_observe_latest(exchange, kvm_base_test_check_latest, LIB_NULL));
    kvm_base_test_publish(exchange, 1u);
    displayed = kvm_base_frame_exchange_take(exchange, LIB_NULL);
    kvm_base_test_check(displayed, 1u);
    kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
    {
        kvm_base_test_frame *writer = kvm_base_frame_exchange_writer(exchange);
        lib_test_assert(writer != displayed);
        writer->serial = 999u;
        kvm_base_test_check(displayed, 1u);
        kvm_base_frame_exchange_redraw(exchange);
        kvm_base_frame_exchange_redraw(exchange);
        lib_test_assert(kvm_base_frame_exchange_take(exchange, LIB_NULL) == displayed);
        /* Activation racing an in-flight output retains one pending redraw. */
        kvm_base_frame_exchange_redraw(exchange);
        kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
        lib_test_assert(kvm_base_frame_exchange_take(exchange, LIB_NULL) == displayed);
        kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
        lib_test_assert(kvm_base_frame_exchange_take(exchange, LIB_NULL) == LIB_NULL);
    }
    kvm_base_test_publish(exchange, 2u);
    const void *previous;
    processing = kvm_base_frame_exchange_take(exchange, &previous);
    lib_test_assert(previous == displayed);
    kvm_base_test_check(processing, 2u);
    lib_test_assert(kvm_base_frame_exchange_take(exchange, LIB_NULL) == LIB_NULL);
    /* A stalled consumer cannot prevent publication or mutate held inputs.
     * Record distinct writer addresses rather than merely checking values. */
    for (lib_u32 serial = 3u; serial < 10003u; ++serial) {
        void *writer = kvm_base_frame_exchange_writer(exchange);
        lib_u32 i;
        lib_test_assert(writer != processing && writer != displayed);
        for (i = 0u; i < count && slots[i] != writer; ++i) {}
        if (i == count) { lib_test_assert(count < 2u); slots[count++] = writer; }
        kvm_base_test_publish(exchange, serial);
        kvm_base_test_check(processing, 2u);
        kvm_base_test_check(displayed, 1u);
        lib_test_assert(kvm_base_test_latest_is(exchange, serial));
    }
    lib_test_assert(count == 2u);
    /* Failed old output must never replace the newer pending publication. */
    kvm_base_frame_exchange_redraw(exchange);
    kvm_base_frame_exchange_finish(exchange, LIB_FALSE);
    processing = kvm_base_frame_exchange_take(exchange, &previous);
    lib_test_assert(previous == displayed);
    kvm_base_test_check(displayed, 1u);
    kvm_base_test_check(processing, 10002u);
    kvm_base_frame_exchange_finish(exchange, LIB_FALSE);
    lib_test_assert(kvm_base_frame_exchange_take(exchange, LIB_NULL) == processing);
    kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
    lib_test_assert(kvm_base_frame_exchange_take(exchange, LIB_NULL) == LIB_NULL);
    kvm_base_frame_exchange_detach(exchange);
    kvm_base_test_check(kvm_base_frame_exchange_take(exchange, LIB_NULL), 10002u);
    /* Invalidating a run cannot write into an in-flight immutable input or
     * requeue it when that consumer finishes. */
    kvm_base_frame_exchange_invalidate(exchange);
    kvm_base_frame_exchange_redraw(exchange);
    kvm_base_test_check(processing, 10002u);
    lib_test_assert(!kvm_base_frame_exchange_observe_latest(exchange, kvm_base_test_check_latest, LIB_NULL));
    kvm_base_frame_exchange_finish(exchange, LIB_FALSE);
    lib_test_assert(kvm_base_frame_exchange_take(exchange, LIB_NULL) == LIB_NULL);
    kvm_base_test_publish(exchange, 10003u);
    kvm_base_test_check(kvm_base_frame_exchange_take(exchange, LIB_NULL), 10003u);
    kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
    kvm_base_frame_exchange_detach(exchange);
    lib_test_assert(kvm_base_test_allocation == initial_allocations);
    kvm_base_frame_exchange_destroy(exchange);
}

typedef struct kvm_base_test_concurrent_test {
    kvm_base_frame_exchange *exchange;
    lib_base_sync_event *held, *produced;
} kvm_base_test_concurrent_test;

static void kvm_base_test_produce(void *context, const lib_base_sync_task *task)
{
    kvm_base_test_concurrent_test *test = context;
    (void)task;
    lib_test_assert(lib_base_sync_event_wait(test->held, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    for (lib_u32 serial = 3u; serial <= 100000u; ++serial)
        kvm_base_test_publish(test->exchange, serial);
    lib_test_assert(lib_base_sync_event_signal(test->produced) == LIB_STATUS_OK);
}

static void kvm_base_test_concurrent_exchange(void)
{
    kvm_base_test_concurrent_test test = { 0 };
    lib_base_sync_task *producer;
    const kvm_base_test_frame *displayed, *processing;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_base_test_frame), LIB_NULL,
        &test.exchange) == LIB_STATUS_OK);
    lib_u32 initial_allocations = kvm_base_test_allocation;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &test.held) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &test.produced) == LIB_STATUS_OK);
    kvm_base_test_publish(test.exchange, 1u);
    displayed = kvm_base_frame_exchange_take(test.exchange, LIB_NULL);
    kvm_base_frame_exchange_finish(test.exchange, LIB_TRUE);
    kvm_base_test_publish(test.exchange, 2u);
    processing = kvm_base_frame_exchange_take(test.exchange, LIB_NULL);
    lib_test_assert(lib_base_sync_task_create(kvm_base_test_produce, &test, &producer) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(test.held) == LIB_STATUS_OK);
    /* Actual concurrent reads, while the producer repeatedly overwrites the
     * pending slot. No consumer progress is required to complete production. */
    lib_base_sync_wait_result result;
    do {
        kvm_base_test_check(processing, 2u);
        kvm_base_test_check(displayed, 1u);
        result = lib_base_sync_event_wait(test.produced, 0u);
    } while (result == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_test_assert(result == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_task_destroy(producer) == LIB_STATUS_OK);
    kvm_base_frame_exchange_finish(test.exchange, LIB_TRUE);
    kvm_base_test_check(kvm_base_frame_exchange_take(test.exchange, LIB_NULL), 100000u);
    kvm_base_frame_exchange_finish(test.exchange, LIB_TRUE);
    lib_base_sync_event_destroy(test.held);
    lib_base_sync_event_destroy(test.produced);
    lib_test_assert(kvm_base_test_allocation == initial_allocations);
    kvm_base_frame_exchange_destroy(test.exchange);
}

/* Both sides progress: publication races take/finish, with a checkpoint every
 * 32 frames to guarantee consumer turnover even on a single-core scheduler.
 * These test barriers do not replace the stalled-consumer test above. */
static void kvm_base_test_produce_turnover(void *context, const lib_base_sync_task *task)
{
    kvm_base_test_concurrent_test *test = context;
    (void)task;
    for (lib_u32 serial = 1u; serial <= 32000u; ++serial) {
        kvm_base_test_publish(test->exchange, serial);
        lib_test_assert(lib_base_sync_event_signal(test->produced) == LIB_STATUS_OK);
        if (serial % 32u == 0u)
            lib_test_assert(lib_base_sync_event_wait(test->held, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    }
}

static void kvm_base_test_concurrent_turnover(void)
{
    kvm_base_test_concurrent_test test = { 0 };
    lib_base_sync_task *producer;
    const kvm_base_test_frame *displayed = LIB_NULL;
    lib_u32 last = 0u, displayed_serial = 0u, checkpoint = 0u, consumed = 0u;
    lib_bool previous_failed = LIB_FALSE;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_base_test_frame), LIB_NULL,
        &test.exchange) == LIB_STATUS_OK);
    lib_u32 initial_allocations = kvm_base_test_allocation;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &test.held) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &test.produced) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(kvm_base_test_produce_turnover, &test, &producer) == LIB_STATUS_OK);
    while (last < 32000u) {
        const kvm_base_test_frame *processing = kvm_base_frame_exchange_take(test.exchange, LIB_NULL);
        if (processing == LIB_NULL) {
            lib_test_assert(lib_base_sync_event_wait(test.produced, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
            continue;
        }
        lib_u32 serial = processing->serial;
        ++consumed;
        lib_bool success = previous_failed || serial == 32000u || consumed % 17u != 0u;
        lib_test_assert(serial > last || (previous_failed && serial == last));
        kvm_base_test_check(processing, serial);
        if (displayed != LIB_NULL) {
            lib_test_assert(displayed != processing);
            kvm_base_test_check(displayed, displayed_serial);
        }
        /* Observation is synchronous and bounded; it never exposes the
         * exchange lock or extends the frame lifetime. */
        kvm_base_test_latest_check latest = { serial, LIB_FALSE };
        lib_test_assert(kvm_base_frame_exchange_observe_latest(test.exchange,
            kvm_base_test_check_latest_at_least, &latest) && latest.matched);
        kvm_base_test_check(processing, serial);
        if (displayed != LIB_NULL) kvm_base_test_check(displayed, displayed_serial);
        kvm_base_frame_exchange_finish(test.exchange, success);
        if (success) {
            displayed = processing;
            displayed_serial = serial;
        }
        last = serial;
        previous_failed = !success;
        if (serial % 32u == 0u && serial != checkpoint) {
            checkpoint = serial;
            lib_test_assert(lib_base_sync_event_signal(test.held) == LIB_STATUS_OK);
        }
    }
    lib_test_assert(consumed >= 1000u);
    lib_test_assert(lib_base_sync_task_destroy(producer) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_frame_exchange_take(test.exchange, LIB_NULL) == LIB_NULL);
    kvm_base_frame_exchange_detach(test.exchange);
    kvm_base_test_check(kvm_base_frame_exchange_take(test.exchange, LIB_NULL), 32000u);
    kvm_base_frame_exchange_finish(test.exchange, LIB_TRUE);
    lib_base_sync_event_destroy(test.held);
    lib_base_sync_event_destroy(test.produced);
    lib_test_assert(kvm_base_test_allocation == initial_allocations);
    kvm_base_frame_exchange_destroy(test.exchange);
}

/* Keep two distinct displayed and two distinct processing slots while the
 * producer advances. A secondary view points inside its primary frame. */
static void kvm_base_test_stalled_pair(lib_bool secondary_first)
{
    kvm_base_frame_exchange *primary, *secondary;
    lib_test_assert(kvm_base_frame_exchange_create_pair(sizeof(kvm_base_test_frame), LIB_NULL, &primary,
        sizeof(lib_u32), LIB_NULL, &secondary) == LIB_STATUS_OK);
    kvm_base_frame_exchange *first = secondary_first ? secondary : primary;
    kvm_base_frame_exchange *second = secondary_first ? primary : secondary;
    const lib_u32 *held_frames[4];
    const void *previous;
    void *last = LIB_NULL;
    for (lib_u32 i = 0; i < 10000u; ++i) {
        kvm_base_test_frame *slot = kvm_base_frame_exchange_writer(primary);
        lib_test_assert(slot && slot != last);
        last = slot;
        slot->serial = i;
        slot->complement = ~i;
        kvm_base_frame_exchange_publish_pair(primary, &slot->complement, LIB_TRUE);
        if (i < 4u) {
            kvm_base_frame_exchange *reader = i % 2u ? second : first;
            held_frames[i] = kvm_base_frame_exchange_take(reader, &previous);
            lib_test_assert(held_frames[i] == (reader == primary ? &slot->serial : &slot->complement));
            if (i < 2u) kvm_base_frame_exchange_finish(reader, LIB_TRUE);
            else lib_test_assert(previous == held_frames[i - 2u]);
        } else {
            for (lib_u32 j = 0; j < 4u; ++j)
                lib_test_assert(*held_frames[j] == (j % 2u == secondary_first ? j : ~j));
        }
    }
    kvm_base_frame_exchange_finish(first, LIB_FALSE);
    kvm_base_frame_exchange_finish(second, LIB_TRUE);
    kvm_base_test_check(kvm_base_frame_exchange_take(primary, LIB_NULL), 9999u);
    const lib_u32 *value = kvm_base_frame_exchange_take(secondary, LIB_NULL);
    lib_test_assert(value && *value == ~9999u);
    kvm_base_frame_exchange_invalidate(primary);
    lib_test_assert(*value == ~9999u);
    kvm_base_frame_exchange_finish(first, LIB_FALSE);
    kvm_base_frame_exchange_finish(second, LIB_TRUE);
    kvm_base_frame_exchange_redraw(first);
    kvm_base_frame_exchange_redraw(second);
    lib_test_assert(!kvm_base_frame_exchange_take(first, LIB_NULL));
    lib_test_assert(!kvm_base_frame_exchange_take(second, LIB_NULL));
    kvm_base_test_frame *writer = kvm_base_frame_exchange_writer(primary);
    kvm_base_frame_exchange_publish_pair(primary, &writer->complement, LIB_TRUE);
    lib_test_assert(kvm_base_frame_exchange_take(second, &previous) && !previous);
    lib_test_assert(kvm_base_frame_exchange_take(first, &previous) && !previous);
    kvm_base_frame_exchange_detach(first);
    kvm_base_frame_exchange_finish(second, LIB_TRUE);
    kvm_base_frame_exchange_redraw(second);
    const void *redraw = kvm_base_frame_exchange_take(second, &previous);
    lib_test_assert(redraw && redraw == previous);
    kvm_base_frame_exchange_finish(second, LIB_TRUE);
    kvm_base_frame_exchange_destroy(primary);
}

int main(void)
{
    kvm_base_frame_exchange *exchange = (kvm_base_frame_exchange *)1;
    lib_test_assert(kvm_base_frame_exchange_create(1u, LIB_NULL, LIB_NULL) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_frame_exchange_create(0u, LIB_NULL, &exchange) ==
        LIB_STATUS_INVALID_ARGUMENT && exchange == LIB_NULL);
    kvm_base_frame_exchange_destroy(LIB_NULL);
    for (kvm_base_test_fail_at = 1u; kvm_base_test_fail_at <= 5u; ++kvm_base_test_fail_at) {
        kvm_base_test_allocation = 0u;
        lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_base_test_frame), LIB_NULL, &exchange) ==
            LIB_STATUS_NO_MEMORY);
        lib_test_assert(exchange == LIB_NULL && kvm_base_test_live_allocations == 0u);
    }
    for (kvm_base_test_fail_at = 1u; kvm_base_test_fail_at <= 12u; ++kvm_base_test_fail_at) {
        kvm_base_frame_exchange *secondary;
        kvm_base_test_allocation = 0u;
        lib_test_assert(kvm_base_frame_exchange_create_pair(sizeof(kvm_base_test_frame), LIB_NULL, &exchange,
            sizeof(lib_u32), LIB_NULL, &secondary) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(!exchange && !secondary && !kvm_base_test_live_allocations);
    }
    kvm_base_test_fail_at = 0u;
    kvm_base_test_fail_mutex = LIB_TRUE;
    exchange = (kvm_base_frame_exchange *)1;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_base_test_frame), LIB_NULL, &exchange) ==
        LIB_STATUS_IO_ERROR);
    lib_test_assert(exchange == LIB_NULL && kvm_base_test_live_allocations == 0u);
    kvm_base_test_fail_mutex = LIB_FALSE;
    kvm_base_test_exercise();
    kvm_base_test_stalled_pair(LIB_FALSE);
    kvm_base_test_stalled_pair(LIB_TRUE);
    kvm_base_test_concurrent_exchange();
    kvm_base_test_concurrent_turnover();
    lib_test_assert(kvm_base_test_live_allocations == 0u);
    return 0;
}
