/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/rtc146818/rtc.h"

static lib_u8 nxvm_hardware_chips_rtc146818_encode(const nxvm_hardware_chips_rtc146818_device *rtc, lib_u8 value)
{
    return (rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM) != 0u ?
        value : (lib_u8)(((value / 10u) << 4u) | (value % 10u));
}

static lib_u8 nxvm_hardware_chips_rtc146818_decode(const nxvm_hardware_chips_rtc146818_device *rtc, lib_u8 value)
{
    return (rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM) != 0u ?
        value : (lib_u8)(((value >> 4u) * 10u) + (value & 0x0fu));
}

static lib_u8 nxvm_hardware_chips_rtc146818_hour_encode(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    lib_u8 hour = rtc->calendar.hour;

    if ((rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H) != 0u) {
        return nxvm_hardware_chips_rtc146818_encode(rtc, hour);
    }
    if (hour >= 12u) hour = (lib_u8)(hour - 12u);
    if (hour == 0u) hour = 12u;
    return nxvm_hardware_chips_rtc146818_encode(rtc, hour) | (rtc->calendar.hour >= 12u ? 0x80u : 0u);
}

static lib_u8 nxvm_hardware_chips_rtc146818_hour_decode(const nxvm_hardware_chips_rtc146818_device *rtc, lib_u8 value)
{
    lib_u8 hour;

    if ((rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H) != 0u) {
        return nxvm_hardware_chips_rtc146818_decode(rtc, value);
    }
    hour = nxvm_hardware_chips_rtc146818_decode(rtc, value & 0x7fu);
    if (hour == 12u) hour = 0u;
    return (lib_u8)(hour + ((value & 0x80u) != 0u ? 12u : 0u));
}

static lib_bool nxvm_hardware_chips_rtc146818_divider_running(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    lib_u8 divider = rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_A] & 0x70u;

    return divider <= 0x20u;
}

static lib_u32 nxvm_hardware_chips_rtc146818_divider_hz(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    switch (rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_A] & 0x70u) {
    case 0x20u: return 32768u;
    case 0x10u: return 1048576u;
    case 0x00u: return 4194304u;
    default: return 0u;
    }
}

static lib_u32 nxvm_hardware_chips_rtc146818_periodic_shift(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    const lib_u8 control = rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_A];
    const lib_u8 rate = control & 0x0fu;

    if ((control & 0x70u) > 0x20u || rate == 0u) return 0u;
    return (rate < 3u && (control & 0x70u) == 0x20u ? 9u : 16u) - rate;
}

/* Distance to the next periodic edge in units of 1 / (2^shift) input ticks. */
static lib_u32 nxvm_hardware_chips_rtc146818_periodic_remaining(const nxvm_hardware_chips_rtc146818_device *rtc, lib_u32 shift)
{
    const lib_u32 divisor = rtc->ticks_per_second;
    const lib_u64 phase = rtc->calendar.periodic_ticks << shift;
    if ((divisor & (divisor - 1u)) == 0u)
        return divisor - ((lib_u32)phase & (divisor - 1u));
    return divisor - (phase <= LIB_UINT32_MAX ?
        (lib_u32)phase % divisor : (lib_u32)(phase % divisor));
}

static lib_u32 nxvm_hardware_chips_rtc146818_phase_ticks(lib_u32 configured,
    lib_u32 ticks_per_second, lib_u32 microseconds)
{
    lib_u64 converted;

    if (configured != 0u) return configured;
    converted = ((lib_u64)ticks_per_second * microseconds) / 1000000u;
    return converted == 0u ? 1u : (lib_u32)converted;
}

static lib_u32 nxvm_hardware_chips_rtc146818_update_ticks(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    return nxvm_hardware_chips_rtc146818_phase_ticks(rtc->update_ticks, rtc->ticks_per_second,
        nxvm_hardware_chips_rtc146818_divider_hz(rtc) == 32768u ? 1984u : 248u);
}

