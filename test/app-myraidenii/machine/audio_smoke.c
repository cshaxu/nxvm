#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "app-myraidenii/machine/audio_interface.h"

static lib_i16 app_myraidenii_test_machine_source[3u * APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS] = {
    1, -1, 2, -2, 3, -3
};
static lib_u32 app_myraidenii_test_machine_source_read;
static lib_u32 app_myraidenii_test_machine_source_count;
static lib_u64 app_myraidenii_test_machine_source_dropped;
static lib_u32 app_myraidenii_test_machine_accepted_script[4u];
static lib_u32 app_myraidenii_test_machine_accepted_index;
static lib_i16 app_myraidenii_test_machine_submitted[3u * APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS];
static lib_u32 app_myraidenii_test_machine_submitted_count;
static lib_status app_myraidenii_test_machine_enqueue_status;
static lib_status app_myraidenii_test_machine_clear_status = LIB_STATUS_OK;

lib_status app_myraidenii_core_board_pcm_copy(app_myraidenii_core_board *board,
    lib_i16 *out_samples, lib_u32 capacity, lib_u32 *out_frames, lib_u64 *out_dropped)
{
    lib_u32 frames;

    if (board == LIB_NULL || out_samples == LIB_NULL || out_frames == LIB_NULL ||
        out_dropped == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    frames = app_myraidenii_test_machine_source_count - app_myraidenii_test_machine_source_read;
    if (frames > capacity) frames = capacity;
    for (lib_u32 index = 0u; index < frames; ++index) {
        for (lib_u32 channel = 0u; channel < APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS; ++channel)
            out_samples[index * APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS + channel] =
                app_myraidenii_test_machine_source_read + index < 3u ?
                    app_myraidenii_test_machine_source[(app_myraidenii_test_machine_source_read + index) * APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS + channel] : 0;
    }
    app_myraidenii_test_machine_source_read += frames;
    *out_frames = frames;
    *out_dropped = app_myraidenii_test_machine_source_dropped;
    app_myraidenii_test_machine_source_dropped = 0u;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_enqueue(lib_audio_pcm_stream *stream,
    const lib_i16 *samples, lib_u32 frames, lib_u32 *out_accepted)
{
    lib_u32 accepted;

    if (stream == LIB_NULL || samples == LIB_NULL || out_accepted == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    accepted = app_myraidenii_test_machine_accepted_script[app_myraidenii_test_machine_accepted_index++];
    if (accepted > frames) accepted = frames;
    lib_memory_copy(app_myraidenii_test_machine_submitted + app_myraidenii_test_machine_submitted_count * APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS,
        samples, (lib_size)accepted * APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS * sizeof(*samples));
    app_myraidenii_test_machine_submitted_count += accepted;
    *out_accepted = accepted;
    if (app_myraidenii_test_machine_enqueue_status != LIB_STATUS_OK) return app_myraidenii_test_machine_enqueue_status;
    return accepted == frames ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
}

lib_status lib_audio_pcm_stream_clear(lib_audio_pcm_stream *stream)
{
    return stream == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT : app_myraidenii_test_machine_clear_status;
}

static void app_myraidenii_test_machine_reset_fixture(void)
{
    app_myraidenii_test_machine_source_read = 0u;
    app_myraidenii_test_machine_source_count = 3u;
    app_myraidenii_test_machine_source_dropped = 0u;
    app_myraidenii_test_machine_accepted_index = 0u;
    app_myraidenii_test_machine_submitted_count = 0u;
    app_myraidenii_test_machine_clear_status = LIB_STATUS_OK;
    app_myraidenii_test_machine_enqueue_status = LIB_STATUS_OK;
    lib_memory_set(app_myraidenii_test_machine_accepted_script, 0u, sizeof(app_myraidenii_test_machine_accepted_script));
    lib_memory_set(app_myraidenii_test_machine_submitted, 0u, sizeof(app_myraidenii_test_machine_submitted));
}

static lib_i32 app_myraidenii_test_machine_audio_retains_partial_prefix_suffix(lib_status first_status)
{
    app_myraidenii_machine_audio *audio = LIB_NULL;
    const app_myraidenii_core_board *board = (const app_myraidenii_core_board *)(lib_uptr)1u;
    const lib_audio_pcm_stream *stream = (const lib_audio_pcm_stream *)(lib_uptr)1u;
    lib_i32 failed = 1;

    app_myraidenii_test_machine_reset_fixture();
    app_myraidenii_test_machine_enqueue_status = first_status;
    app_myraidenii_test_machine_accepted_script[0u] = 1u;
    app_myraidenii_test_machine_accepted_script[1u] = 2u;
    if (app_myraidenii_machine_audio_create((app_myraidenii_core_board *)board,
            (lib_audio_pcm_stream *)stream, &audio) != LIB_STATUS_OK ||
        app_myraidenii_machine_audio_drain(audio) != first_status)
        goto done;
    app_myraidenii_test_machine_enqueue_status = LIB_STATUS_OK;
    if (app_myraidenii_test_machine_source_read != 3u || app_myraidenii_test_machine_submitted_count != 1u || app_myraidenii_test_machine_submitted[0u] != 1 ||
        app_myraidenii_test_machine_submitted[1u] != -1 || app_myraidenii_machine_audio_drain(audio) != LIB_STATUS_OK ||
        app_myraidenii_test_machine_submitted_count != 3u || lib_memory_compare(app_myraidenii_test_machine_submitted, app_myraidenii_test_machine_source, sizeof(app_myraidenii_test_machine_source)) != 0)
        goto done;
    failed = 0;
done:
    app_myraidenii_machine_audio_destroy(audio);
    return failed;
}

static lib_i32 app_myraidenii_test_machine_audio_retains_staging_when_clear_fails(void)
{
    app_myraidenii_machine_audio *audio = LIB_NULL;
    const app_myraidenii_core_board *board = (const app_myraidenii_core_board *)(lib_uptr)1u;
    const lib_audio_pcm_stream *stream = (const lib_audio_pcm_stream *)(lib_uptr)1u;
    lib_i32 failed = 1;

    app_myraidenii_test_machine_reset_fixture();
    app_myraidenii_test_machine_accepted_script[0u] = 0u;
    app_myraidenii_test_machine_accepted_script[1u] = 3u;
    if (app_myraidenii_machine_audio_create((app_myraidenii_core_board *)board,
            (lib_audio_pcm_stream *)stream, &audio) != LIB_STATUS_OK ||
        app_myraidenii_machine_audio_drain(audio) != LIB_STATUS_LIMIT_EXCEEDED)
        goto done;
    app_myraidenii_test_machine_clear_status = LIB_STATUS_IO_ERROR;
    if (app_myraidenii_machine_audio_clear(audio) != LIB_STATUS_IO_ERROR ||
        app_myraidenii_machine_audio_drain(audio) != LIB_STATUS_OK || app_myraidenii_test_machine_submitted_count != 3u ||
        lib_memory_compare(app_myraidenii_test_machine_submitted, app_myraidenii_test_machine_source, sizeof(app_myraidenii_test_machine_source)) != 0)
        goto done;
    failed = 0;
done:
    app_myraidenii_machine_audio_destroy(audio);
    return failed;
}

static lib_i32 app_myraidenii_test_machine_audio_discards_without_host_stream(void)
{
    app_myraidenii_machine_audio *audio = LIB_NULL;
    const app_myraidenii_core_board *board = (const app_myraidenii_core_board *)(lib_uptr)1u;
    lib_i32 failed = 1;

    app_myraidenii_test_machine_reset_fixture();
    app_myraidenii_test_machine_source_dropped = 1u;
    if (app_myraidenii_machine_audio_create((app_myraidenii_core_board *)board, LIB_NULL,
            &audio) != LIB_STATUS_OK || app_myraidenii_machine_audio_drain(audio) != LIB_STATUS_OK ||
        app_myraidenii_test_machine_source_read != 3u || app_myraidenii_test_machine_submitted_count != 0u ||
        app_myraidenii_machine_audio_clear(audio) != LIB_STATUS_OK)
        goto done;
    failed = 0;
done:
    app_myraidenii_machine_audio_destroy(audio);
    return failed;
}

static lib_i32 app_myraidenii_test_machine_audio_reports_irrecoverable_board_loss(void)
{
    app_myraidenii_machine_audio *audio = LIB_NULL;
    lib_i32 failed = 1;

    app_myraidenii_test_machine_reset_fixture();
    app_myraidenii_test_machine_source_dropped = 1u;
    if (app_myraidenii_machine_audio_create((app_myraidenii_core_board *)(lib_uptr)1u,
            (lib_audio_pcm_stream *)(lib_uptr)1u, &audio) != LIB_STATUS_OK ||
        app_myraidenii_machine_audio_drain(audio) != LIB_STATUS_INTERNAL_ERROR ||
        app_myraidenii_test_machine_submitted_count != 0u) goto done;
    failed = 0;
done:
    app_myraidenii_machine_audio_destroy(audio);
    return failed;
}

static lib_i32 app_myraidenii_test_machine_audio_clear_discards_board_pcm(void)
{
    app_myraidenii_machine_audio *audio = LIB_NULL;
    const app_myraidenii_core_board *board = (const app_myraidenii_core_board *)(lib_uptr)1u;
    const lib_audio_pcm_stream *stream = (const lib_audio_pcm_stream *)(lib_uptr)1u;
    lib_i32 failed = 1;

    app_myraidenii_test_machine_reset_fixture();
    app_myraidenii_test_machine_source_count = LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION + 1u;
    if (app_myraidenii_machine_audio_create((app_myraidenii_core_board *)board,
            (lib_audio_pcm_stream *)stream, &audio) != LIB_STATUS_OK)
        goto done;
    app_myraidenii_test_machine_clear_status = LIB_STATUS_IO_ERROR;
    if (app_myraidenii_machine_audio_clear(audio) != LIB_STATUS_IO_ERROR || app_myraidenii_test_machine_source_read != 0u)
        goto done;
    app_myraidenii_test_machine_clear_status = LIB_STATUS_OK;
    if (app_myraidenii_machine_audio_clear(audio) != LIB_STATUS_OK || app_myraidenii_test_machine_source_read != app_myraidenii_test_machine_source_count ||
        app_myraidenii_machine_audio_drain(audio) != LIB_STATUS_OK || app_myraidenii_test_machine_submitted_count != 0u)
        goto done;
    failed = 0;
done:
    app_myraidenii_machine_audio_destroy(audio);
    return failed;
}

int main(void)
{
    if (app_myraidenii_machine_audio_create(LIB_NULL, LIB_NULL, LIB_NULL) !=
        LIB_STATUS_INVALID_ARGUMENT) return 1;
    if (app_myraidenii_test_machine_audio_retains_partial_prefix_suffix(LIB_STATUS_LIMIT_EXCEEDED) != 0 ||
        app_myraidenii_test_machine_audio_retains_partial_prefix_suffix(LIB_STATUS_IO_ERROR) != 0) return 1;
    if (app_myraidenii_test_machine_audio_retains_staging_when_clear_fails() != 0) return 1;
    return app_myraidenii_test_machine_audio_reports_irrecoverable_board_loss() != 0 ||
        app_myraidenii_test_machine_audio_discards_without_host_stream() != 0 ||
        app_myraidenii_test_machine_audio_clear_discards_board_pcm() != 0 ? 1 : 0;
}
