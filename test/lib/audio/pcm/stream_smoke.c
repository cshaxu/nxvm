#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/audio/pcm/stream.h"
#include "lib/base/sync_interface.h"
#include "../../fixtures/lifetime_interface.h"

struct lib_audio_pcm_stream_platform {
    lib_i16 copied[LIB_AUDIO_PCM_STREAM_PLAY_BATCH * 2u];
    lib_u64 submitted;
    lib_u64 consumed;
};

static struct lib_audio_pcm_stream_platform lib_audio_pcm_test_fake_platform;
static lib_status lib_audio_pcm_test_create_status = LIB_STATUS_OK;
static lib_status lib_audio_pcm_test_attach_status = LIB_STATUS_OK;
static lib_u32 lib_audio_pcm_test_attach_calls;
static lib_u32 lib_audio_pcm_test_detach_calls;
static lib_status lib_audio_pcm_test_enqueue_status = LIB_STATUS_OK;
static lib_status lib_audio_pcm_test_wait_status = LIB_STATUS_OK;
static lib_status lib_audio_pcm_test_cancel_status = LIB_STATUS_OK;
static lib_status lib_audio_pcm_test_destroy_status = LIB_STATUS_OK;
static lib_bool lib_audio_pcm_test_underreport;
static unsigned lib_audio_pcm_test_create_calls, lib_audio_pcm_test_enqueue_calls, lib_audio_pcm_test_clear_calls;
static unsigned lib_audio_pcm_test_wait_calls, lib_audio_pcm_test_cancel_calls;
static lib_u32 lib_audio_pcm_test_last_enqueued_frames;
static lib_u32 lib_audio_pcm_test_total_enqueued_frames;
static lib_base_sync_event *lib_audio_pcm_test_tail_delivered;
static lib_base_sync_event *lib_audio_pcm_test_native_wait_entered;
static lib_base_sync_event *lib_audio_pcm_test_native_wait_release;
static lib_base_sync_event *lib_audio_pcm_test_clear_entered, *lib_audio_pcm_test_clear_release;
static lib_bool lib_audio_pcm_test_interrupt_prefix;
static lib_status lib_audio_pcm_test_signal_status = LIB_STATUS_OK;
static lib_base_sync_event *lib_audio_pcm_test_failed_signal;
static lib_bool lib_audio_pcm_test_release_native_on_control_wait;
static lib_i16 lib_audio_pcm_test_delivered_prefix[6];
static lib_u32 lib_audio_pcm_test_delivered_count;
static lib_base_sync_event *lib_audio_pcm_test_idle_wait_entered;
static lib_base_sync_event *lib_audio_pcm_test_worker_wake;
static unsigned lib_audio_pcm_test_idle_wait_calls;
static lib_bool lib_audio_pcm_test_hold_consumption;
static lib_bool lib_audio_pcm_test_finish_consumption;
static lib_u32 lib_audio_pcm_test_consume_on_wake, lib_audio_pcm_test_consume_on_stop;
static lib_base_sync_event *lib_audio_pcm_test_progress_entered;
static lib_base_sync_event *lib_audio_pcm_test_progress_release;
static lib_status lib_audio_pcm_test_notify_status = LIB_STATUS_OK;

static lib_status lib_audio_pcm_test_notify(void *context)
{
    return lib_audio_pcm_test_notify_status == LIB_STATUS_OK ?
        lib_base_sync_event_signal(context) : lib_audio_pcm_test_notify_status;
}

static lib_base_sync_wait_result lib_audio_pcm_test_wait_any(lib_base_sync_event *const *events,
    lib_u32 count, const lib_base_sync_task *task, lib_u32 timeout, lib_u32 *out_event_index)
{
    if (events[0] != lib_audio_pcm_test_worker_wake && lib_audio_pcm_test_clear_entered) {
        lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_clear_entered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        return LIB_BASE_SYNC_WAIT_FAULT;
    }
    if (lib_audio_pcm_test_release_native_on_control_wait && events[0] == lib_audio_pcm_test_failed_signal)
        lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_native_wait_release) == LIB_STATUS_OK);
    if (lib_audio_pcm_test_idle_wait_entered != LIB_NULL && task != LIB_NULL &&
        events[0] == lib_audio_pcm_test_worker_wake) {
        ++lib_audio_pcm_test_idle_wait_calls;
        lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_idle_wait_entered) == LIB_STATUS_OK);
        if (lib_base_sync_wait_any(events, count, task, timeout, out_event_index) ==
            LIB_BASE_SYNC_WAIT_SIGNALED) return LIB_BASE_SYNC_WAIT_FAULT;
        return LIB_BASE_SYNC_WAIT_CANCELLED;
    }
    return lib_base_sync_wait_any(events, count, task, timeout, out_event_index);
}

