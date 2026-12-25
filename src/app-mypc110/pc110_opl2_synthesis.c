#include "app-mypc110/pc110_opl2.h"
#include "app-mypc110/pc110_clock_interface.h"
#include <math.h>

/* L1 continuous approximation: not the chip's quantized envelope/phase ROMs.
 * Register layout and two-operator routing follow Yamaha LSI-2138123. */
static inline lib_bool app_mypc110_opl2_advance_envelope(lib_u8 *stage, double *level,
    const lib_u8 *slot)
{
    static const double sustain_levels[16] = {
        1.0, 0.7079457844, 0.5011872336, 0.3548133892,
        0.2511886432, 0.1778279410, 0.1258925412, 0.0891250938,
        0.0630957344, 0.0446683592, 0.0316227766, 0.0223872114,
        0.0158489319, 0.0112201845, 0.0079432823, 0.0056234133};

    switch (*stage) {
    case APP_MYPC110_OPL2_OFF:
        return LIB_FALSE;
    case APP_MYPC110_OPL2_ATTACK: {
        const lib_u8 attack = slot[0x60u] >> 4u;
        if (attack == 0u) return LIB_TRUE;
        *level += (double)(attack * attack) / 400000.0;
        if (*level >= 1.0) {
            *level = 1.0;
            *stage = APP_MYPC110_OPL2_DECAY;
        }
        return LIB_TRUE;
    }
    case APP_MYPC110_OPL2_DECAY: {
        const lib_u8 decay = slot[0x60u] & 15u;
        const double sustain = sustain_levels[slot[0x80u] >> 4u];
        if (decay == 0u) break;
        *level -= (double)(decay * decay) / 4000000.0;
        if (*level <= sustain) {
            *level = sustain;
            *stage = APP_MYPC110_OPL2_SUSTAIN;
        }
        return LIB_TRUE;
    }
    case APP_MYPC110_OPL2_SUSTAIN:
        if ((slot[0x20u] & 0x20u) != 0u) break;
        /* Percussive voices decay even while the key is held. */
        /* Fall through */
    case APP_MYPC110_OPL2_RELEASE: {
        const lib_u8 release = slot[0x80u] & 15u;
        *level -= (double)(release * release) / 1000000.0;
        break;
    }
    }
    if (*level > 0.0) return LIB_TRUE;
    *level = 0.0;
    *stage = APP_MYPC110_OPL2_OFF;
    return LIB_FALSE;
}

static double app_mypc110_opl2_operator(app_mypc110_opl2 *device, lib_u8 channel,
    lib_u8 op, double frequency, double modulation)
{
    static const lib_u8 offsets[9] = {0u, 1u, 2u, 8u, 9u, 10u, 16u, 17u, 18u};
    static const double multiples[16] = {
        0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0,
        8.0, 9.0, 10.0, 10.0, 12.0, 12.0, 15.0, 15.0};
    const lib_u8 *slot = device->registers + offsets[channel] + op * 3u;
    double *level = &device->level[channel][op];
    if (!app_mypc110_opl2_advance_envelope(&device->envelope[channel][op], level, slot))
        return 0.0;
    const lib_u8 properties = slot[0x20u];
    /* Six-bit attenuation. Preserve the original binary exponentiation
     * order for 0.9172759353897796 raised to each register value. */
    static const double gains[64] = {
        1.0000000000000000, 0.91727593538977958, 0.84139514164519513, 0.77179151558501247,
        0.70794578438413802, 0.64938163157621143, 0.59566214352901059, 0.54638654988185431,
        0.50118723362727247, 0.45972698853087235, 0.42169650342858245, 0.38681205463305235,
        0.35481338923357564, 0.32546178349804605, 0.29853826189179611, 0.27384196342643630,
        0.25118864315095818, 0.23040929760558471, 0.21134890398366482, 0.19386526359522088,
        0.17782794100389243, 0.16311729092278396, 0.14962356560944348, 0.13724609610075630,
        0.12589254117941684, 0.11547819846894594, 0.10592537251772900, 0.097162795157710730,
        0.089125093813374662, 0.081752303794365100, 0.074989420933245676, 0.068785991230880847,
        0.063095734448019414, 0.057876198834912143, 0.053088444423098916, 0.048696752516586381,
        0.044668359215096383, 0.040973210981354216, 0.037583740428844478, 0.034474660657314991,
        0.031622776601683847, 0.029006811986931589, 0.026607250597988148, 0.024406190680419850,
        0.022387211385683441, 0.020535250264571502, 0.018836490894898042, 0.017278259805078668,
        0.015848931924611169, 0.014537843856076649, 0.013335214321633268, 0.012232071190499343,
        0.011220184543019660, 0.010292005271944304, 0.0094406087628592563, 0.0086596432336006716,
        0.0079432823472428329, 0.0072861817451322954, 0.0066834391756861629, 0.0061305579214982224,
        0.0056234132519035057, 0.0051582216507230702, 0.0047315125896148173, 0.0043401026364474496};
    const double gain = gains[slot[0x40u] & 0x3fu];
    double wave;
    double step = frequency * multiples[properties & 15u] / APP_MYPC110_AUDIO_SAMPLE_RATE;
    while (step >= 1.0) step -= 1.0;
    device->phase[channel][op] += (lib_u32)(step * 4294967296.0);
    wave = sin((double)device->phase[channel][op] *
        (6.283185307179586 / 4294967296.0) + modulation);
    if ((device->registers[1u] & 0x20u) != 0u) {
        switch (slot[0xe0u] & 3u) {
        case 1u: if (wave < 0.0) wave = 0.0; break;
        case 2u: if (wave < 0.0) wave = -wave; break;
        case 3u:
            if ((device->phase[channel][op] & 0x80000000u) != 0u) wave = 0.0;
            else if (wave < 0.0) wave = -wave;
            break;
        default: break;
        }
    }
    return wave * *level * gain;
}

void app_mypc110_opl2_render(app_mypc110_opl2 *device, lib_i16 *samples, lib_u32 count)
{
    if (device == LIB_NULL || samples == LIB_NULL) return;
    for (lib_u32 sample = 0u; sample < count; ++sample) {
        double mixed = 0.0;
        for (lib_u8 channel = 0u; channel < 9u; ++channel) {
            if (!app_mypc110_opl2_channel_active(device, channel)) {
                device->feedback[channel] = 0.0;
                continue;
            }
            const lib_u8 high = device->registers[0xb0u + channel];
            const lib_u16 f_number = (lib_u16)(device->registers[0xa0u + channel] |
                ((lib_u16)(high & 3u) << 8u));
            const lib_u8 block = (high >> 2u) & 7u;
            const lib_u8 mode = device->registers[0xc0u + channel];
            const lib_u8 feedback = (mode >> 1u) & 7u;
            const double frequency = (double)f_number * (double)(1u << block) *
                49716.0 / 1048576.0;
            const double modulator = app_mypc110_opl2_operator(device, channel, 0u,
                frequency, feedback == 0u ? 0.0 : device->feedback[channel] * feedback);
            const double carrier = app_mypc110_opl2_operator(device, channel, 1u,
                frequency, (mode & 1u) != 0u ? 0.0 : modulator * 4.0);
            device->feedback[channel] = modulator;
            mixed += carrier + ((mode & 1u) != 0u ? modulator : 0.0);
        }
        /* Allow all nine channels to play without wrapping the signed output. */
        mixed *= 2048.0;
        if (mixed > 32767.0) mixed = 32767.0;
        if (mixed < -32768.0) mixed = -32768.0;
        samples[sample] = (lib_i16)mixed;
    }
}
