#include "lib/types/test_interface.h"
#include "lib/audio/pcm/linux/stream.c"

int main(void)
{
    lib_audio_pcm_stream_options options = { 44100u, 2u };
    lib_audio_pcm_stream *stream = (void *)&stream;
    lib_audio_pcm_stream_platform *platform = (void *)&platform;
    lib_u32 accepted = 7u;
    lib_u64 submitted = 8u, consumed = 9u;
    lib_test_assert(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(stream == LIB_NULL);
    lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(platform == LIB_NULL);
    lib_test_assert(lib_audio_pcm_platform_stream_cancel_wait(platform) == LIB_STATUS_INVALID_ARGUMENT);
    platform = &(lib_audio_pcm_stream_platform){0};
    lib_test_assert(lib_audio_pcm_platform_stream_worker_attach(platform) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(lib_audio_pcm_platform_stream_enqueue(platform, (lib_i16[2]){0}, (lib_audio_pcm_gain){{0}}, 1u, 1u, &accepted) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(accepted == 0u);
    lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(submitted == 0u && consumed == 0u);
    lib_test_assert(lib_audio_pcm_platform_stream_wait_writable(platform, &accepted) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(lib_audio_pcm_platform_stream_wait_progress(platform) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(lib_audio_pcm_platform_stream_cancel_wait(platform) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(lib_audio_pcm_platform_stream_clear(platform, &consumed) == LIB_STATUS_UNSUPPORTED);
    lib_audio_pcm_platform_stream_worker_detach(platform);
    lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_OK);
    lib_test_assert(platform == LIB_NULL);
    return 0;
}