static lib_status lib_audio_pcm_test_event_signal(lib_base_sync_event *event)
{
    lib_status status = lib_audio_pcm_test_signal_status;

    if (event == lib_audio_pcm_test_failed_signal) return LIB_STATUS_IO_ERROR;
    if (status != LIB_STATUS_OK) {
        lib_audio_pcm_test_signal_status = LIB_STATUS_OK;
        return status;
    }
    return lib_base_sync_event_signal(event);
}

lib_status lib_audio_pcm_platform_stream_create(const lib_audio_pcm_stream_options *options,
    lib_audio_pcm_stream_platform **out_platform)
{
    ++lib_audio_pcm_test_create_calls;
    lib_audio_pcm_test_fake_platform.submitted = lib_audio_pcm_test_fake_platform.consumed = 0u;
    lib_test_assert(options != LIB_NULL && out_platform != LIB_NULL);
    *out_platform = lib_audio_pcm_test_create_status == LIB_STATUS_OK ? &lib_audio_pcm_test_fake_platform : LIB_NULL;
    return lib_audio_pcm_test_create_status;
}

lib_status lib_audio_pcm_platform_stream_worker_attach(lib_audio_pcm_stream_platform *platform)
{
    lib_test_assert(platform == &lib_audio_pcm_test_fake_platform);
    ++lib_audio_pcm_test_attach_calls;
    return lib_audio_pcm_test_attach_status;
}

void lib_audio_pcm_platform_stream_worker_detach(lib_audio_pcm_stream_platform *platform)
{ lib_test_assert(platform == &lib_audio_pcm_test_fake_platform); ++lib_audio_pcm_test_detach_calls; }

lib_status lib_audio_pcm_platform_stream_enqueue(lib_audio_pcm_stream_platform *platform,
    const lib_i16 *samples, lib_audio_pcm_gain gain, lib_u32 frame_count,
    lib_u32 writable, lib_u32 *out_accepted_frames)
{
    lib_test_assert(writable == LIB_AUDIO_PCM_STREAM_PLAY_BATCH);
    lib_u32 accepted = frame_count;
    lib_status status = lib_audio_pcm_test_enqueue_status;
    if (lib_audio_pcm_test_interrupt_prefix) {
        accepted = 1u;
        lib_audio_pcm_test_interrupt_prefix = LIB_FALSE;
        status = LIB_STATUS_LIMIT_EXCEEDED;
    }
    if (lib_audio_pcm_test_delivered_count < 3u) {
        lib_u32 copied = accepted < 3u - lib_audio_pcm_test_delivered_count ? accepted : 3u - lib_audio_pcm_test_delivered_count;
        lib_memory_copy(lib_audio_pcm_test_delivered_prefix + lib_audio_pcm_test_delivered_count * 2u, samples,
            (lib_size)copied * 2u * sizeof(*samples));
        lib_audio_pcm_test_delivered_count += copied;
    }
    ++lib_audio_pcm_test_enqueue_calls;
    lib_audio_pcm_test_last_enqueued_frames = accepted;
    lib_audio_pcm_test_total_enqueued_frames += accepted;
    platform->submitted += accepted;
    lib_test_assert(platform == &lib_audio_pcm_test_fake_platform);
    lib_audio_pcm_render(platform->copied, samples, accepted, 2u, gain);
    *out_accepted_frames = accepted;
    if (lib_audio_pcm_test_underreport) {
        --*out_accepted_frames;
        return LIB_STATUS_LIMIT_EXCEEDED;
    }
    if (lib_audio_pcm_test_tail_delivered != LIB_NULL)
        lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_tail_delivered) == LIB_STATUS_OK);
    return accepted == 0u && frame_count != 0u ? LIB_STATUS_LIMIT_EXCEEDED : status;
}

lib_status lib_audio_pcm_platform_stream_wait_writable(lib_audio_pcm_stream_platform *platform,
    lib_u32 *out_writable)
{
    *out_writable = LIB_AUDIO_PCM_STREAM_PLAY_BATCH;
    ++lib_audio_pcm_test_wait_calls;
    lib_test_assert(platform == &lib_audio_pcm_test_fake_platform);
    if (lib_audio_pcm_test_native_wait_entered != LIB_NULL) {
        lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_native_wait_entered) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_native_wait_release, LIB_UINT32_MAX) ==
            LIB_BASE_SYNC_WAIT_SIGNALED);
    }
    return lib_audio_pcm_test_wait_status;
}

lib_status lib_audio_pcm_platform_stream_cancel_wait(lib_audio_pcm_stream_platform *platform)
{
    ++lib_audio_pcm_test_cancel_calls;
    lib_test_assert(platform == &lib_audio_pcm_test_fake_platform);
    if (lib_audio_pcm_test_cancel_status == LIB_STATUS_OK && lib_audio_pcm_test_native_wait_release != LIB_NULL)
        lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_native_wait_release) == LIB_STATUS_OK);
    if (lib_audio_pcm_test_cancel_status == LIB_STATUS_OK && lib_audio_pcm_test_progress_release != LIB_NULL)
        lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_progress_release) == LIB_STATUS_OK);
    return lib_audio_pcm_test_cancel_status;
}

