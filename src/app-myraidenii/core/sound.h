#ifndef APP_MYRAIDENII_CORE_SOUND_H
#define APP_MYRAIDENII_CORE_SOUND_H

#include "lib/types/scalar_interface.h"
#include "app-myraidenii/core/audio_interface.h"

/* The Board's guest axis is 16 MHz. The selected sound Z80 is clocked at
 * 28.636363 MHz / 8. This private bridge preserves the fractional phase until
 * the later Z80 owner consumes whole sound clocks. */
enum {
    APP_MYRAIDENII_CORE_SOUND_BOARD_TICKS_PER_SECOND = 16000000u,
    APP_MYRAIDENII_CORE_SOUND_PCM_FRAME_CAPACITY = 4096u,
    APP_MYRAIDENII_CORE_SOUND_PROGRAM_BYTES = 65536u,
    APP_MYRAIDENII_CORE_SOUND_SAMPLE_BYTES = 0x40000u,
    APP_MYRAIDENII_CORE_SOUND_Z80_CLOCK_NUMERATOR = 28636363u,
    APP_MYRAIDENII_CORE_SOUND_Z80_CLOCK_DENOMINATOR =
        8u * APP_MYRAIDENII_CORE_SOUND_BOARD_TICKS_PER_SECOND
};

typedef struct app_myraidenii_core_sound app_myraidenii_core_sound;

/* The finite terminal owner is observable without exposing guest execution data. */
typedef enum app_myraidenii_core_sound_unsupported_category {
    APP_MYRAIDENII_CORE_SOUND_UNSUPPORTED_NONE = 0,
    APP_MYRAIDENII_CORE_SOUND_UNSUPPORTED_DECODER,
    APP_MYRAIDENII_CORE_SOUND_UNSUPPORTED_MAP
} app_myraidenii_core_sound_unsupported_category;

/* Reset clears these aggregate observations. They expose device-path reachability
 * without retaining command bytes, ROM contents, register values or PCM data. */
typedef struct app_myraidenii_core_sound_observation {
    lib_u64 transport_command_reads[2u];
    lib_u64 transport_command_acknowledgements;
    lib_u64 transport_interrupt_accepts;
    lib_u64 ym_address_writes;
    lib_u64 ym_data_writes;
    lib_u64 oki_writes[2u];
    lib_u64 oki_sample_commands[2u];
    lib_u64 oki_voice_selections[2u];
    lib_u64 oki_stops[2u];
    lib_u64 oki_rejected_selections[2u];
    lib_u64 oki_ignored_controls[2u];
    lib_u64 oki_voice_starts[2u];
    lib_u64 pcm_nonzero_frames;
    lib_u8 unsupported_category;
} app_myraidenii_core_sound_observation;

/* These are the Board-owned sides of the fixed Seibu handoff. Sound does not
 * retain a Board pointer outside this explicitly supplied local contract. */
typedef struct app_myraidenii_core_sound_transport {
    void *context;
    lib_status (*command_get)(void *context, lib_u8 index, lib_u8 *out_value);
    lib_status (*response_is_pending)(void *context, lib_bool *out_pending);
    lib_status (*command_acknowledge)(void *context);
    lib_status (*interrupt_is_pending)(void *context, lib_bool *out_pending);
    lib_status (*interrupt_accept)(void *context);
    lib_status (*response_set)(void *context, lib_u8 index, lib_u8 value);
    lib_status (*coin_get)(void *context, lib_u8 *out_value);
} app_myraidenii_core_sound_transport;

typedef struct app_myraidenii_core_sound_config {
    const lib_u8 *program;
    lib_size program_bytes;
    const lib_u8 *samples_1;
    lib_size samples_1_bytes;
    const lib_u8 *samples_2;
    lib_size samples_2_bytes;
    app_myraidenii_core_sound_transport transport;
} app_myraidenii_core_sound_config;

lib_status app_myraidenii_core_sound_create(
    const app_myraidenii_core_sound_config *config, app_myraidenii_core_sound **out_sound);
void app_myraidenii_core_sound_destroy(app_myraidenii_core_sound *sound);
void app_myraidenii_core_sound_reset(app_myraidenii_core_sound *sound);
lib_status app_myraidenii_core_sound_advance(app_myraidenii_core_sound *sound,
    lib_u64 board_ticks);
/* Copies and consumes up to out_frame_capacity interleaved stereo frames from
 * the sole bounded Sound queue. A null output is allowed only for zero
 * capacity. Dropped frames are reported separately so a later Machine owner
 * can distinguish a discontinuity from an empty queue. */
lib_status app_myraidenii_core_sound_pcm_copy(app_myraidenii_core_sound *sound,
    lib_i16 *out_samples, lib_u32 out_frame_capacity, lib_u32 *out_frames,
    lib_u64 *out_dropped_frames);
lib_status app_myraidenii_core_sound_observation_get(const app_myraidenii_core_sound *sound,
    app_myraidenii_core_sound_observation *out_observation);

#endif
