#include "lib/audio/midi/output.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

typedef struct {
    lib_audio_midi_output base;
    lib_u16 left, right;
} lib_audio_midi_test_sink;

lib_status lib_audio_midi_platform_create(lib_audio_midi_output **out_output)
{
    *out_output = lib_allocate_zero(1, sizeof(lib_audio_midi_test_sink));
    return *out_output ? LIB_STATUS_OK : LIB_STATUS_NO_MEMORY;
}
lib_status lib_audio_midi_platform_close(lib_audio_midi_output *output)
{ lib_release(output); return LIB_STATUS_OK; }
lib_status lib_audio_midi_platform_short(lib_audio_midi_output *output, lib_u32 packed)
{ lib_test_assert(output && (packed & 0x80u)); return LIB_STATUS_OK; }
lib_status lib_audio_midi_platform_submit(lib_audio_midi_output *output, const lib_u8 *bytes, lib_u32 count)
{
    lib_test_assert(output && bytes && count >= 2 && bytes[0] == 0xf0 && bytes[count - 1] == 0xf7);
    return LIB_STATUS_OK;
}
lib_status lib_audio_midi_platform_capacity(lib_audio_midi_output *output, lib_u32 *out_free_slots)
{ lib_test_assert(output); *out_free_slots = LIB_AUDIO_MIDI_SYSEX_CAPACITY; return LIB_STATUS_OK; }
lib_status lib_audio_midi_platform_wait(lib_audio_midi_output *output, lib_u32 needed)
{ lib_test_assert(output && needed <= LIB_AUDIO_MIDI_SYSEX_CAPACITY); return LIB_STATUS_OK; }
lib_status lib_audio_midi_platform_cancel_wait(lib_audio_midi_output *output)
{ lib_test_assert(output); return LIB_STATUS_OK; }
lib_status lib_audio_midi_platform_reset(lib_audio_midi_output *output)
{ lib_test_assert(output); return LIB_STATUS_OK; }
lib_status lib_audio_midi_platform_get_volume(lib_audio_midi_output *output, lib_u16 *out_left, lib_u16 *out_right)
{
    lib_audio_midi_test_sink *sink = (lib_audio_midi_test_sink *)output;
    *out_left = sink->left; *out_right = sink->right;
    return LIB_STATUS_OK;
}
lib_status lib_audio_midi_platform_set_volume(lib_audio_midi_output *output, lib_u16 left, lib_u16 right)
{
    lib_audio_midi_test_sink *sink = (lib_audio_midi_test_sink *)output;
    sink->left = left; sink->right = right;
    return LIB_STATUS_OK;
}