lib_status lib_audio_pcm_platform_stream_clear(lib_audio_pcm_stream_platform *platform, lib_u64 *out_consumed)
{
    if (lib_audio_pcm_test_clear_entered) {
        lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_clear_entered) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_clear_release, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    }
    *out_consumed = lib_audio_pcm_test_hold_consumption ? platform->consumed + lib_audio_pcm_test_consume_on_stop : platform->submitted;
    ++lib_audio_pcm_test_clear_calls;
    lib_test_assert(platform == &lib_audio_pcm_test_fake_platform);
    platform->submitted = platform->consumed = 0u;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_progress(lib_audio_pcm_stream_platform *platform,
    lib_u64 *out_submitted, lib_u64 *out_consumed)
{
    lib_test_assert(platform == &lib_audio_pcm_test_fake_platform);
    *out_submitted = platform->submitted;
    *out_consumed = lib_audio_pcm_test_hold_consumption ? platform->consumed : platform->submitted;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_wait_progress(lib_audio_pcm_stream_platform *platform)
{
    lib_test_assert(platform == &lib_audio_pcm_test_fake_platform && lib_audio_pcm_test_progress_entered != LIB_NULL);
    lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_progress_entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_progress_release, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    if (lib_audio_pcm_test_consume_on_wake) {
        platform->consumed += lib_audio_pcm_test_consume_on_wake;
        return LIB_STATUS_OK;
    }
    if (lib_audio_pcm_test_finish_consumption) {
        platform->consumed = platform->submitted;
        return LIB_STATUS_OK;
    }
    return LIB_STATUS_LIMIT_EXCEEDED;
}

lib_status lib_audio_pcm_platform_stream_destroy(lib_audio_pcm_stream_platform **platform)
{
    lib_test_assert(platform != LIB_NULL);
    if (*platform == LIB_NULL) return LIB_STATUS_OK;
    lib_test_assert(*platform == &lib_audio_pcm_test_fake_platform);
    *platform = LIB_NULL;
    return lib_audio_pcm_test_destroy_status;
}

static lib_status lib_audio_pcm_test_task_create(lib_base_sync_task_entry entry,
    void *context, lib_base_sync_task **out_task);

static lib_status lib_audio_pcm_test_task_destroy(lib_base_sync_task *task)
{
    return lib_fixtures_test_lifetime_fault ? LIB_STATUS_IO_ERROR : lib_base_sync_task_destroy(task);
}

static lib_status lib_audio_pcm_test_reap_status;

static lib_status lib_audio_pcm_test_task_reap(lib_base_sync_task *task, lib_bool wait)
{
    lib_test_assert(wait && lib_base_sync_task_cancelled(task));
    if (lib_audio_pcm_test_reap_status == LIB_STATUS_INTERNAL_ERROR) return LIB_STATUS_INTERNAL_ERROR;
    lib_test_assert(lib_base_sync_task_reap(task, wait) == LIB_STATUS_OK);
    return lib_audio_pcm_test_reap_status;
}

#define lib_base_sync_task_reap lib_audio_pcm_test_task_reap
#define lib_base_sync_task_destroy lib_audio_pcm_test_task_destroy
#define lib_base_sync_task_create lib_audio_pcm_test_task_create
#define lib_base_sync_wait_any lib_audio_pcm_test_wait_any
#define lib_base_sync_event_signal lib_audio_pcm_test_event_signal
#include "lib/audio/pcm/stream.c"
#undef lib_base_sync_event_signal
#undef lib_base_sync_wait_any
#undef lib_base_sync_task_create
#undef lib_base_sync_task_destroy
#undef lib_base_sync_task_reap

static lib_status lib_audio_pcm_test_task_create(lib_base_sync_task_entry entry,
    void *context, lib_base_sync_task **out_task)
{
    lib_audio_pcm_test_worker_wake = ((lib_audio_pcm_stream *)context)->wake;
    return lib_base_sync_task_create(entry, context, out_task);
}

static void lib_audio_pcm_test_check_ring_wrap(void)
{
    const lib_i16 input[] = {1, 2, 3, 4, 5, 6};
    lib_i16 ring[LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY * 2u] = {0};
    for (lib_u32 channels = 1u; channels <= 2u; ++channels) {
        lib_i16 output[7] = {0};
        lib_u32 last = LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY - 1u;
        lib_audio_pcm_stream_copy(ring, last, input, 0u, 3u, channels);
        lib_test_assert(ring[last * channels] == 1 && ring[0] == input[channels]);
        lib_audio_pcm_stream_copy(output, 0u, ring, last, 3u, channels);
        lib_test_assert(!lib_memory_compare(output, input, 3u * channels * sizeof(*input)));
        lib_test_assert(output[3u * channels] == 0);
    }
}

static void lib_audio_pcm_test_create_native_wait(void)
{
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET,
        &lib_audio_pcm_test_native_wait_entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET,
        &lib_audio_pcm_test_native_wait_release) == LIB_STATUS_OK);
}

