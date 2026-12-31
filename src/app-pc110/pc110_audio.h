#ifndef APP_PC110_AUDIO_H
#define APP_PC110_AUDIO_H

#include "lib/types/atomic_interface.h"
#include "app-pc110/pc110_es488.h"
#include "app-pc110/pc110_opl2.h"
#include "lib/audio/pcm/stream_interface.h"

#define APP_PC110_AUDIO_FRAME_CAPACITY 4096u

typedef struct app_pc110_audio {
    lib_audio_pcm_stream *stream;
    app_pc110_es488 *device;
    app_pc110_opl2 *opl2;
    lib_i16 frames[APP_PC110_AUDIO_FRAME_CAPACITY];
    lib_u32 read;
    lib_u32 count;
    lib_u64 next_tick;
    lib_u64 pcm_until;
    lib_u64 reset_epoch;
    lib_u32 tick_phase;
    lib_i16 pcm_sample;
    lib_bool clock_valid;
    lib_bool clear_pending;
    lib_status failure;
    lib_atomic_i32 interrupt_failure;
} app_pc110_audio;

lib_status app_pc110_audio_open(app_pc110_audio *audio, app_pc110_es488 *device,
    app_pc110_opl2 *opl2);
lib_status app_pc110_audio_advance(app_pc110_audio *audio, lib_u64 tick);
lib_bool app_pc110_audio_needs_deadline(const app_pc110_audio *audio, lib_u64 tick);
lib_status app_pc110_audio_pump(app_pc110_audio *audio, lib_u64 tick);
lib_status app_pc110_audio_wait(app_pc110_audio *audio);
lib_status app_pc110_audio_active(app_pc110_audio *audio, lib_bool enabled);
void app_pc110_audio_interrupt(app_pc110_audio *audio);
lib_status app_pc110_audio_close(app_pc110_audio *audio);

#endif
