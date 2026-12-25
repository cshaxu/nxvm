#ifndef APP_MYPC110_CLOCK_H
#define APP_MYPC110_CLOCK_H

#define APP_MYPC110_CPU_CLOCK_HZ 33000000u
#define APP_MYPC110_AUDIO_SAMPLE_RATE 48000u
#define APP_MYPC110_PIT_INPUT_HZ 1193182u
#define APP_MYPC110_RTC_INPUT_HZ 32768u
/* L2 nominal vertical-sync cadence on the existing Core clock. */
#define APP_MYPC110_VSYNC_HZ 60u
/* L2 nominal 100 us command-service quantum, on the one Core/KBC axis. */
#define APP_MYPC110_KBC_COMMAND_RESPONSE_TICKS (APP_MYPC110_CPU_CLOCK_HZ / 10000u)
/* L2 nominal refresh period, rounded onto the one Core time axis. */
#define APP_MYPC110_REFRESH_SOURCE_TICKS \
    ((18u * APP_MYPC110_CPU_CLOCK_HZ + APP_MYPC110_PIT_INPUT_HZ / 2u) / APP_MYPC110_PIT_INPUT_HZ)

#endif
