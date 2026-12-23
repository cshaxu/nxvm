#ifndef LIB_AUDIO_PCM_STREAM_H
#define LIB_AUDIO_PCM_STREAM_H

#include "lib/types/atomic_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "lib/base/sync_interface.h"

typedef struct audio_pcm_stream_platform audio_pcm_stream_platform;

enum {
    AUDIO_PCM_STREAM_PLAY_BATCH = 1024u,
    AUDIO_PCM_STREAM_QUEUE_CAPACITY = 4096u
};

typedef enum audio_pcm_stream_control {
    AUDIO_PCM_STREAM_CONTROL_NONE,
    AUDIO_PCM_STREAM_CONTROL_CLEAR,
    AUDIO_PCM_STREAM_CONTROL_GAIN,
    AUDIO_PCM_STREAM_CONTROL_FLUSH
} audio_pcm_stream_control;

typedef struct audio_pcm_gain {
    lib_u16 channels[2];
} audio_pcm_gain;

/* Render directly into the endpoint before native channel conversion. */
static inline void audio_pcm_render(lib_i16 *destination, const lib_i16 *source,
    lib_u32 frames, lib_u32 channels, audio_pcm_gain gain)
{
    lib_size i;
    for (i = 0; i < (lib_size)frames * channels; ++i)
        destination[i] = (lib_i16)((lib_i32)source[i] * gain.channels[i % channels] / 65535);
}

struct lib_audio_pcm_stream {
    audio_pcm_stream_platform *platform;
    base_sync_mutex *lock;
    base_sync_event *wake;
    base_sync_event *space;
    base_sync_event *control_done;
    base_sync_task *worker;
    lib_i16 samples[AUDIO_PCM_STREAM_QUEUE_CAPACITY * 2u];
    lib_audio_pcm_progress progress;
    lib_audio_pcm_notify notify;
    void *notify_context;
    lib_u32 channel_count;
    audio_pcm_gain gain;
    audio_pcm_stream_control control;
    lib_u64 clear_after;
    lib_u64 discarded;
    lib_atomic_i32 wait_cancelled;
    lib_bool active;
    lib_status failure;
};

/* The stream supplies validated arguments. Only the worker accesses the
 * endpoint, between successful attach and its matching detach. Cancel uses
 * the independent interruption handle until worker shutdown. */
lib_status audio_pcm_stream_platform_create(const lib_audio_pcm_stream_options *options,
    audio_pcm_stream_platform **out_platform);
lib_status audio_pcm_stream_platform_worker_attach(audio_pcm_stream_platform *platform);
void audio_pcm_stream_platform_worker_detach(audio_pcm_stream_platform *platform);
lib_status audio_pcm_stream_platform_enqueue(audio_pcm_stream_platform *platform,
    const lib_i16 *samples, audio_pcm_gain gain, lib_u32 frame_count,
    lib_u32 writable, lib_u32 *out_accepted_frames);
lib_status audio_pcm_stream_platform_wait_writable(audio_pcm_stream_platform *platform,
    lib_u32 *out_writable);
lib_status audio_pcm_stream_platform_wait_progress(audio_pcm_stream_platform *platform);
lib_status audio_pcm_stream_platform_progress(audio_pcm_stream_platform *platform,
    lib_u64 *out_submitted, lib_u64 *out_consumed);
lib_status audio_pcm_stream_platform_cancel_wait(audio_pcm_stream_platform *platform);
lib_status audio_pcm_stream_platform_clear(audio_pcm_stream_platform *platform, lib_u64 *consumed);
/* Detached platform storage is consumed even when native handle cleanup fails.
 * An attached platform is rejected without consumption. */
lib_status audio_pcm_stream_platform_destroy(audio_pcm_stream_platform **platform);

#endif
