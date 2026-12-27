#include "lib/types/memory_interface.h"
#include "lib/types/process_interface.h"
#include "lib/audio/pcm/stream.h"
#include "lib/types/atomic_interface.h"
#include "lib/base/sync_interface.h"

enum { LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY = 4096u };

typedef enum lib_audio_pcm_stream_control {
    LIB_AUDIO_PCM_STREAM_CONTROL_NONE,
    LIB_AUDIO_PCM_STREAM_CONTROL_CLEAR,
    LIB_AUDIO_PCM_STREAM_CONTROL_GAIN,
    LIB_AUDIO_PCM_STREAM_CONTROL_FLUSH
} lib_audio_pcm_stream_control;

struct lib_audio_pcm_stream {
    lib_audio_pcm_stream_platform *platform;
    lib_base_sync_mutex *lock;
    lib_base_sync_event *wake;
    lib_base_sync_event *space;
    lib_base_sync_event *control_done;
    lib_base_sync_task *worker;
    lib_i16 samples[LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY * 2u];
    lib_audio_pcm_progress progress;
    lib_audio_pcm_notify notify;
    void *notify_context;
    lib_u32 channel_count;
    lib_audio_pcm_gain gain;
    lib_audio_pcm_stream_control control;
    lib_u64 clear_after;
    lib_u64 discarded;
    lib_atomic_i32 wait_cancelled;
    lib_bool active;
    lib_status failure;
};

static lib_bool lib_audio_pcm_stream_options_supported(const lib_audio_pcm_stream_options *options)
{
    return options->channel_count >= 1u && options->channel_count <= 2u &&
        options->sample_rate != 0u;
}

static void lib_audio_pcm_stream_notify_locked(lib_audio_pcm_stream *stream)
{
    if (stream->notify != LIB_NULL) {
        lib_status status = stream->notify(stream->notify_context);
        if (stream->failure == LIB_STATUS_OK) stream->failure = status;
    }
    if (stream->failure != LIB_STATUS_OK) {
        (void)lib_base_sync_task_request_cancel(stream->worker);
    }
}

static void lib_audio_pcm_stream_fail_locked(lib_audio_pcm_stream *stream, lib_status status)
{
    if (stream->failure == LIB_STATUS_OK) {
        stream->failure = status;
        lib_audio_pcm_stream_notify_locked(stream);
    }
}

static lib_status lib_audio_pcm_stream_signal_locked(lib_audio_pcm_stream *stream,
    lib_base_sync_event *event)
{
    lib_status status = lib_base_sync_event_signal(event);
    if (status != LIB_STATUS_OK) lib_audio_pcm_stream_fail_locked(stream, status);
    return status;
}

/* Accepted frames occupy the FIFO until the worker commits their prefix. */
static lib_u32 lib_audio_pcm_stream_queued(const lib_audio_pcm_stream *stream)
{
    return (lib_u32)(stream->progress.accepted_frames - stream->progress.submitted_frames);
}

static void lib_audio_pcm_stream_commit(lib_audio_pcm_stream *stream, lib_status status,
    lib_u32 accepted)
{
    lib_u64 submitted, consumed;
    if (status == LIB_STATUS_OK || status == LIB_STATUS_LIMIT_EXCEEDED)
        status = lib_audio_pcm_platform_stream_progress(stream->platform, &submitted, &consumed);
    lib_base_sync_mutex_lock(stream->lock);
    lib_audio_pcm_progress *progress = &stream->progress;
    progress->submitted_frames += accepted;
    if (status == LIB_STATUS_OK && (submitted != progress->submitted_frames ||
        consumed > submitted || consumed < progress->consumed_frames)) status = LIB_STATUS_IO_ERROR;
    if (status != LIB_STATUS_OK) lib_audio_pcm_stream_fail_locked(stream, status);
    else if (stream->failure == LIB_STATUS_OK && (accepted || consumed != progress->consumed_frames)) {
        progress->consumed_frames = consumed;
        lib_audio_pcm_stream_notify_locked(stream);
    }
    if (stream->control == LIB_AUDIO_PCM_STREAM_CONTROL_FLUSH &&
        (stream->failure != LIB_STATUS_OK || lib_audio_pcm_stream_queued(stream) == 0u)) {
        stream->control = LIB_AUDIO_PCM_STREAM_CONTROL_NONE;
        (void)lib_audio_pcm_stream_signal_locked(stream, stream->control_done);
    }
    if (accepted != 0u || stream->failure != LIB_STATUS_OK)
        (void)lib_audio_pcm_stream_signal_locked(stream, stream->space);
    lib_base_sync_mutex_unlock(stream->lock);
}

