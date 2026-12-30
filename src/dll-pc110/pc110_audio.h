#ifndef DLL_PC110_AUDIO_H
#define DLL_PC110_AUDIO_H

#include "lib/types/atomic_interface.h"
#include "dll-pc110/pc110_es488.h"
#include "dll-pc110/pc110_opl2.h"
#include "lib/audio/pcm/stream_interface.h"

#define DLL_PC110_AUDIO_FRAME_CAPACITY 4096u

typedef struct dll_pc110_audio {
    lib_audio_pcm_stream *stream;
    dll_pc110_es488 *device;
    dll_pc110_opl2 *opl2;
    lib_i16 frames[DLL_PC110_AUDIO_FRAME_CAPACITY];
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
} dll_pc110_audio;

lib_status dll_pc110_audio_open(dll_pc110_audio *audio, dll_pc110_es488 *device,
    dll_pc110_opl2 *opl2);
lib_status dll_pc110_audio_advance(dll_pc110_audio *audio, lib_u64 tick);
lib_bool dll_pc110_audio_needs_deadline(const dll_pc110_audio *audio, lib_u64 tick);
lib_status dll_pc110_audio_pump(dll_pc110_audio *audio, lib_u64 tick);
lib_status dll_pc110_audio_wait(dll_pc110_audio *audio);
lib_status dll_pc110_audio_active(dll_pc110_audio *audio, lib_bool enabled);
void dll_pc110_audio_interrupt(dll_pc110_audio *audio);
lib_status dll_pc110_audio_close(dll_pc110_audio *audio);

#endif
