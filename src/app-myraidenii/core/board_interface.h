#ifndef APP_MYRAIDENII_CORE_BOARD_INTERFACE_H
#define APP_MYRAIDENII_CORE_BOARD_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "app-myraidenii/core/audio_interface.h"
#include "app-myraidenii/core/cop_observation_interface.h"
#include "app-myraidenii/core/graphics_interface.h"
#include "x86-core-base/machine/machine_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct app_myraidenii_core_board app_myraidenii_core_board;

enum {
    APP_MYRAIDENII_CORE_PROGRAM_LANE_BYTES = 0x80000u,
    APP_MYRAIDENII_CORE_PROGRAM_WINDOW_START = 0x20000u,
    APP_MYRAIDENII_CORE_PROGRAM_WINDOW_BYTES = 0x20000u,
    APP_MYRAIDENII_CORE_STATIC_PROGRAM_START = 0x40000u,
    APP_MYRAIDENII_CORE_STATIC_PROGRAM_BYTES = 0xc0000u,
    APP_MYRAIDENII_CORE_PROGRAM_BANK_SELECT_ADDRESS = 0x006cbu,
    APP_MYRAIDENII_CORE_SOUND_START = 0x00700u,
    APP_MYRAIDENII_CORE_SOUND_BYTES = 0x00020u,
    APP_MYRAIDENII_CORE_DIP_SWITCHES_ADDRESS = 0x00740u,
    APP_MYRAIDENII_CORE_PLAYER_INPUTS_ADDRESS = 0x00744u,
    APP_MYRAIDENII_CORE_SYSTEM_INPUTS_ADDRESS = 0x0074cu,
    APP_MYRAIDENII_CORE_MAIN_INTERRUPT_VECTOR = 0x30u
};

typedef enum app_myraidenii_core_board_control {
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_UP = 0,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_DOWN,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_LEFT,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_RIGHT,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_BUTTON_1,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_BUTTON_2,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_UP,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_DOWN,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_LEFT,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_RIGHT,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_BUTTON_1,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_BUTTON_2,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_START_1,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_START_2,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_SERVICE,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_COIN_1,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_COIN_2,
    APP_MYRAIDENII_CORE_BOARD_CONTROL_COUNT
} app_myraidenii_core_board_control;

/* All seven selected-set graphics roles are one immutable input bundle. */
typedef struct app_myraidenii_core_board_graphics_images {
    const lib_u8 *characters;
    const lib_u8 *background_1;
    const lib_u8 *background_2;
    const lib_u8 *sprites_1;
    const lib_u8 *sprites_2;
    const lib_u8 *sprites_3;
    const lib_u8 *sprites_4;
} app_myraidenii_core_board_graphics_images;

/* Program lanes are required and copied while the board is created. Graphics
 * and the sound program are optional only for bounded Core diagnostics; a
 * supplied graphics bundle must be complete. The caller may release all input
 * buffers after success. */
typedef struct app_myraidenii_core_board_config {
    const lib_u8 *program_even;
    const lib_u8 *program_odd;
    lib_size program_lane_bytes;
    const app_myraidenii_core_board_graphics_images *graphics_images;
    const lib_u8 *sound_program;
    lib_size sound_program_bytes;
    const lib_u8 *sound_samples_1;
    lib_size sound_samples_1_bytes;
    const lib_u8 *sound_samples_2;
    lib_size sound_samples_2_bytes;
} app_myraidenii_core_board_config;

/* Reset clears this bounded fallback observation. It reports only how an
 * unowned Board control-window access arrived; it never retains guest data. */
typedef struct app_myraidenii_core_board_control_failure_observation {
    lib_bool valid;
    lib_u32 physical;
    lib_u8 bytes;
    x86_core_base_machine_memory_access access;
} app_myraidenii_core_board_control_failure_observation;

/* Reset clears this aggregate. It identifies a terminal failure from a
 * Board-owned Core route without retaining guest addresses or payload. */
typedef struct app_myraidenii_core_board_provider_failure_observation {
    lib_bool valid;
    x86_core_base_machine_memory_access access;
    lib_status status;
} app_myraidenii_core_board_provider_failure_observation;

/* Reset clears this aggregate. It counts only successful production reads of
 * the Board's input owners and never retains input values or guest state. */
typedef struct app_myraidenii_core_board_input_observation {
    lib_u64 dip_reads;
    lib_u64 player_reads;
    lib_u64 system_reads;
    lib_u64 coin_reads;
} app_myraidenii_core_board_input_observation;

/* Reset clears this aggregate Sound-path observation. It reports reachability,
 * not guest payload, private device layout or host PCM delivery. */
typedef struct app_myraidenii_core_board_sound_observation {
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
} app_myraidenii_core_board_sound_observation;

/* Reset clears this aggregate Video-path observation. It reports only
 * successful existing state transitions; it retains no guest payload. */
typedef struct app_myraidenii_core_board_video_observation {
    lib_u64 vblank_events;
    lib_u64 crtc_byte_writes;
    lib_u64 sprite_flag_byte_writes;
    lib_u64 sprite_latch_events;
    lib_u64 palette_commits;
    lib_u64 tilemap_commits;
} app_myraidenii_core_board_video_observation;