static void lib_audio_pcm_test_destroy_native_wait(void)
{
    lib_base_sync_event_destroy(lib_audio_pcm_test_native_wait_entered);
    lib_base_sync_event_destroy(lib_audio_pcm_test_native_wait_release);
    lib_audio_pcm_test_native_wait_entered = lib_audio_pcm_test_native_wait_release = LIB_NULL;
}

static void lib_audio_pcm_test_control_completion_failure(void)
{
    const lib_audio_pcm_stream_options options = {48000u, 2u};
    const lib_u16 gains[2] = {65535u, 65535u};
    lib_audio_pcm_stream *stream = LIB_NULL;
    lib_u32 operation;

    for (operation = 0u; operation < 2u; ++operation) {
        lib_u32 queued, writable;
        lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
        lib_audio_pcm_test_failed_signal = stream->control_done;
        lib_test_assert((operation == 0u ? lib_audio_pcm_stream_clear(stream) :
            lib_audio_pcm_stream_set_gain(stream, gains, 2u)) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_base_sync_task_cancelled(stream->worker));
        lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
        lib_audio_pcm_test_failed_signal = LIB_NULL;
    }
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_audio_pcm_test_failed_signal = stream->wake;
    lib_test_assert(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_base_sync_task_cancelled(stream->worker));
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
    lib_audio_pcm_test_failed_signal = LIB_NULL;
    {
        const lib_i16 samples[2] = {1, -1};
        lib_u32 accepted;
        lib_audio_pcm_test_create_native_wait();
        lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_stream_enqueue(stream, samples, 1u, &accepted) == LIB_STATUS_OK);
        lib_test_assert(accepted == 1u);
        lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_native_wait_entered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_audio_pcm_test_failed_signal = stream->control_done;
        lib_audio_pcm_test_release_native_on_control_wait = LIB_TRUE;
        lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_base_sync_task_join(stream->worker) == LIB_STATUS_OK);
        lib_test_assert(stream->progress.submitted_frames == 1u && stream->progress.accepted_frames == 1u);
        lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
        lib_audio_pcm_test_failed_signal = LIB_NULL;
        lib_audio_pcm_test_release_native_on_control_wait = LIB_FALSE;
        lib_audio_pcm_test_destroy_native_wait();
    }
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_audio_pcm_test_failed_signal = stream->space;
    lib_test_assert(lib_audio_pcm_stream_cancel_wait(stream) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_base_sync_task_cancelled(stream->worker));
    lib_test_assert(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
    lib_audio_pcm_test_failed_signal = LIB_NULL;
}

static void lib_audio_pcm_test_unconfirmed_pause(void)
{
    const lib_audio_pcm_stream_options options = {48000u, 2u};
    lib_audio_pcm_stream *stream;
    lib_u32 pending = 1u, accepted;
    lib_audio_pcm_progress progress;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET,
        &lib_audio_pcm_test_clear_entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET,
        &lib_audio_pcm_test_clear_release) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_pause(stream, &pending) == LIB_STATUS_IO_ERROR && pending == 1u);
    lib_test_assert(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_IO_ERROR);
    /* A delayed pause completion must never acknowledge a subsequent clear. */
    lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_clear_release) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(stream->control_done, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_base_sync_event_destroy(lib_audio_pcm_test_clear_release);
    lib_base_sync_event_destroy(lib_audio_pcm_test_clear_entered);
    lib_audio_pcm_test_clear_entered = lib_audio_pcm_test_clear_release = LIB_NULL;
    lib_test_assert(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, (lib_i16[2]){1, -1}, 1u, &accepted) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!accepted && lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
}

static const lib_i16 lib_audio_pcm_test_samples[] = { -1, 1, -2, 2, -3, 3 };
static const lib_i16 lib_audio_pcm_test_submission[LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION * 2u] = { 0 };

static void lib_audio_pcm_test_fill_fifo(lib_audio_pcm_stream *stream, lib_u32 remaining)
{
    while (remaining) {
        lib_u32 accepted, count = remaining > 512u ? 512u : remaining;
        lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_submission, count, &accepted) == LIB_STATUS_OK);
        lib_test_assert(accepted == count);
        remaining -= accepted;
    }
}