/* One side is linear at frame zero. Only the FIFO side can wrap. */
static void lib_audio_pcm_stream_copy(lib_i16 *to, lib_u32 dst,
    const lib_i16 *from, lib_u32 src, lib_u32 frames, lib_u32 channels)
{
    while (frames != 0u) {
        lib_u32 span = LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY - (dst > src ? dst : src);
        if (span > frames) span = frames;
        lib_memory_copy(to + dst * channels, from + src * channels,
            (lib_size)span * channels * sizeof(*to));
        frames -= span;
        dst = (dst + span) % LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY;
        src = (src + span) % LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY;
    }
}

static void lib_audio_pcm_stream_clear_output(lib_audio_pcm_stream *stream)
{
    lib_u64 consumed;
    lib_status status = lib_audio_pcm_platform_stream_clear(stream->platform, &consumed);
    lib_base_sync_mutex_lock(stream->lock);
    if (status != LIB_STATUS_OK) lib_audio_pcm_stream_fail_locked(stream, status);
    else {
        stream->discarded = stream->progress.accepted_frames - consumed;
        stream->progress = (lib_audio_pcm_progress){ .epoch = stream->progress.epoch + 1u };
        lib_audio_pcm_stream_notify_locked(stream);
    }
    (void)lib_audio_pcm_stream_signal_locked(stream, stream->control_done);
    lib_base_sync_mutex_unlock(stream->lock);
}

static lib_bool lib_audio_pcm_stream_wait_idle(lib_audio_pcm_stream *stream,
    const lib_base_sync_task *task, lib_bool pending_output)
{
    if (pending_output != LIB_FALSE) {
        lib_status status = lib_audio_pcm_platform_stream_wait_progress(stream->platform);
        if (lib_base_sync_task_cancelled(task)) return LIB_FALSE;
        if (status == LIB_STATUS_OK)
            lib_audio_pcm_stream_commit(stream, status, 0u);
        else if (status != LIB_STATUS_LIMIT_EXCEEDED) {
            lib_base_sync_mutex_lock(stream->lock);
            lib_audio_pcm_stream_fail_locked(stream, status);
            lib_base_sync_mutex_unlock(stream->lock);
        }
        return LIB_TRUE;
    }
    lib_base_sync_wait_result result = lib_base_sync_wait_any(&stream->wake, 1u, task,
        LIB_UINT32_MAX, LIB_NULL);
    if (result == LIB_BASE_SYNC_WAIT_SIGNALED) return LIB_TRUE;
    if (result != LIB_BASE_SYNC_WAIT_CANCELLED) {
        lib_base_sync_mutex_lock(stream->lock);
        lib_audio_pcm_stream_fail_locked(stream, LIB_STATUS_IO_ERROR);
        lib_base_sync_mutex_unlock(stream->lock);
    }
    return LIB_FALSE;
}

