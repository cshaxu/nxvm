#ifndef APP_MYNES_MACHINE_DRIVER_H
#define APP_MYNES_MACHINE_DRIVER_H

#include "lib/types/atomic_interface.h"
#include "machine/driver_interface.h"
#include "machine/execution_interface.h"
#include "core/machine_interface.h"
#include "lib/audio/pcm/stream_interface.h"

#define APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY 2u
#define APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY 4096u
#define APP_MYNES_MACHINE_DRIVER_AUDIO_PLAY_BLOCK LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION

struct app_mynes_machine_driver {
    app_mynes_core_machine *machine;
    lib_audio_pcm_stream *audio;
    lib_i32 audio_staging[APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY];
    lib_u16 audio_staging_read;
    lib_u16 audio_staging_write;
    lib_u16 audio_staging_count;
    lib_bool audio_needs_clear;
    lib_u8 initial_ram_byte;
    emulator_machine_executor_callback executor_callback;
    void *executor_context;
    lib_atomic_i32 stop_requested;
    lib_atomic_i32 debug_stop_requested;
    lib_atomic_i32 input_reset_requested;
    /* Pressed buttons belong to an input source.  The controller receives the
     * union, so one retiring source cannot release a button another source
     * still holds. */
    lib_u64 input_source_identities[APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY];
    lib_u16 input_source_bindings[APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY];
    lib_bool input_source_active[APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY];
    lib_u32 published_frame_revision;
    lib_u16 video_samples[APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY];
    lib_u64 pacing_origin_ms;
    lib_u64 pacing_origin_cycles;
    lib_bool turbo;
    lib_bool pacing_ready;
    lib_bool text_output;
    lib_status state_read_status;
    lib_bool state_read_ready;
};

lib_bool app_mynes_machine_driver_reset(void *context);
void app_mynes_machine_driver_request_stop(void *context);
void app_mynes_machine_driver_request_wake(void *context);
void app_mynes_machine_driver_set_executor_callback(void *context,
    emulator_machine_executor_callback callback, void *callback_context);
lib_bool app_mynes_machine_driver_take_debug_stop(void *context);
void app_mynes_machine_driver_cancel_debug(void *context);
lib_status app_mynes_machine_driver_execute_debug(void *context, const void *request,
    lib_size request_size, void *response, lib_size response_capacity,
    lib_size *response_size);
lib_status app_mynes_machine_driver_begin_state_read(void *context,
    const emulator_machine_state_writer *writer);
lib_bool app_mynes_machine_driver_take_state_read_result(void *context, lib_status *out_status);
lib_status app_mynes_machine_driver_write_state(void *context,
    const emulator_machine_state_reader *reader);

#endif
