#include "lib/types/test_interface.h"
#include "lib/audio/midi/output_interface.h"
#include "lib/audio/midi/linux/output.c"

int main(void)
{
    lib_audio_midi_output *output = (lib_audio_midi_output *)&output;
    lib_test_assert(lib_audio_midi_output_create(&output) == LIB_STATUS_UNSUPPORTED && !output);
    return 0;
}
