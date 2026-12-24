#include "lib/audio/midi/output.h"

lib_status lib_audio_midi_platform_wait(lib_audio_midi_output *base, lib_u32 needed)
{ (void)base; (void)needed; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_create(lib_audio_midi_output **out_output)
{ (void)out_output; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_capacity(lib_audio_midi_output *output, lib_u32 *out_free_slots)
{ (void)output; (void)out_free_slots; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_cancel_wait(lib_audio_midi_output *output)
{ (void)output; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_short(lib_audio_midi_output *output, lib_u32 packed)
{ (void)output; (void)packed; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_submit(lib_audio_midi_output *base,
    const lib_u8 *bytes, lib_u32 count)
{ (void)base; (void)bytes; (void)count; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_reset(lib_audio_midi_output *base)
{ (void)base; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_get_volume(lib_audio_midi_output *base,
    lib_u16 *out_left, lib_u16 *out_right)
{ (void)base; (void)out_left; (void)out_right; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_set_volume(lib_audio_midi_output *base,
    lib_u16 left, lib_u16 right)
{ (void)base; (void)left; (void)right; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_midi_platform_close(lib_audio_midi_output *base)
{ (void)base; return LIB_STATUS_UNSUPPORTED; }
