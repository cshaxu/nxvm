#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/audio/midi/output.h"

static void lib_audio_midi_test_check_empty_output(void)
{
    lib_audio_midi_output *output = LIB_NULL;
    lib_u32 count = 9;
    lib_u16 left, right;
    const lib_u8 note[] = {0x90, 60, 127}, sysex[] = {0xf0, 0xf7};
    lib_test_assert(lib_audio_midi_output_create(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_send_short(output, note, 3) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, 2) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_query_capacity(output, &count) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_wait_writable(output) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_cancel_wait(output) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_reset(output) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_prepare_destroy(output) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_get_volume(output, &left, &right) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_set_volume(output, 0, 0) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_destroy(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_destroy(&output) == LIB_STATUS_OK);
}

int main(void)
{
    lib_audio_midi_test_check_empty_output();
    lib_u32 packed = 0;
    lib_u8 bytes[LIB_AUDIO_MIDI_SYSEX_MAX_BYTES + 1] = {0};
    for (lib_u32 status = 0x80; status < 0xf0; ++status) {
        lib_u32 size = (status >> 4 == 0xc || status >> 4 == 0xd) ? 2 : 3;
        bytes[0] = (lib_u8)status;
        bytes[1] = 0x12;
        bytes[2] = 0x34;
        lib_test_assert(lib_audio_midi_short_pack(bytes, size, &packed) == LIB_STATUS_OK);
        lib_test_assert(packed == (status | 0x1200u | (size == 3 ? 0x340000u : 0)));
        lib_test_assert(lib_audio_midi_short_pack(bytes, size - 1, &packed) == LIB_STATUS_INVALID_ARGUMENT);
        bytes[1] = 0x80;
        lib_test_assert(lib_audio_midi_short_pack(bytes, size, &packed) == LIB_STATUS_INVALID_ARGUMENT);
    }
    const lib_u8 lengths[16] = {0, 2, 3, 2, 0, 0, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1};
    for (lib_u32 i = 0; i < 16; ++i) {
        bytes[0] = (lib_u8)(0xf0 + i);
        bytes[1] = bytes[2] = 0;
        for (lib_u32 count = 0; count <= 4; ++count) {
            lib_status expected = count && count == lengths[i] ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT;
            lib_test_assert(lib_audio_midi_short_pack(bytes, count, &packed) == expected);
        }
    }
    bytes[0] = 0xf2;
    bytes[1] = bytes[2] = 0x7f;
    lib_test_assert(lib_audio_midi_short_pack(bytes, 3, &packed) == LIB_STATUS_OK && packed == 0x7f7ff2u);
    bytes[2] = 0x80;
    lib_test_assert(lib_audio_midi_short_pack(bytes, 3, &packed) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_short_pack(LIB_NULL, 1, &packed) == LIB_STATUS_INVALID_ARGUMENT);
    bytes[0] = 0x40;
    lib_test_assert(lib_audio_midi_short_pack(bytes, 1, &packed) == LIB_STATUS_INVALID_ARGUMENT);
    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 0xf0;
    bytes[LIB_AUDIO_MIDI_SYSEX_MAX_BYTES - 1] = 0xf7;
    lib_test_assert(lib_audio_midi_sysex_validate(bytes, LIB_AUDIO_MIDI_SYSEX_MAX_BYTES) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_sysex_validate(bytes, sizeof(bytes)) == LIB_STATUS_UNSUPPORTED);
    bytes[1] = 0xf7;
    lib_test_assert(lib_audio_midi_sysex_validate(bytes, 2) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_sysex_validate(bytes, LIB_AUDIO_MIDI_SYSEX_MAX_BYTES) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_sysex_validate(bytes, 1) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_sysex_validate(LIB_NULL, 2) == LIB_STATUS_INVALID_ARGUMENT);
    return 0;
}
