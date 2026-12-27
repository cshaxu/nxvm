#ifndef EMULATOR_PRODUCT_TEST_MACHINE_FIXTURE_H
#define EMULATOR_PRODUCT_TEST_MACHINE_FIXTURE_H

#include "emulator/machine/machine_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/base/sync_interface.h"

typedef struct emulator_product_test_machine_fake {
    lib_base_sync_event *stopped;
    lib_base_sync_event *state_stopped;
    lib_base_sync_event *reset_completed;
    lib_base_sync_event *wake;
    lib_base_sync_event *running;
    lib_base_sync_event *run_waiting;
    lib_base_sync_event *frame;
    lib_base_sync_event *input;
    emulator_machine_executor_callback callback;
    void *callback_context;
    lib_atomic_i32 resets;
    lib_atomic_i32 runs;
    lib_atomic_i32 inputs;
    lib_atomic_i32 debug_calls;
    lib_base_sync_event *callback_entered;
    lib_base_sync_event *callback_release;
    lib_atomic_i32 notifications;
    emulator_machine_debug_execute debug;
    void *debug_context;
    lib_u8 state_byte;
    lib_atomic_i32 state_reads;
    lib_atomic_i32 state_writes;
    lib_atomic_i32 defer_state_read;
    lib_atomic_i32 state_read_waiting;
    lib_atomic_i32 state_read_ready;
    emulator_machine_state_writer deferred_state_writer;
    lib_atomic_i32 running_notifications;
    lib_atomic_i32 paused_notifications;
    lib_atomic_i32 media_calls;
    lib_storage_medium_mode media_mode;
    char media_path[EMULATOR_MACHINE_PATH_CAPACITY];
    lib_atomic_i32 fail_frame;
    lib_atomic_i32 fail_on_read_wake;
    lib_atomic_i32 fail_after_read_arm;
    lib_atomic_i32 fail_run;
} emulator_product_test_machine_fake;

void emulator_product_test_machine_fake_initialize(emulator_product_test_machine_fake *fake, emulator_machine_driver *out_driver);
void emulator_product_test_machine_fake_dispose(emulator_product_test_machine_fake *fake);
void emulator_product_test_machine_fake_note_state(void *opaque, emulator_machine_state state,
    lib_u32 generation);
void emulator_product_test_machine_fake_note_frame(void *opaque, lib_u32 sequence, lib_bool graphics,
    lib_u32 generation);

#endif
