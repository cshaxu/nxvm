#include "lib/audio/midi/output.h"

lib_status lib_audio_midi_short_pack(const lib_u8 *bytes, lib_u32 count,
    lib_u32 *out_packed)
{
    lib_u32 expected, packed;
    static const lib_u8 system_length[16] = {
        [0x1] = 2, [0x2] = 3, [0x3] = 2, [0x6] = 1, [0x8] = 1,
        [0xa] = 1, [0xb] = 1, [0xc] = 1, [0xe] = 1, [0xf] = 1
    };
    if (!bytes || !count || bytes[0] < 0x80) return LIB_STATUS_INVALID_ARGUMENT;
    if (bytes[0] >= 0xf0)
        expected = system_length[bytes[0] - 0xf0];
    else
        expected = (bytes[0] & 0xe0) == 0xc0 ? 2 : 3;
    if (count != expected) return LIB_STATUS_INVALID_ARGUMENT;
    packed = bytes[0];
    for (lib_u32 i = 1; i < count; ++i) {
        if (bytes[i] >= 0x80) return LIB_STATUS_INVALID_ARGUMENT;
        packed |= (lib_u32)bytes[i] << (8 * i);
    }
    *out_packed = packed;
    return LIB_STATUS_OK;
}

lib_status lib_audio_midi_sysex_validate(const lib_u8 *bytes, lib_u32 count)
{
    if (!bytes || count < 2) return LIB_STATUS_INVALID_ARGUMENT;
    if (count > LIB_AUDIO_MIDI_SYSEX_MAX_BYTES) return LIB_STATUS_UNSUPPORTED;
    if (bytes[0] != 0xf0 || bytes[count - 1] != 0xf7)
        return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_u32 i = 1; i + 1 < count; ++i)
        if (bytes[i] >= 0x80) return LIB_STATUS_INVALID_ARGUMENT;
    return LIB_STATUS_OK;
}

static lib_status lib_audio_midi_failure(lib_audio_midi_output *output,
    lib_status status)
{
    if (status != LIB_STATUS_INVALID_STATE && status != LIB_STATUS_LIMIT_EXCEEDED &&
        output->failure == LIB_STATUS_OK)
        output->failure = status;
    return status;
}

lib_status lib_audio_midi_output_create(lib_audio_midi_output **out_output)
{
    if (!out_output) return LIB_STATUS_INVALID_ARGUMENT;
    *out_output = LIB_NULL;
    return lib_audio_midi_platform_create(out_output);
}

lib_status lib_audio_midi_output_query_capacity(lib_audio_midi_output *output,
    lib_u32 *out_free_slots)
{
    if (!output || !out_free_slots) return LIB_STATUS_INVALID_ARGUMENT;
    *out_free_slots = 0;
    if (output->failure != LIB_STATUS_OK) return output->failure;
    return lib_audio_midi_failure(output, lib_audio_midi_platform_capacity(output, out_free_slots));
}

lib_status lib_audio_midi_output_wait_writable(lib_audio_midi_output *output)
{
    if (!output) return LIB_STATUS_INVALID_ARGUMENT;
    if (output->failure != LIB_STATUS_OK) return output->failure;
    return lib_audio_midi_failure(output, lib_audio_midi_platform_wait(output, 1));
}

lib_status lib_audio_midi_output_cancel_wait(lib_audio_midi_output *output)
{
    if (!output) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_audio_midi_platform_cancel_wait(output);
}

lib_status lib_audio_midi_output_send_short(lib_audio_midi_output *output,
    const lib_u8 *bytes, lib_u32 count)
{
    lib_u32 packed;
    if (!output) return LIB_STATUS_INVALID_ARGUMENT;
    lib_status status = lib_audio_midi_short_pack(bytes, count, &packed);
    if (status != LIB_STATUS_OK) return status;
    if (output->failure != LIB_STATUS_OK) return output->failure;
    if (bytes[0] < 0xf8) {
        status = lib_audio_midi_platform_wait(output, LIB_AUDIO_MIDI_SYSEX_CAPACITY);
        if (status != LIB_STATUS_OK) return lib_audio_midi_failure(output, status);
    }
    return lib_audio_midi_failure(output, lib_audio_midi_platform_short(output, packed));
}

lib_status lib_audio_midi_output_send_sysex(lib_audio_midi_output *output,
    const lib_u8 *bytes, lib_u32 count)
{
    if (!output) return LIB_STATUS_INVALID_ARGUMENT;
    lib_status status = lib_audio_midi_sysex_validate(bytes, count);
    if (status != LIB_STATUS_OK) return status;
    if (output->failure != LIB_STATUS_OK) return output->failure;
    status = lib_audio_midi_platform_submit(output, bytes, count);
    return lib_audio_midi_failure(output, status);
}

lib_status lib_audio_midi_output_prepare_destroy(lib_audio_midi_output *output)
{
    if (!output) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_audio_midi_failure(output, lib_audio_midi_platform_reset(output));
}

lib_status lib_audio_midi_output_reset(lib_audio_midi_output *output)
{
    if (output && output->failure != LIB_STATUS_OK) return output->failure;
    return lib_audio_midi_output_prepare_destroy(output);
}

lib_status lib_audio_midi_output_get_volume(lib_audio_midi_output *output,
    lib_u16 *out_left, lib_u16 *out_right)
{
    if (!output || !out_left || !out_right) return LIB_STATUS_INVALID_ARGUMENT;
    if (output->failure != LIB_STATUS_OK) return output->failure;
    lib_status status = lib_audio_midi_platform_get_volume(output, out_left, out_right);
    return status == LIB_STATUS_UNSUPPORTED ? status : lib_audio_midi_failure(output, status);
}

lib_status lib_audio_midi_output_set_volume(lib_audio_midi_output *output,
    lib_u16 left, lib_u16 right)
{
    if (!output) return LIB_STATUS_INVALID_ARGUMENT;
    if (output->failure != LIB_STATUS_OK) return output->failure;
    lib_status status = lib_audio_midi_platform_set_volume(output, left, right);
    return status == LIB_STATUS_UNSUPPORTED ? status : lib_audio_midi_failure(output, status);
}

lib_status lib_audio_midi_output_destroy(lib_audio_midi_output **output)
{
    if (!output) return LIB_STATUS_INVALID_ARGUMENT;
    if (!*output) return LIB_STATUS_OK;
    lib_status status = lib_audio_midi_output_prepare_destroy(*output);
    return status == LIB_STATUS_OK ? lib_audio_midi_output_destroy_prepared(output) : status;
}

lib_status lib_audio_midi_output_destroy_prepared(lib_audio_midi_output **output)
{
    lib_status status = lib_audio_midi_platform_close(*output);
    if (status != LIB_STATUS_OK) return lib_audio_midi_failure(*output, status);
    *output = LIB_NULL;
    return LIB_STATUS_OK;
}