static void nxvm_hardware_chips_rtc146818_refresh_irq(nxvm_hardware_chips_rtc146818_device *rtc)
{
    lib_u8 flags = rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_C];
    /* Register B enables and register C causes share bit positions. */
    const lib_u8 enabled = flags & rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] &
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF);
    const lib_bool asserted = enabled != 0u;

    rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_C] = (flags & (lib_u8)~NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF) |
        (asserted ? NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF : 0u);
    if (rtc->output != LIB_NULL && asserted != ((flags & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF) != 0u))
        rtc->output(rtc->output_context, asserted);
}

static lib_u8 nxvm_hardware_chips_rtc146818_days_in_month(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    static const lib_u8 days[] = {31u, 28u, 31u, 30u, 31u, 30u,
        31u, 31u, 30u, 31u, 30u, 31u};
    lib_bool leap = (rtc->calendar.year & 3u) == 0u;

    /* Invalid programmed dates are not hardware-qualified. Keep their stored
     * value, but never use an out-of-range month as an array subscript. */
    if (rtc->calendar.month < 1u || rtc->calendar.month > 12u) return 31u;

    return rtc->calendar.month == 2u ? (lib_u8)(28u + leap) :
        days[rtc->calendar.month - 1u];
}

static void nxvm_hardware_chips_rtc146818_increment_second(nxvm_hardware_chips_rtc146818_device *rtc)
{
    ++rtc->calendar.second;
    if (rtc->calendar.second < 60u) return;
    rtc->calendar.second = 0u;
    ++rtc->calendar.minute;
    if (rtc->calendar.minute < 60u) return;
    rtc->calendar.minute = 0u;
    ++rtc->calendar.hour;
    if ((rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & 0x01u) != 0u &&
        rtc->calendar.hour == 2u && rtc->calendar.day_week == 1u) {
        if (rtc->calendar.month == 4u && rtc->calendar.day_month >= 24u) {
            rtc->calendar.hour = 3u;
        } else if (rtc->calendar.month == 10u && rtc->calendar.day_month >= 25u &&
            !rtc->daylight_fallback_done) {
            rtc->calendar.hour = 1u;
            rtc->daylight_fallback_done = LIB_TRUE;
        }
    }
    if (rtc->calendar.hour < 24u) return;
    rtc->calendar.hour = 0u;
    rtc->daylight_fallback_done = LIB_FALSE;
    rtc->calendar.day_week = rtc->calendar.day_week == 7u ? 1u :
        (lib_u8)(rtc->calendar.day_week + 1u);
    ++rtc->calendar.day_month;
    if (rtc->calendar.day_month <= nxvm_hardware_chips_rtc146818_days_in_month(rtc)) return;
    rtc->calendar.day_month = 1u;
    ++rtc->calendar.month;
    if (rtc->calendar.month <= 12u) return;
    rtc->calendar.month = 1u;
    rtc->calendar.year = rtc->calendar.year == 99u ? 0u :
        (lib_u8)(rtc->calendar.year + 1u);
}

static lib_bool nxvm_hardware_chips_rtc146818_alarm_field_matches(lib_u8 alarm, lib_u8 current)
{
    return (alarm & 0xc0u) == 0xc0u || alarm == current;
}

static lib_bool nxvm_hardware_chips_rtc146818_alarm_matches(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    return nxvm_hardware_chips_rtc146818_alarm_field_matches(rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM],
            nxvm_hardware_chips_rtc146818_encode(rtc, rtc->calendar.second)) &&
        nxvm_hardware_chips_rtc146818_alarm_field_matches(rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM],
            nxvm_hardware_chips_rtc146818_encode(rtc, rtc->calendar.minute)) &&
        nxvm_hardware_chips_rtc146818_alarm_field_matches(rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM], nxvm_hardware_chips_rtc146818_hour_encode(rtc));
}

static lib_bool nxvm_hardware_chips_rtc146818_alarm_field_possible(const nxvm_hardware_chips_rtc146818_device *rtc,
    lib_u8 alarm, lib_u8 low, lib_u8 high)
{
    const lib_u8 value = nxvm_hardware_chips_rtc146818_decode(rtc, alarm);

    return value >= low && value <= high && nxvm_hardware_chips_rtc146818_encode(rtc, value) == alarm;
}