static void lib_audio_pcm_stream_submit(lib_audio_pcm_stream *stream,
    const lib_base_sync_task *task, const lib_i16 *batch, lib_u32 batch_count, lib_audio_pcm_gain gain)
{
    lib_u32 accepted = 0u;
    lib_u32 writable;
    lib_status status = lib_audio_pcm_platform_stream_wait_writable(stream->platform, &writable);
    if (lib_base_sync_task_cancelled(task)) return;
    if (status == LIB_STATUS_LIMIT_EXCEEDED) return;
    if (status == LIB_STATUS_OK) {
        status = lib_audio_pcm_platform_stream_enqueue(stream->platform, batch, gain,
            batch_count, writable, &accepted);
        if (accepted > batch_count) {
            accepted = 0u;
            status = LIB_STATUS_IO_ERROR;
        } else if (status == LIB_STATUS_OK && accepted != batch_count)
            status = LIB_STATUS_IO_ERROR;
    }
    lib_audio_pcm_stream_commit(stream, status, accepted);
}

/* The worker is the only live task that calls the platform stream.  It keeps
 * a batch in the FIFO until acceptance and alone advances head or epoch. */
static void lib_audio_pcm_stream_worker(void *context, const lib_base_sync_task *task)
{
    lib_audio_pcm_stream *stream = context;
    lib_i16 wrapped[LIB_AUDIO_PCM_STREAM_PLAY_BATCH * 2u];
    lib_status attach_status;

    attach_status = lib_audio_pcm_platform_stream_worker_attach(stream->platform);
    lib_base_sync_mutex_lock(stream->lock);
    stream->failure = attach_status;
    if (lib_base_sync_event_signal(stream->control_done) != LIB_STATUS_OK) {
        stream->failure = LIB_STATUS_IO_ERROR;
        (void)lib_base_sync_task_request_cancel(stream->worker);
    }
    lib_base_sync_mutex_unlock(stream->lock);
    if (attach_status != LIB_STATUS_OK) return;
    while (!lib_base_sync_task_cancelled(task)) {
        lib_audio_pcm_gain gain;
        lib_bool pending_output;
        lib_u32 batch_count = 0u;
        const lib_i16 *batch = LIB_NULL;

        lib_base_sync_mutex_lock(stream->lock);
        lib_u32 queued = lib_audio_pcm_stream_queued(stream);
        pending_output = stream->failure == LIB_STATUS_OK &&
            stream->progress.submitted_frames > stream->progress.consumed_frames;
        if (stream->control == LIB_AUDIO_PCM_STREAM_CONTROL_GAIN) {
            stream->control = LIB_AUDIO_PCM_STREAM_CONTROL_NONE;
            (void)lib_audio_pcm_stream_signal_locked(stream, stream->control_done);
            lib_base_sync_mutex_unlock(stream->lock);
            continue;
        }
        if (stream->control == LIB_AUDIO_PCM_STREAM_CONTROL_CLEAR &&
            stream->progress.consumed_frames >= stream->clear_after) {
            stream->control = LIB_AUDIO_PCM_STREAM_CONTROL_NONE;
            lib_base_sync_mutex_unlock(stream->lock);
            lib_audio_pcm_stream_clear_output(stream);
            continue;
        }
        if (stream->failure == LIB_STATUS_OK &&
            stream->active != LIB_FALSE &&
            queued != 0u) {
            lib_u32 head = stream->progress.submitted_frames % LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY;
            /* Gain changes cannot affect a partially submitted batch. */
            gain = stream->gain;
            batch_count = queued < LIB_AUDIO_PCM_STREAM_PLAY_BATCH ? queued : LIB_AUDIO_PCM_STREAM_PLAY_BATCH;
            if (batch_count <= LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY - head)
                batch = stream->samples + head * stream->channel_count;
            else {
                lib_audio_pcm_stream_copy(wrapped, 0u, stream->samples, head,
                    batch_count, stream->channel_count);
                batch = wrapped;
            }
        }
        lib_base_sync_mutex_unlock(stream->lock);

        if (batch_count != 0u)
            lib_audio_pcm_stream_submit(stream, task, batch, batch_count, gain);
        else if (!lib_audio_pcm_stream_wait_idle(stream, task, pending_output))
            break;
    }
    lib_audio_pcm_platform_stream_worker_detach(stream->platform);
}

