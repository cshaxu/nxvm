#ifndef APP_MYRAIDENII_MACHINE_AUDIO_INTERFACE_H
#define APP_MYRAIDENII_MACHINE_AUDIO_INTERFACE_H

#include "lib/audio/pcm/stream_interface.h"
#include "lib/types/scalar_interface.h"
#include "app-myraidenii/core/board_interface.h"

typedef struct app_myraidenii_machine_audio app_myraidenii_machine_audio;

/* The Machine bridge borrows the Board and, when host output is available, the
 * Lib stream.  A null stream retains the one Board-drain owner but discards
 * its PCM locally; the driver owns both available lifetimes. */
lib_status app_myraidenii_machine_audio_create(app_myraidenii_core_board *board,
    lib_audio_pcm_stream *stream, app_myraidenii_machine_audio **out_audio);
/* Copies available Board PCM into the bridge once, then submits ordered
 * prefixes.  A partially accepted prefix is retired exactly once; a rejected
 * suffix remains staged for a later drain. */
lib_status app_myraidenii_machine_audio_drain(app_myraidenii_machine_audio *audio);
/* Clears native pending audio first.  Staged frames remain intact if that
 * existing Lib operation fails. */
lib_status app_myraidenii_machine_audio_clear(app_myraidenii_machine_audio *audio);
void app_myraidenii_machine_audio_destroy(app_myraidenii_machine_audio *audio);

#endif