static lib_bool nxvm_hardware_chips_rtc146818_alarm_possible(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    const lib_u8 second = rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM];
    const lib_u8 minute = rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM];
    const lib_u8 hour = rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM];

    if (((second & 0xc0u) != 0xc0u && !nxvm_hardware_chips_rtc146818_alarm_field_possible(rtc, second, 0u, 59u)) ||
        ((minute & 0xc0u) != 0xc0u && !nxvm_hardware_chips_rtc146818_alarm_field_possible(rtc, minute, 0u, 59u)))
        return LIB_FALSE;
    if ((hour & 0xc0u) == 0xc0u) return LIB_TRUE;
    return (rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H) != 0u ?
        nxvm_hardware_chips_rtc146818_alarm_field_possible(rtc, hour, 0u, 23u) :
        nxvm_hardware_chips_rtc146818_alarm_field_possible(rtc, hour & 0x7fu, 1u, 12u);
}

static lib_status nxvm_hardware_chips_rtc146818_ticks_until_alarm(const nxvm_hardware_chips_rtc146818_device *rtc,
    lib_u64 *out_ticks)
{
    nxvm_hardware_chips_rtc146818_device candidate;
    lib_u64 second;
    lib_u64 ticks;

    if (rtc == LIB_NULL || out_ticks == LIB_NULL || rtc->ticks_per_second == 0u ||
        rtc->calendar.second_ticks >= rtc->ticks_per_second) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    /* Malformed current time retains the existing increment/search behavior. */
    if (rtc->calendar.second < 60u && rtc->calendar.minute < 60u &&
        rtc->calendar.hour < 24u && !nxvm_hardware_chips_rtc146818_alarm_possible(rtc))
        return LIB_STATUS_INVALID_STATE;
    candidate = *rtc;
    /* A civil day may contain the one-hour autumn DSE repeat. */
    for (second = 1u; second <= 25u * 60u * 60u; ++second) {
        lib_u8 last_second = 59u;

        nxvm_hardware_chips_rtc146818_increment_second(&candidate);
        if (nxvm_hardware_chips_rtc146818_alarm_matches(&candidate)) break;

        /* Skip only times that cannot match. The next increment still
         * owns each hour rollover and its daylight-saving transition. */
        if (!nxvm_hardware_chips_rtc146818_alarm_field_matches(candidate.registers[NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM],
                nxvm_hardware_chips_rtc146818_hour_encode(&candidate))) {
            if (candidate.calendar.minute < 59u) {
                second += 60u * (59u - candidate.calendar.minute);
                candidate.calendar.minute = 59u;
            }
        } else if (nxvm_hardware_chips_rtc146818_alarm_field_matches(candidate.registers[NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM],
                nxvm_hardware_chips_rtc146818_encode(&candidate, candidate.calendar.minute))) {
            const lib_u8 target = nxvm_hardware_chips_rtc146818_decode(&candidate,
                candidate.registers[NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM]);
            if (target > candidate.calendar.second && target < 60u)
                last_second = (lib_u8)(target - 1u);
        }
        second += last_second - candidate.calendar.second;
        candidate.calendar.second = last_second;
    }
    if (second > 25u * 60u * 60u) return LIB_STATUS_INVALID_STATE;
    ticks = rtc->ticks_per_second - rtc->calendar.second_ticks;
    if (second - 1u > (LIB_UINT64_MAX - ticks) / rtc->ticks_per_second) {
        return LIB_STATUS_INVALID_STATE;
    }
    *out_ticks = ticks + (second - 1u) * rtc->ticks_per_second;
    return LIB_STATUS_OK;
}

static lib_bool nxvm_hardware_chips_rtc146818_uip_active(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    lib_u64 window = (lib_u64)rtc->uip_lead_ticks + nxvm_hardware_chips_rtc146818_update_ticks(rtc);

    return nxvm_hardware_chips_rtc146818_divider_running(rtc) &&
        (rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET) == 0u &&
        window < rtc->ticks_per_second &&
        rtc->calendar.second_ticks >= rtc->ticks_per_second - window;
}

