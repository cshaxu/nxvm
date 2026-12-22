#ifndef LIB_TEST_PCM_PROBE_INTERFACE_H
#define LIB_TEST_PCM_PROBE_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Each test supplies its mono sink and timing. Zero disables gain control. */
extern const lib_u32 test_pcm_rate;
extern const lib_u32 test_pcm_gain_rate;
extern const lib_u32 test_pcm_wait_ms;
void test_pcm_samples(lib_u32 rate, const lib_i16 *samples, lib_u32 count);

#endif