lib_status lib_audio_pcm_stream_create(const lib_audio_pcm_stream_options *options,
    lib_audio_pcm_stream **out_stream)
{
    lib_audio_pcm_stream *stream;
    lib_status status;

    if (out_stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_stream = LIB_NULL;
    if (options == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (lib_audio_pcm_stream_options_supported(options) == LIB_FALSE)
        return LIB_STATUS_UNSUPPORTED;
    stream = lib_allocate_zero(1u, sizeof(*stream));
    if (stream == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = lib_audio_pcm_platform_stream_create(options, &stream->platform);
    if (status == LIB_STATUS_OK) status = lib_base_sync_mutex_create(&stream->lock);
    if (status == LIB_STATUS_OK)
        status = lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &stream->wake);
    if (status == LIB_STATUS_OK)
        status = lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &stream->space);
    if (status == LIB_STATUS_OK)
        status = lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &stream->control_done);
    if (status == LIB_STATUS_OK) {
        stream->channel_count = options->channel_count;
        stream->gain = (lib_audio_pcm_gain){{65535u, 65535u}};
        stream->active = LIB_TRUE;
        lib_atomic_i32_initialize(&stream->wait_cancelled, 0);
        /* Publish the task handle before its startup result can cancel it. */
        lib_base_sync_mutex_lock(stream->lock);
        status = lib_base_sync_task_create(lib_audio_pcm_stream_worker, stream, &stream->worker);
        lib_base_sync_mutex_unlock(stream->lock);
    }
    if (status == LIB_STATUS_OK) {
        lib_base_sync_wait_result result = lib_base_sync_wait_any(&stream->control_done,
            1u, stream->worker, LIB_UINT32_MAX, LIB_NULL);
        lib_base_sync_mutex_lock(stream->lock);
        status = result == LIB_BASE_SYNC_WAIT_SIGNALED ? stream->failure : LIB_STATUS_IO_ERROR;
        lib_base_sync_mutex_unlock(stream->lock);
    }
    if (status != LIB_STATUS_OK) {
        /* No public owner exists on failure; never strand a live worker. */
        if (lib_base_sync_task_destroy(stream->worker) != LIB_STATUS_OK)
            lib_process_exit_immediate(LIB_STATUS_INTERNAL_ERROR);
        lib_base_sync_event_destroy(stream->control_done);
        lib_base_sync_event_destroy(stream->space);
        lib_base_sync_event_destroy(stream->wake);
        lib_base_sync_mutex_destroy(stream->lock);
        (void)lib_audio_pcm_platform_stream_destroy(&stream->platform);
        lib_release(stream);
        return status;
    }
    *out_stream = stream;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_enqueue(lib_audio_pcm_stream *stream,
    const lib_i16 *samples, lib_u32 frame_count, lib_u32 *out_accepted_frames)
{
    lib_status status;
    lib_bool pending_output;

    if (out_accepted_frames == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_accepted_frames = 0u;
    if (stream == LIB_NULL || frame_count > LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION ||
        (samples == LIB_NULL && frame_count != 0u)) return LIB_STATUS_INVALID_ARGUMENT;
    if (frame_count == 0u) return LIB_STATUS_OK;
    lib_base_sync_mutex_lock(stream->lock);
    if (stream->failure != LIB_STATUS_OK) {
        lib_status status = stream->failure;
        lib_base_sync_mutex_unlock(stream->lock);
        return status;
    }
    if (stream->active == LIB_FALSE) {
        lib_base_sync_mutex_unlock(stream->lock);
        return LIB_STATUS_INVALID_STATE;
    }
    *out_accepted_frames = LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY - lib_audio_pcm_stream_queued(stream);
    if (*out_accepted_frames > frame_count) *out_accepted_frames = frame_count;
    if (*out_accepted_frames > LIB_UINT64_MAX - stream->progress.accepted_frames) {
        *out_accepted_frames = 0u;
        lib_base_sync_mutex_unlock(stream->lock);
        return LIB_STATUS_LIMIT_EXCEEDED;
    }
    lib_u32 tail = stream->progress.accepted_frames % LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY;
    lib_audio_pcm_stream_copy(stream->samples, tail, samples, 0u,
        *out_accepted_frames, stream->channel_count);
    stream->progress.accepted_frames += *out_accepted_frames;
    pending_output = stream->progress.submitted_frames > stream->progress.consumed_frames;
    lib_base_sync_mutex_unlock(stream->lock);
    if (*out_accepted_frames == 0u) return LIB_STATUS_LIMIT_EXCEEDED;
    status = lib_base_sync_event_signal(stream->wake);
    if (status == LIB_STATUS_OK && pending_output != LIB_FALSE)
        status = lib_audio_pcm_platform_stream_cancel_wait(stream->platform);
    if (status == LIB_STATUS_OK) return LIB_STATUS_OK;
    /* The worker may already have consumed the signal, so accepted input
     * cannot be rolled back. Make the terminal state visible to later calls. */
    lib_base_sync_mutex_lock(stream->lock);
    lib_audio_pcm_stream_fail_locked(stream, status);
    lib_base_sync_mutex_unlock(stream->lock);
    return status;
}

lib_status lib_audio_pcm_stream_query(lib_audio_pcm_stream *stream,
    lib_u32 *out_queued_frames, lib_u32 *out_writable_frames)
{
    lib_status status;

    if (out_queued_frames == LIB_NULL || out_writable_frames == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_queued_frames = 0u;
    *out_writable_frames = 0u;
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(stream->lock);
    status = stream->failure;
    if (status == LIB_STATUS_OK) {
        *out_queued_frames = lib_audio_pcm_stream_queued(stream);
        *out_writable_frames = LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY - *out_queued_frames;
    }
    lib_base_sync_mutex_unlock(stream->lock);
    return status;
}

lib_status lib_audio_pcm_stream_progress(lib_audio_pcm_stream *stream,
    lib_audio_pcm_progress *out_progress)
{
    lib_status status;
    if (out_progress == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(out_progress, 0, sizeof(*out_progress));
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(stream->lock);
    status = stream->failure;
    if (status == LIB_STATUS_OK) *out_progress = stream->progress;
    lib_base_sync_mutex_unlock(stream->lock);
    return status;
}

lib_status lib_audio_pcm_stream_set_notify(lib_audio_pcm_stream *stream,
    lib_audio_pcm_notify notify, void *context)
{
    lib_status status;
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(stream->lock);
    stream->notify = notify;
    stream->notify_context = context;
    if (notify != LIB_NULL) lib_audio_pcm_stream_notify_locked(stream);
    status = notify == LIB_NULL ? LIB_STATUS_OK : stream->failure;
    lib_base_sync_mutex_unlock(stream->lock);
    return status;
}

lib_status lib_audio_pcm_stream_wait_writable(lib_audio_pcm_stream *stream)
{
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    for (;;) {
        lib_status status;
        lib_base_sync_wait_result result;

        if (lib_atomic_i32_exchange_explicit(&stream->wait_cancelled, 0,
                LIB_MEMORY_ORDER_ACQ_REL) != 0) return LIB_STATUS_INVALID_STATE;
        lib_base_sync_mutex_lock(stream->lock);
        status = stream->failure;
        if (status == LIB_STATUS_OK && stream->active == LIB_FALSE)
            status = LIB_STATUS_INVALID_STATE;
        if (status == LIB_STATUS_OK &&
            lib_audio_pcm_stream_queued(stream) < LIB_AUDIO_PCM_STREAM_QUEUE_CAPACITY) {
            lib_base_sync_mutex_unlock(stream->lock);
            return LIB_STATUS_OK;
        }
        lib_base_sync_mutex_unlock(stream->lock);
        if (status != LIB_STATUS_OK) return status;
        result = lib_base_sync_wait_any(&stream->space, 1u, stream->worker,
            LIB_UINT32_MAX, LIB_NULL);
        if (result != LIB_BASE_SYNC_WAIT_SIGNALED) return LIB_STATUS_IO_ERROR;
    }
}

lib_status lib_audio_pcm_stream_cancel_wait(lib_audio_pcm_stream *stream)
{
    lib_status status;
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_atomic_i32_store_explicit(&stream->wait_cancelled, 1,
        LIB_MEMORY_ORDER_RELEASE);
    lib_base_sync_mutex_lock(stream->lock);
    status = lib_audio_pcm_stream_signal_locked(stream, stream->space);
    lib_base_sync_mutex_unlock(stream->lock);
    return status;
}

static lib_status lib_audio_pcm_stream_prepare_locked(lib_audio_pcm_stream *stream,
    lib_audio_pcm_stream_control control, const lib_u16 *gains, const lib_u32 *pending)
{
    if (control == LIB_AUDIO_PCM_STREAM_CONTROL_CLEAR && stream->progress.epoch == LIB_UINT64_MAX)
        return LIB_STATUS_LIMIT_EXCEEDED;
    if (lib_base_sync_event_reset(stream->control_done) != LIB_STATUS_OK)
        return LIB_STATUS_IO_ERROR;
    /* Flush drains the FIFO through normal writable waits. */
    if (control == LIB_AUDIO_PCM_STREAM_CONTROL_FLUSH) return LIB_STATUS_OK;
    if (lib_audio_pcm_platform_stream_cancel_wait(stream->platform) != LIB_STATUS_OK)
        return LIB_STATUS_IO_ERROR;
    if (control == LIB_AUDIO_PCM_STREAM_CONTROL_CLEAR) {
        lib_u64 accepted = stream->progress.accepted_frames;
        stream->clear_after = pending && accepted > *pending ? accepted - *pending : 0u;
    } else {
        lib_memory_copy(stream->gain.channels, gains,
            stream->channel_count * sizeof(*gains));
    }
    return LIB_STATUS_OK;
}

static lib_status lib_audio_pcm_stream_control_request(lib_audio_pcm_stream *stream,
    lib_audio_pcm_stream_control control, const lib_u16 *gains, lib_u32 *pending)
{
    lib_base_sync_wait_result result;
    lib_status status;

    lib_base_sync_mutex_lock(stream->lock);
    status = stream->failure;
    if (status == LIB_STATUS_OK && control == LIB_AUDIO_PCM_STREAM_CONTROL_FLUSH && !stream->active)
        status = LIB_STATUS_INVALID_STATE;
    if (status != LIB_STATUS_OK || (control == LIB_AUDIO_PCM_STREAM_CONTROL_FLUSH && !lib_audio_pcm_stream_queued(stream))) {
        lib_base_sync_mutex_unlock(stream->lock);
        return status;
    }
    status = lib_audio_pcm_stream_prepare_locked(stream, control, gains, pending);
    if (status != LIB_STATUS_OK) {
        lib_base_sync_mutex_unlock(stream->lock);
        return status;
    }
    stream->control = control;
    status = lib_audio_pcm_stream_signal_locked(stream, stream->wake);
    lib_base_sync_mutex_unlock(stream->lock);
    if (status != LIB_STATUS_OK) return status;
    result = lib_base_sync_wait_any(&stream->control_done, 1u, stream->worker,
        LIB_UINT32_MAX, LIB_NULL);
    lib_base_sync_mutex_lock(stream->lock);
    if (result != LIB_BASE_SYNC_WAIT_SIGNALED)
        lib_audio_pcm_stream_fail_locked(stream, LIB_STATUS_IO_ERROR);
    status = stream->failure;
    if (status == LIB_STATUS_OK && control == LIB_AUDIO_PCM_STREAM_CONTROL_CLEAR) {
        if (pending) {
            *pending = (lib_u32)stream->discarded;
            stream->active = LIB_FALSE;
        }
        status = lib_audio_pcm_stream_signal_locked(stream, stream->space);
    }
    lib_base_sync_mutex_unlock(stream->lock);
    return status;
}

lib_status lib_audio_pcm_stream_pause(lib_audio_pcm_stream *stream, lib_u32 *pending)
{
    if (stream == LIB_NULL || pending == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_audio_pcm_stream_control_request(stream,
        LIB_AUDIO_PCM_STREAM_CONTROL_CLEAR, LIB_NULL, pending);
}

lib_status lib_audio_pcm_stream_clear(lib_audio_pcm_stream *stream)
{
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_audio_pcm_stream_control_request(stream,
        LIB_AUDIO_PCM_STREAM_CONTROL_CLEAR, LIB_NULL, LIB_NULL);
}

lib_status lib_audio_pcm_stream_set_gain(lib_audio_pcm_stream *stream,
    const lib_u16 *gains, lib_u32 channel_count)
{
    if (stream == LIB_NULL || gains == LIB_NULL ||
        channel_count != stream->channel_count) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_audio_pcm_stream_control_request(stream, LIB_AUDIO_PCM_STREAM_CONTROL_GAIN, gains, LIB_NULL);
}

lib_status lib_audio_pcm_stream_flush(lib_audio_pcm_stream *stream)
{
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_audio_pcm_stream_control_request(stream, LIB_AUDIO_PCM_STREAM_CONTROL_FLUSH, LIB_NULL, LIB_NULL);
}

lib_status lib_audio_pcm_stream_set_active(lib_audio_pcm_stream *stream, lib_bool active)
{
    lib_status status;

    if (stream == LIB_NULL || (active != LIB_FALSE && active != LIB_TRUE))
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(stream->lock);
    status = stream->failure;
    if (status != LIB_STATUS_OK || active == stream->active) {
        lib_base_sync_mutex_unlock(stream->lock);
        return status;
    }
    lib_base_sync_mutex_unlock(stream->lock);
    if (active == LIB_FALSE) {
        status = lib_audio_pcm_stream_flush(stream);
        if (status != LIB_STATUS_OK) return status;
        status = lib_audio_pcm_stream_clear(stream);
        if (status != LIB_STATUS_OK) return status;
    }
    lib_base_sync_mutex_lock(stream->lock);
    stream->active = active;
    lib_base_sync_mutex_unlock(stream->lock);
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_destroy(lib_audio_pcm_stream **stream)
{
    lib_status status;

    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (*stream == LIB_NULL) return LIB_STATUS_OK;
    (void)lib_audio_pcm_stream_cancel_wait(*stream);
    if ((*stream)->worker != LIB_NULL) {
        status = lib_base_sync_task_request_cancel((*stream)->worker);
        if (status != LIB_STATUS_OK) return status;
        status = lib_audio_pcm_platform_stream_cancel_wait((*stream)->platform);
        if (status != LIB_STATUS_OK) return status;
        (void)lib_base_sync_event_signal((*stream)->wake);
        status = lib_base_sync_task_destroy((*stream)->worker);
        if (status != LIB_STATUS_OK) return status;
        (*stream)->worker = LIB_NULL;
    }
    status = lib_audio_pcm_platform_stream_destroy(&(*stream)->platform);
    if (status != LIB_STATUS_OK) return status;
    lib_base_sync_event_destroy((*stream)->control_done);
    lib_base_sync_event_destroy((*stream)->space);
    lib_base_sync_event_destroy((*stream)->wake);
    lib_base_sync_mutex_destroy((*stream)->lock);
    lib_release(*stream);
    *stream = LIB_NULL;
    return LIB_STATUS_OK;
}