static void lib_audio_pcm_test_check_delivery(void)
{
    lib_audio_pcm_stream_options options = { 48000u, 2u };
    lib_audio_pcm_stream *stream = LIB_NULL;
    lib_u32 accepted, queued, writable;
    lib_test_assert(lib_audio_pcm_stream_create(&options, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_pcm_stream_set_gain(stream, LIB_NULL, 0u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_pcm_stream_destroy(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_create(LIB_NULL, &stream) == LIB_STATUS_INVALID_ARGUMENT);
    options.sample_rate = 0u;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_UNSUPPORTED);
    options.sample_rate = 48000u;
    options.channel_count = 0u;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_UNSUPPORTED);
    options.channel_count = 3u;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_UNSUPPORTED);
    options.channel_count = 2u;
    lib_audio_pcm_test_create_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_IO_ERROR && stream == LIB_NULL);
    lib_audio_pcm_test_create_status = LIB_STATUS_OK;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_test_create_calls == 2u);

    lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_OK);
    lib_test_assert(queued == 0u && writable == LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY);
    lib_test_assert(lib_audio_pcm_stream_wait_writable(stream) == LIB_STATUS_OK && lib_audio_pcm_test_wait_calls == 0u);
    lib_test_assert(lib_audio_pcm_stream_cancel_wait(stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_wait_writable(stream) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_submission, 512u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_submission, 512u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_test_total_enqueued_frames == 1024u && lib_audio_pcm_test_enqueue_calls == lib_audio_pcm_test_wait_calls);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, LIB_NULL, 0u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(accepted == 0u && lib_audio_pcm_test_total_enqueued_frames == 1024u);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_submission, 1u, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, LIB_NULL, 1u, &accepted) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 513u, &accepted) == LIB_STATUS_INVALID_ARGUMENT);
    lib_audio_pcm_test_fill_fifo(stream, LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY - 1u - lib_audio_pcm_test_total_enqueued_frames);
    lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET,
        &lib_audio_pcm_test_tail_delivered) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(accepted == 3u);
    /* No flush or second enqueue is allowed to cause this delivery. */
    lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_tail_delivered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_test_total_enqueued_frames == LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY + 2u && lib_audio_pcm_test_last_enqueued_frames == 3u);
    lib_test_assert(lib_memory_compare(lib_audio_pcm_test_fake_platform.copied, lib_audio_pcm_test_samples, sizeof(lib_audio_pcm_test_samples)) == 0);
    lib_base_sync_event_destroy(lib_audio_pcm_test_tail_delivered);
    lib_audio_pcm_test_tail_delivered = LIB_NULL;
    lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_OK);
    lib_test_assert(queued == 0u && writable == LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY);

    /* Deactivation is a delivery boundary: it flushes a short finite sound
     * before it clears the native backend and makes the producer inactive. */
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_set_active(stream, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_test_total_enqueued_frames == LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY + 5u && lib_audio_pcm_test_last_enqueued_frames == 3u);
    lib_test_assert(lib_audio_pcm_test_clear_calls == 1u && lib_audio_pcm_test_cancel_calls == 1u);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 1u, &accepted) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_audio_pcm_stream_wait_writable(stream) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_audio_pcm_stream_set_active(stream, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_test_clear_calls == 1u);
    lib_test_assert(lib_audio_pcm_stream_set_active(stream, LIB_TRUE) == LIB_STATUS_OK);

    /* Hold the native writer so clear must discard an unsubmitted tail. */
    lib_audio_pcm_test_create_native_wait();
    lib_audio_pcm_test_wait_status = LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_native_wait_entered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_test_total_enqueued_frames == LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY + 5u);
    lib_audio_pcm_test_wait_status = LIB_STATUS_OK;
    lib_audio_pcm_test_destroy_native_wait();
    lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_OK);
    lib_test_assert(queued == 0u && writable == LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY);

    /* Explicit flush, not destruction, guarantees backend submission. */
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);

    lib_audio_pcm_test_destroy_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_IO_ERROR && stream != LIB_NULL);
    lib_test_assert(lib_audio_pcm_test_total_enqueued_frames == LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY + 8u && lib_audio_pcm_test_last_enqueued_frames == 3u);
    lib_audio_pcm_test_destroy_status = LIB_STATUS_OK;
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK && stream == LIB_NULL);
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
}

static void lib_audio_pcm_test_check_failure(void)
{
    lib_audio_pcm_stream_options options = { 48000u, 2u };
    lib_audio_pcm_stream *stream = LIB_NULL;
    lib_u32 accepted, queued, writable;
    /* Queue ownership transfers before wake-up. A failed wake makes that
     * accepted prefix terminal without inviting the producer to resend it. */
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_audio_pcm_test_signal_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) ==
        LIB_STATUS_IO_ERROR && accepted == 3u);
    lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) ==
        LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 1u, &accepted) ==
        LIB_STATUS_IO_ERROR && accepted == 0u);
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK && stream == LIB_NULL);

    /* A short report after a full release must not replay the last frame. */
    lib_audio_pcm_test_underreport = LIB_TRUE;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_test_fake_platform.submitted == 3u);
    lib_audio_pcm_test_underreport = LIB_FALSE;

    /* Fill the producer FIFO while the native wait is held, then make the
     * write fail. A waiter must receive the terminal failure, never false
     * writable space or a silently discarded batch. */
    lib_audio_pcm_test_create_native_wait();
    lib_audio_pcm_test_wait_status = LIB_STATUS_OK;
    lib_audio_pcm_test_enqueue_status = LIB_STATUS_OK;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_audio_pcm_test_fill_fifo(stream, 1024u);
    lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_native_wait_entered, LIB_UINT32_MAX) ==
        LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_audio_pcm_test_fill_fifo(stream, LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY - 1024u);
    lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_OK);
    lib_test_assert(queued == LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY && writable == 0u);
    lib_audio_pcm_test_enqueue_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_native_wait_release) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_wait_writable(stream) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK && stream == LIB_NULL);
    lib_audio_pcm_test_destroy_native_wait();
}

