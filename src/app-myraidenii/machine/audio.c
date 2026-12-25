#include "lib/types/memory_interface.h"
#include "app-myraidenii/machine/audio_interface.h"

struct app_myraidenii_machine_audio {
    app_myraidenii_core_board *board;
    lib_audio_pcm_stream *stream;
    lib_i16 staging[LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION *
        APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS];
    lib_u32 read;
    lib_u32 count;
};

/* Drain any retained suffix before borrowing the next board block. This
 * leaves at most one contiguous submission pending, even after backpressure. */
static lib_status app_myraidenii_machine_audio_submit(app_myraidenii_machine_audio *audio)
{
    lib_u32 accepted;
    lib_status status = lib_audio_pcm_stream_enqueue(audio->stream,
        audio->staging + audio->read * APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS,
        audio->count, &accepted);

    audio->read += accepted;
    audio->count -= accepted;
    if (status != LIB_STATUS_OK) return status;
    return audio->count == 0u ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
}

lib_status app_myraidenii_machine_audio_create(app_myraidenii_core_board *board,
    lib_audio_pcm_stream *stream, app_myraidenii_machine_audio **out_audio)
{
    app_myraidenii_machine_audio *audio;

    if (out_audio == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_audio = LIB_NULL;
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    audio = lib_allocate_zero(1u, sizeof(*audio));
    if (audio == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    audio->board = board;
    audio->stream = stream;
    *out_audio = audio;
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_machine_audio_drain(app_myraidenii_machine_audio *audio)
{
    lib_u32 frames;
    lib_u64 dropped;
    lib_status status;

    if (audio == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (audio->count != 0u) {
        status = app_myraidenii_machine_audio_submit(audio);
        if (status != LIB_STATUS_OK) return status;
    }
    status = app_myraidenii_core_board_pcm_copy(audio->board, audio->staging,
        LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION, &frames, &dropped);
    if (status != LIB_STATUS_OK || audio->stream == LIB_NULL) return status;
    /* Waiting for host capacity cannot recover a board overrun. */
    if (dropped != 0u) return LIB_STATUS_INTERNAL_ERROR;
    if (frames == 0u) return LIB_STATUS_OK;
    audio->read = 0u;
    audio->count = frames;
    return app_myraidenii_machine_audio_submit(audio);
}

lib_status app_myraidenii_machine_audio_clear(app_myraidenii_machine_audio *audio)
{
    lib_i16 discarded[LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION *
        APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS];
    lib_u32 frames;
    lib_u64 dropped;
    lib_status status;

    if (audio == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = audio->stream == LIB_NULL ? LIB_STATUS_OK :
        lib_audio_pcm_stream_clear(audio->stream);
    if (status != LIB_STATUS_OK) return status;
    do {
        status = app_myraidenii_core_board_pcm_copy(audio->board, discarded,
            LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION, &frames, &dropped);
        if (status != LIB_STATUS_OK) return status;
    } while (frames == LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION);
    audio->read = 0u;
    audio->count = 0u;
    return LIB_STATUS_OK;
}

void app_myraidenii_machine_audio_destroy(app_myraidenii_machine_audio *audio)
{
    lib_release(audio);
}
