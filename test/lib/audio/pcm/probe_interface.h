#ifndef LIB_AUDIO_PCM_TEST_PROBE_INTERFACE_H
#define LIB_AUDIO_PCM_TEST_PROBE_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* A zero rate selects a silent sink. Other tests observe a specific mono rate. */
extern const lib_u32 lib_audio_pcm_test_probe_rate;
extern const lib_u32 lib_audio_pcm_test_probe_gain_rate;
extern const lib_u32 lib_audio_pcm_test_probe_wait_ms;
void lib_audio_pcm_test_probe_samples(lib_u32 rate, const lib_i16 *samples, lib_u32 count);

#endif