static void lib_audio_pcm_test_check_retirement(void)
{
    lib_audio_pcm_stream_options options = { 48000u, 2u };
    lib_audio_pcm_stream *stream = LIB_NULL;
    lib_u32 accepted, queued, writable;
    unsigned before_destroy_enqueue_calls;
    /* A failed join retains the worker. A failed handle close consumes it. */
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    /* A cancelled idle worker needs no normal queue notification. */
    lib_audio_pcm_test_signal_status = LIB_STATUS_IO_ERROR;
    lib_audio_pcm_test_reap_status = LIB_STATUS_INTERNAL_ERROR;
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_IO_ERROR);
    lib_test_assert(stream && stream->worker && stream->platform == &lib_audio_pcm_test_fake_platform);
    lib_audio_pcm_test_reap_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK && !stream);
    lib_test_assert(lib_audio_pcm_test_signal_status == LIB_STATUS_IO_ERROR);
    lib_audio_pcm_test_signal_status = LIB_STATUS_OK;
    lib_audio_pcm_test_reap_status = LIB_STATUS_OK;
    /* Destroy must interrupt a worker waiting for the native backend before
     * releasing that backend; it may not submit the retained batch afterwards. */
    lib_audio_pcm_test_enqueue_status = LIB_STATUS_OK;
    lib_audio_pcm_test_create_native_wait();
    const lib_u32 destroy_counts[] = {1u, 512u, 1024u, 1025u, LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY};
    for (lib_size n = 0u; n < sizeof(destroy_counts) / sizeof(destroy_counts[0]); ++n) {
        lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
        lib_audio_pcm_test_fill_fifo(stream, destroy_counts[n]);
        lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_native_wait_entered, LIB_UINT32_MAX) ==
            LIB_BASE_SYNC_WAIT_SIGNALED);
        before_destroy_enqueue_calls = lib_audio_pcm_test_enqueue_calls;
        lib_audio_pcm_test_cancel_status = LIB_STATUS_IO_ERROR;
        lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_IO_ERROR);
        lib_test_assert(stream != LIB_NULL && stream->worker != LIB_NULL &&
            stream->platform == &lib_audio_pcm_test_fake_platform);
        lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_native_wait_release, 0u) ==
            LIB_BASE_SYNC_WAIT_TIMED_OUT);
        lib_audio_pcm_test_cancel_status = LIB_STATUS_OK;
        lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK && stream == LIB_NULL);
        lib_test_assert(lib_audio_pcm_test_enqueue_calls == before_destroy_enqueue_calls);
    }
    lib_audio_pcm_test_destroy_native_wait();
    /* A backend cancellation after one accepted frame must retry only the
     * suffix, through the same worker and FIFO completion boundary. */
    const lib_u32 starts[] = { 0u, LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY - 1u };
    for (lib_size index = 0; index < sizeof(starts) / sizeof(starts[0]); ++index) {
        lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
        lib_audio_pcm_test_fill_fifo(stream, starts[index]);
        lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);
        lib_audio_pcm_test_delivered_count = 0u;
        lib_audio_pcm_test_interrupt_prefix = LIB_TRUE;
        lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);
        lib_audio_pcm_progress progress;
        lib_test_assert(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_OK);
        lib_test_assert(progress.accepted_frames == starts[index] + 3u &&
            progress.submitted_frames == progress.accepted_frames &&
            progress.consumed_frames == progress.submitted_frames);
        lib_test_assert(lib_audio_pcm_test_delivered_count == 3u &&
            lib_memory_compare(lib_audio_pcm_test_delivered_prefix, lib_audio_pcm_test_samples, sizeof(lib_audio_pcm_test_samples)) == 0);
        lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_OK && queued == 0u);
        lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
    }
    /* Fail the idle wait when flush wakes it: the caller must receive failure
     * and the worker must detach once, rather than retrying the failed wait. */
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET,
        &lib_audio_pcm_test_idle_wait_entered) == LIB_STATUS_OK);
    before_destroy_enqueue_calls = lib_audio_pcm_test_enqueue_calls;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_idle_wait_entered, LIB_UINT32_MAX) ==
        LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_base_sync_task_join(stream->worker) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_test_idle_wait_calls == 1u && lib_audio_pcm_test_enqueue_calls == before_destroy_enqueue_calls);
    lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK && stream == LIB_NULL);
    lib_base_sync_event_destroy(lib_audio_pcm_test_idle_wait_entered);
    lib_audio_pcm_test_idle_wait_entered = LIB_NULL;
}