lib_u8 nxvm_hardware_chips_rtc146818_read_register(nxvm_hardware_chips_rtc146818_device *rtc, lib_u8 reg)
{
    if (rtc == LIB_NULL || reg >= rtc->register_count) return 0u;
    switch (reg) {
    case NXVM_HARDWARE_CHIPS_RTC146818_SECOND: return nxvm_hardware_chips_rtc146818_encode(rtc, rtc->calendar.second);
    case NXVM_HARDWARE_CHIPS_RTC146818_MINUTE: return nxvm_hardware_chips_rtc146818_encode(rtc, rtc->calendar.minute);
    case NXVM_HARDWARE_CHIPS_RTC146818_HOUR: return nxvm_hardware_chips_rtc146818_hour_encode(rtc);
    case NXVM_HARDWARE_CHIPS_RTC146818_DAY_WEEK: return nxvm_hardware_chips_rtc146818_encode(rtc, rtc->calendar.day_week);
    case NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH: return nxvm_hardware_chips_rtc146818_encode(rtc, rtc->calendar.day_month);
    case NXVM_HARDWARE_CHIPS_RTC146818_MONTH: return nxvm_hardware_chips_rtc146818_encode(rtc, rtc->calendar.month);
    case NXVM_HARDWARE_CHIPS_RTC146818_YEAR: return nxvm_hardware_chips_rtc146818_encode(rtc, rtc->calendar.year);
    case NXVM_HARDWARE_CHIPS_RTC146818_REG_A: return rtc->registers[reg] |
        (nxvm_hardware_chips_rtc146818_uip_active(rtc) ? NXVM_HARDWARE_CHIPS_RTC146818_REG_A_UIP : 0u);
    case NXVM_HARDWARE_CHIPS_RTC146818_REG_C: {
        lib_u8 value = rtc->registers[reg];

        rtc->registers[reg] = 0u;
        if ((value & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF) != 0u && rtc->output != LIB_NULL) {
            rtc->output(rtc->output_context, LIB_FALSE);
        }
        return value;
    }
    default: return rtc->registers[reg];
    }
}

void nxvm_hardware_chips_rtc146818_write_register(nxvm_hardware_chips_rtc146818_device *rtc, lib_u8 reg,
    lib_u8 value)
{
    lib_bool was_reset;

    if (rtc == LIB_NULL || reg >= rtc->register_count) return;
    was_reset = (rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_A] & 0x60u) == 0x60u;
    if (reg == NXVM_HARDWARE_CHIPS_RTC146818_HOUR || reg == NXVM_HARDWARE_CHIPS_RTC146818_DAY_WEEK ||
        reg == NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH || reg == NXVM_HARDWARE_CHIPS_RTC146818_MONTH || reg == NXVM_HARDWARE_CHIPS_RTC146818_YEAR) {
        rtc->daylight_fallback_done = LIB_FALSE;
    }
    switch (reg) {
    case NXVM_HARDWARE_CHIPS_RTC146818_SECOND: rtc->calendar.second = nxvm_hardware_chips_rtc146818_decode(rtc, value & 0x7fu); break;
    case NXVM_HARDWARE_CHIPS_RTC146818_MINUTE: rtc->calendar.minute = nxvm_hardware_chips_rtc146818_decode(rtc, value); break;
    case NXVM_HARDWARE_CHIPS_RTC146818_HOUR: rtc->calendar.hour = nxvm_hardware_chips_rtc146818_hour_decode(rtc, value); break;
    case NXVM_HARDWARE_CHIPS_RTC146818_DAY_WEEK: rtc->calendar.day_week = nxvm_hardware_chips_rtc146818_decode(rtc, value); break;
    case NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH: rtc->calendar.day_month = nxvm_hardware_chips_rtc146818_decode(rtc, value); break;
    case NXVM_HARDWARE_CHIPS_RTC146818_MONTH: rtc->calendar.month = nxvm_hardware_chips_rtc146818_decode(rtc, value); break;
    case NXVM_HARDWARE_CHIPS_RTC146818_YEAR: rtc->calendar.year = nxvm_hardware_chips_rtc146818_decode(rtc, value); break;
    case NXVM_HARDWARE_CHIPS_RTC146818_REG_A:
        rtc->registers[reg] = value & 0x7fu;
        if (!nxvm_hardware_chips_rtc146818_divider_running(rtc)) {
            rtc->calendar.second_ticks = 0u;
            rtc->calendar.periodic_ticks = 0u;
        } else if (was_reset) {
            lib_u64 completion = (lib_u64)rtc->ticks_per_second / 2u + nxvm_hardware_chips_rtc146818_update_ticks(rtc);
            rtc->calendar.second_ticks = completion < rtc->ticks_per_second ?
                rtc->ticks_per_second - completion : 0u;
        }
        break;
    case NXVM_HARDWARE_CHIPS_RTC146818_REG_B:
        if ((value & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET) != 0u) value &= (lib_u8)~NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE;
        rtc->registers[reg] = value;
        break;
    case NXVM_HARDWARE_CHIPS_RTC146818_REG_C:
    case NXVM_HARDWARE_CHIPS_RTC146818_REG_D: break;
    default: rtc->registers[reg] = value; break;
    }
    nxvm_hardware_chips_rtc146818_refresh_irq(rtc);
}

