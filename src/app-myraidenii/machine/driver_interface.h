#ifndef APP_MYRAIDENII_MACHINE_DRIVER_INTERFACE_H
#define APP_MYRAIDENII_MACHINE_DRIVER_INTERFACE_H

#include "emulator/machine/machine_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "app-myraidenii/core/board_interface.h"

typedef struct app_myraidenii_machine_context app_myraidenii_machine_context;

/* The Machine borrows a fully constructed Board and takes stream ownership
 * only after it succeeds. Its owner must shut down Emulator Machine before
 * destroying this adapter or the Board. */
lib_status app_myraidenii_machine_create(app_myraidenii_core_board *board, lib_audio_pcm_stream *stream,
    app_myraidenii_machine_context **out_machine);
/* Copies the one callback descriptor used to create Emulator Machine. */
lib_status app_myraidenii_machine_driver_get(app_myraidenii_machine_context *machine,
    emulator_machine_driver *out_driver);
/* Enqueue mapped key releases in FIFO order; false leaves an accepted prefix. */
lib_bool app_myraidenii_machine_release_inputs(emulator_machine *machine);
/* A failed native-stream teardown retains Machine ownership for retry. */
lib_status app_myraidenii_machine_destroy(app_myraidenii_machine_context **machine);

#endif