static void lib_audio_pcm_test_check_formats(void)
{
    lib_audio_pcm_stream_options options = { 48000u, 2u };
    lib_audio_pcm_stream *stream = LIB_NULL;
    lib_u32 queued, writable;
    /* Rates are admitted by representation, not a fixed playback whitelist.
     * This fixture proves forwarding; the native fixture proves negotiation. */
    {
        const lib_u32 rates[] = { 3921u, 8000u, 11025u, 12345u,
            22050u, 44100u, 48000u, LIB_UINT32_MAX };
        lib_size index;
        for (options.channel_count = 1u; options.channel_count <= 2u;
            ++options.channel_count) {
            for (index = 0u; index < sizeof(rates) / sizeof(rates[0]); ++index) {
                unsigned before_create = lib_audio_pcm_test_create_calls;
                options.sample_rate = rates[index];
                lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
                lib_test_assert(lib_audio_pcm_test_create_calls == before_create + 1u);
                lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
            }
        }
    }
    options.channel_count = 2u;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    {
        const lib_u16 gains[2] = { 0u, 65535u };
        lib_test_assert(lib_audio_pcm_stream_clear(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_audio_pcm_stream_set_gain(stream, LIB_NULL, 2u) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_audio_pcm_stream_set_gain(stream, gains, 1u) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_audio_pcm_stream_set_gain(stream, gains, 2u) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_stream_set_gain(stream, gains, 3u) == LIB_STATUS_INVALID_ARGUMENT);
        lib_i16 input[] = {12, -12};
        lib_u32 accepted;
        lib_test_assert(lib_audio_pcm_stream_enqueue(stream, input, 1u, &accepted) == LIB_STATUS_OK && accepted == 1u);
        lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_test_fake_platform.copied[0] == 0 && lib_audio_pcm_test_fake_platform.copied[1] == -12);
        lib_test_assert(lib_audio_pcm_stream_set_active(stream, LIB_FALSE) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(lib_audio_pcm_stream_set_gain(stream, gains, 2u) == LIB_STATUS_OK);
        lib_audio_pcm_test_failed_signal = stream->wake;
        lib_test_assert(lib_audio_pcm_stream_set_gain(stream, gains, 2u) == LIB_STATUS_IO_ERROR);
        lib_audio_pcm_test_failed_signal = LIB_NULL;
        lib_test_assert(lib_audio_pcm_stream_query(stream, &queued, &writable) == LIB_STATUS_IO_ERROR);
    }
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
    {
        lib_u32 before_attach = lib_audio_pcm_test_attach_calls;
        lib_u32 before_detach = lib_audio_pcm_test_detach_calls;
        lib_audio_pcm_test_attach_status = LIB_STATUS_UNSUPPORTED;
        lib_audio_pcm_test_destroy_status = LIB_STATUS_IO_ERROR;
        lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(stream == LIB_NULL && lib_audio_pcm_test_attach_calls == before_attach + 1u);
        lib_test_assert(lib_audio_pcm_test_detach_calls == before_detach);
        lib_audio_pcm_test_attach_status = LIB_STATUS_OK;
        lib_audio_pcm_test_destroy_status = LIB_STATUS_OK;
        lib_audio_pcm_test_signal_status = LIB_STATUS_IO_ERROR;
        lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_IO_ERROR);
        lib_test_assert(stream == LIB_NULL && lib_audio_pcm_test_detach_calls == before_detach + 1u);
        lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_test_attach_calls == before_attach + 3u);
        lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
    }
}