lib_status nxvm_hardware_chips_rtc146818_create(const nxvm_hardware_chips_rtc146818_config *config,
    nxvm_hardware_chips_rtc146818_output_provider output, void *context, nxvm_hardware_chips_rtc146818_device **out_rtc)
{
    nxvm_hardware_chips_rtc146818_device *rtc;
    if (out_rtc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_rtc = LIB_NULL;
    if (config == LIB_NULL || config->ticks_per_second == 0u ||
        (config->extended_registers != LIB_FALSE &&
         config->extended_registers != LIB_TRUE)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    rtc = lib_allocate_zero(1u, sizeof(*rtc));
    if (rtc == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    rtc->register_count = config->extended_registers ? NXVM_HARDWARE_CHIPS_RTC146818_REGISTER_COUNT :
        NXVM_HARDWARE_CHIPS_RTC146818_DEFAULT_REGISTER_COUNT;
    rtc->ticks_per_second = config->ticks_per_second;
    rtc->uip_lead_ticks = nxvm_hardware_chips_rtc146818_phase_ticks(config->uip_lead_ticks,
        rtc->ticks_per_second, 244u);
    rtc->update_ticks = config->update_ticks;
    rtc->output = output;
    rtc->output_context = context;
    rtc->calendar.day_week = 6u;
    rtc->calendar.day_month = 1u;
    rtc->calendar.month = 1u;
    rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_A] = 0x26u;
    rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] = NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H;
    rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_D] = NXVM_HARDWARE_CHIPS_RTC146818_REG_D_VRT;
    *out_rtc = rtc;
    return LIB_STATUS_OK;
}

void nxvm_hardware_chips_rtc146818_reset(nxvm_hardware_chips_rtc146818_device *rtc)
{
    if (rtc == LIB_NULL) return;
    /* RESET clears delivery state but does not stop the clock/calendar phase. */
    rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] &= NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET |
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | 0x01u;
    (void)nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C);
    rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_D] = NXVM_HARDWARE_CHIPS_RTC146818_REG_D_VRT;
}