/* Reset clears this aggregate. It reports only the finite source-trigger
 * disposition and retains neither descriptor bytes nor guest addresses. */
typedef struct app_myraidenii_core_board_sprite_protection_observation {
    lib_u64 services;
    lib_u64 accepted;
    lib_u64 rejected;
} app_myraidenii_core_board_sprite_protection_observation;

/* Failed construction may return a retained Board only if cleanup failed.
 * Such a Board is owned by the caller for destruction retry only. */
lib_status app_myraidenii_core_board_create(const app_myraidenii_core_board_config *config,
    app_myraidenii_core_board **out_board);
/* After worker shutdown, release the executor before its audio and device
 * backing. Failure retains all ownership. Success permits adapter teardown
 * and final Board destruction. Neither state permits further execution. */
lib_status app_myraidenii_core_board_release_machine(app_myraidenii_core_board *board);
lib_status app_myraidenii_core_board_destroy(app_myraidenii_core_board *board);

/* Composition-time borrowed Core executor. The board retains ownership. */
x86_core_base_machine_context *app_myraidenii_core_board_machine_get(app_myraidenii_core_board *board);

/* Reset clears this COP-owned observation. Board exposes it for integration
 * diagnostics without exposing guest payload or execution internals. */
lib_status app_myraidenii_core_board_cop_failure_get(const app_myraidenii_core_board *board,
    app_myraidenii_core_cop_failure_observation *out_observation);
lib_status app_myraidenii_core_board_cop_provider_failure_get(
    const app_myraidenii_core_board *board,
    app_myraidenii_core_cop_provider_failure_observation *out_observation);

lib_status app_myraidenii_core_board_control_failure_get(const app_myraidenii_core_board *board,
    app_myraidenii_core_board_control_failure_observation *out_observation);
lib_status app_myraidenii_core_board_provider_failure_get(const app_myraidenii_core_board *board,
    app_myraidenii_core_board_provider_failure_observation *out_observation);
lib_status app_myraidenii_core_board_input_observation_get(const app_myraidenii_core_board *board,
    app_myraidenii_core_board_input_observation *out_observation);

/* Board controls are active-low electrical inputs. The caller supplies a
 * semantic pressed state; this component alone owns the register polarity. */
lib_status app_myraidenii_core_board_set_control(app_myraidenii_core_board *board,
    app_myraidenii_core_board_control control, lib_bool pressed);
lib_status app_myraidenii_core_board_set_dip_switches(app_myraidenii_core_board *board,
    lib_u16 value);
/* Coin inputs are consumed by the later sound component, not the main V30 map. */
lib_status app_myraidenii_core_board_get_coin_inputs(const app_myraidenii_core_board *board,
    lib_u8 *out_value);

/* Video will request this one-shot board interrupt once it owns a qualified
 * raster source. The existing Core attachment performs delivery and acknowledgement. */
lib_status app_myraidenii_core_board_request_main_interrupt(app_myraidenii_core_board *board);

/* Copies the bounded native frame. It is a read-only Board operation; later
 * Machine presentation owns conversion and publication. */
lib_status app_myraidenii_core_board_frame_copy(const app_myraidenii_core_board *board,
    lib_u32 *out_pixels, lib_size pixel_count);

/* The Board only forwards the one Sound-owned, copied PCM queue. A later
 * Machine is responsible for adapting these frames to the host stream. */
lib_status app_myraidenii_core_board_pcm_copy(app_myraidenii_core_board *board,
    lib_i16 *out_samples, lib_u32 out_frame_capacity, lib_u32 *out_frames,
    lib_u64 *out_dropped_frames);
lib_status app_myraidenii_core_board_sound_observation_get(const app_myraidenii_core_board *board,
    app_myraidenii_core_board_sound_observation *out_observation);
lib_status app_myraidenii_core_board_video_observation_get(const app_myraidenii_core_board *board,
    app_myraidenii_core_board_video_observation *out_observation);
lib_status app_myraidenii_core_board_sprite_protection_observation_get(
    const app_myraidenii_core_board *board,
    app_myraidenii_core_board_sprite_protection_observation *out_observation);

/* These are the board-owned sides of the future sound-CPU handoff. They do not
 * instantiate or schedule a sound CPU. */
lib_status app_myraidenii_core_board_sound_command_get(const app_myraidenii_core_board *board,
    lib_u8 index, lib_u8 *out_value);
lib_status app_myraidenii_core_board_sound_command_acknowledge(app_myraidenii_core_board *board);
lib_status app_myraidenii_core_board_sound_interrupt_is_pending(
    const app_myraidenii_core_board *board, lib_bool *out_pending);
lib_status app_myraidenii_core_board_sound_interrupt_acknowledge(app_myraidenii_core_board *board);
lib_status app_myraidenii_core_board_sound_response_set(app_myraidenii_core_board *board,
    lib_u8 index, lib_u8 value);

#ifdef __cplusplus
}
#endif

#endif
