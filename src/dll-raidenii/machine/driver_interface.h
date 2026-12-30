#ifndef DLL_RAIDENII_MACHINE_DRIVER_INTERFACE_H
#define DLL_RAIDENII_MACHINE_DRIVER_INTERFACE_H

#include "emulator/machine/machine_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "dll-raidenii/core/board_interface.h"

typedef struct dll_raidenii_machine_context dll_raidenii_machine_context;

/* The Machine borrows a fully constructed Board and takes stream ownership
 * only after it succeeds. Its owner must shut down Emulator Machine before
 * destroying this adapter or the Board. */
lib_status dll_raidenii_machine_create(dll_raidenii_core_board *board, lib_audio_pcm_stream *stream,
    dll_raidenii_machine_context **out_machine);
/* Copies the one callback descriptor used to create Emulator Machine. */
lib_status dll_raidenii_machine_driver_get(dll_raidenii_machine_context *machine,
    emulator_machine_driver *out_driver);
/* Enqueue mapped key releases in FIFO order; false leaves an accepted prefix. */
lib_bool dll_raidenii_machine_release_inputs(emulator_machine *machine);
/* A failed native-stream teardown retains Machine ownership for retry. */
lib_status dll_raidenii_machine_destroy(dll_raidenii_machine_context **machine);

#endif