void nxvm_hardware_chips_rtc146818_advance(nxvm_hardware_chips_rtc146818_device *rtc, lib_u64 elapsed_ticks)
{
    lib_u64 seconds = 0u;
    lib_u64 partial = elapsed_ticks;
    lib_u64 phase;
    lib_u32 ticks_per_second;

    if (rtc == LIB_NULL || elapsed_ticks == 0u || !nxvm_hardware_chips_rtc146818_divider_running(rtc)) return;
    ticks_per_second = rtc->ticks_per_second;
    if (elapsed_ticks >= ticks_per_second) {
        seconds = elapsed_ticks / ticks_per_second;
        partial = elapsed_ticks % ticks_per_second;
    }
    /* Both saved phases are already below ticks_per_second. */
    phase = rtc->calendar.periodic_ticks + partial;
    if ((rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_C] & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF) == 0u) {
        const lib_u32 shift = nxvm_hardware_chips_rtc146818_periodic_shift(rtc);

        if (shift != 0u && (seconds != 0u ||
            (partial << shift) >= nxvm_hardware_chips_rtc146818_periodic_remaining(rtc, shift)))
            rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_C] |= NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF;
    }
    rtc->calendar.periodic_ticks =
        phase >= ticks_per_second ? phase - ticks_per_second : phase;

    phase = rtc->calendar.second_ticks + partial;
    if (phase >= ticks_per_second) {
        phase -= ticks_per_second;
        ++seconds;
    }
    rtc->calendar.second_ticks = phase;
    if ((rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET) == 0u) {
        while (seconds != 0u) {
            --seconds;
            nxvm_hardware_chips_rtc146818_increment_second(rtc);
            rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_C] |= NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF;
            if (nxvm_hardware_chips_rtc146818_alarm_matches(rtc)) rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_C] |=
                NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF;
        }
    }
    nxvm_hardware_chips_rtc146818_refresh_irq(rtc);
}

void nxvm_hardware_chips_rtc146818_destroy(nxvm_hardware_chips_rtc146818_device *rtc)
{
    if (rtc == LIB_NULL) return;
    (void)nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C);
    lib_release(rtc);
}

lib_status nxvm_hardware_chips_rtc146818_ticks_until_irq(const nxvm_hardware_chips_rtc146818_device *rtc,
    lib_u64 *out_ticks)
{
    lib_u64 ticks = LIB_UINT64_MAX;
    lib_u64 update;
    lib_u8 enable;

    if (rtc == LIB_NULL || out_ticks == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!nxvm_hardware_chips_rtc146818_divider_running(rtc)) return LIB_STATUS_INVALID_STATE;
    enable = rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B];
    if ((enable & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE) != 0u) {
        const lib_u32 shift = nxvm_hardware_chips_rtc146818_periodic_shift(rtc);

        if (shift != 0u)
            ticks = ((nxvm_hardware_chips_rtc146818_periodic_remaining(rtc, shift) - 1u) >> shift) + 1u;
    }
    if ((enable & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE) != 0u &&
        (enable & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET) == 0u) {
        update = rtc->ticks_per_second - rtc->calendar.second_ticks;

        if (update < ticks) ticks = update;
    }
    if ((enable & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE) != 0u &&
        (enable & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET) == 0u &&
        (rtc->calendar.second_ticks >= rtc->ticks_per_second ||
            ticks > rtc->ticks_per_second - rtc->calendar.second_ticks) &&
        nxvm_hardware_chips_rtc146818_ticks_until_alarm(rtc, &update) == LIB_STATUS_OK && update < ticks) {
        ticks = update;
    }
    if (ticks == LIB_UINT64_MAX || ticks == 0u) return LIB_STATUS_INVALID_STATE;
    *out_ticks = ticks;
    return LIB_STATUS_OK;
}

lib_bool nxvm_hardware_chips_rtc146818_get_square_wave(const nxvm_hardware_chips_rtc146818_device *rtc)
{
    if (rtc == LIB_NULL || !nxvm_hardware_chips_rtc146818_divider_running(rtc) ||
        (rtc->registers[NXVM_HARDWARE_CHIPS_RTC146818_REG_B] & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE) == 0u) return LIB_FALSE;
    const lib_u32 shift = nxvm_hardware_chips_rtc146818_periodic_shift(rtc);
    return shift != 0u && nxvm_hardware_chips_rtc146818_periodic_remaining(rtc, shift) <= rtc->ticks_per_second / 2u;
}