static void lib_audio_pcm_test_check_progress(void)
{
    lib_audio_pcm_stream_options options = { 48000u, 2u };
    lib_audio_pcm_stream *stream = LIB_NULL;
    lib_u32 accepted;
    lib_base_sync_event *notification = LIB_NULL;
    lib_audio_pcm_progress progress;
    lib_audio_pcm_test_hold_consumption = LIB_TRUE;
    lib_audio_pcm_test_finish_consumption = LIB_FALSE;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &lib_audio_pcm_test_progress_entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &lib_audio_pcm_test_progress_release) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &notification) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_set_notify(stream, lib_audio_pcm_test_notify, notification) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(notification, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_progress_entered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_OK);
    lib_test_assert(progress.epoch == 0u && progress.accepted_frames == 3u &&
        progress.submitted_frames == 3u && progress.consumed_frames == 0u);
    lib_test_assert(lib_base_sync_event_reset(notification) == LIB_STATUS_OK);
    lib_audio_pcm_test_finish_consumption = LIB_TRUE;
    lib_test_assert(lib_base_sync_event_signal(lib_audio_pcm_test_progress_release) == LIB_STATUS_OK);
    /* Native completion alone must notify: no producer or flush call. */
    lib_test_assert(lib_base_sync_event_wait(notification, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_OK);
    lib_test_assert(progress.consumed_frames == 3u);
    lib_test_assert(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_OK);
    lib_test_assert(progress.epoch == 1u && progress.accepted_frames == 0u &&
        progress.submitted_frames == 0u && progress.consumed_frames == 0u);
    /* A new prefix interrupts the native tail wait without discarding
     * the earlier submitted range; clear then cancels both ranges. */
    lib_audio_pcm_test_finish_consumption = LIB_FALSE;
    lib_test_assert(lib_base_sync_event_reset(lib_audio_pcm_test_progress_release) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_progress_entered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_progress_entered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_OK);
    lib_test_assert(progress.accepted_frames == 6u && progress.submitted_frames == 6u &&
        progress.consumed_frames == 0u);
    lib_test_assert(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_OK);
    lib_test_assert(progress.epoch == 2u && progress.accepted_frames == 0u &&
        progress.submitted_frames == 0u && progress.consumed_frames == 0u);
    /* Six outstanding, at most four recoverable. Two leave on the next
     * wake and one more between that observation and native Stop. */
    for (lib_u32 limit = 0; limit <= 4; limit += 4) {
        lib_u32 pending = limit;
        lib_test_assert(lib_base_sync_event_reset(lib_audio_pcm_test_progress_release) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_progress_entered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 3u, &accepted) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(lib_audio_pcm_test_progress_entered, 1000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_audio_pcm_test_consume_on_wake = 6u - limit;
        lib_audio_pcm_test_consume_on_stop = limit ? 1u : 0u;
        lib_test_assert(lib_audio_pcm_stream_pause(stream, &pending) == LIB_STATUS_OK);
        lib_test_assert(pending == limit - lib_audio_pcm_test_consume_on_stop);
        lib_audio_pcm_test_consume_on_wake = lib_audio_pcm_test_consume_on_stop = 0;
        lib_test_assert(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(lib_audio_pcm_stream_set_active(stream, LIB_TRUE) == LIB_STATUS_OK);
    }
    /* Seed only the boundary counters, not an alternate processing path. */
    lib_base_sync_mutex_lock(stream->lock);
    stream->progress.accepted_frames = stream->progress.submitted_frames =
        stream->progress.consumed_frames = LIB_UINT64_MAX;
    lib_audio_pcm_test_fake_platform.submitted = lib_audio_pcm_test_fake_platform.consumed = LIB_UINT64_MAX;
    lib_base_sync_mutex_unlock(stream->lock);
    lib_test_assert(lib_audio_pcm_stream_enqueue(stream, lib_audio_pcm_test_samples, 1u, &accepted) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(accepted == 0u);
    lib_test_assert(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_OK);
    lib_base_sync_mutex_lock(stream->lock);
    stream->progress.epoch = LIB_UINT64_MAX;
    lib_base_sync_mutex_unlock(stream->lock);
    lib_test_assert(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_audio_pcm_test_notify_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(lib_audio_pcm_stream_set_notify(stream, lib_audio_pcm_test_notify, notification) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_IO_ERROR);
    lib_test_assert(progress.epoch == 0u && progress.consumed_frames == 0u);
    lib_test_assert(lib_audio_pcm_stream_set_notify(stream, LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK);
    lib_base_sync_event_destroy(notification);
    lib_base_sync_event_destroy(lib_audio_pcm_test_progress_entered);
    lib_base_sync_event_destroy(lib_audio_pcm_test_progress_release);
    lib_audio_pcm_test_progress_entered = lib_audio_pcm_test_progress_release = LIB_NULL;
}

int main(int argc, char **argv)
{
    lib_audio_pcm_stream_options options = { 48000u, 2u };
    lib_audio_pcm_stream *stream = LIB_NULL;
    (void)argv;
    if (argc > 1) {
        lib_fixtures_test_lifetime_fault = 1u;
        lib_audio_pcm_test_attach_status = LIB_STATUS_IO_ERROR;
        lib_test_assert(lib_test_at_exit(lib_fixtures_test_unexpected_cleanup) == 0);
        (void)lib_audio_pcm_stream_create(&options, &stream);
        lib_test_assert(0);
    }

    lib_audio_pcm_test_check_ring_wrap();
    lib_audio_pcm_test_check_delivery();
    lib_audio_pcm_test_check_failure();
    lib_audio_pcm_test_check_retirement();
    lib_audio_pcm_test_check_formats();
    lib_audio_pcm_test_check_progress();
    lib_audio_pcm_test_control_completion_failure();
    lib_audio_pcm_test_unconfirmed_pause();
    return 0;
}
