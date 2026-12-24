#ifndef LIB_AUDIO_MIDI_OUTPUT_H
#define LIB_AUDIO_MIDI_OUTPUT_H

#include "lib/audio/midi/output_interface.h"

lib_status lib_audio_midi_short_pack(const lib_u8 *bytes, lib_u32 count,
    lib_u32 *out_packed);
lib_status lib_audio_midi_sysex_validate(const lib_u8 *bytes, lib_u32 count);

struct lib_audio_midi_output { lib_status failure; };

lib_status lib_audio_midi_platform_wait(lib_audio_midi_output *base, lib_u32 needed);
lib_status lib_audio_midi_platform_create(lib_audio_midi_output **out_output);
lib_status lib_audio_midi_platform_capacity(lib_audio_midi_output *output, lib_u32 *out_free_slots);
lib_status lib_audio_midi_platform_cancel_wait(lib_audio_midi_output *output);
lib_status lib_audio_midi_platform_short(lib_audio_midi_output *output, lib_u32 packed);
lib_status lib_audio_midi_platform_submit(lib_audio_midi_output *base,
    const lib_u8 *bytes, lib_u32 count);
lib_status lib_audio_midi_platform_reset(lib_audio_midi_output *base);
lib_status lib_audio_midi_platform_get_volume(lib_audio_midi_output *base,
    lib_u16 *out_left, lib_u16 *out_right);
lib_status lib_audio_midi_platform_set_volume(lib_audio_midi_output *base,
    lib_u16 left, lib_u16 right);
lib_status lib_audio_midi_platform_close(lib_audio_midi_output *base);

#endif
