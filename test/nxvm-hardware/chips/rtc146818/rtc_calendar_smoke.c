#include "lib/types/test_interface.h"
#include "nxvm-hardware/chips/rtc146818/rtc146818_interface.h"

typedef struct nxvm_hardware_test_chips_rtc146818_fixture {
    nxvm_hardware_chips_rtc146818_device *rtc;
    lib_bool irq;
} nxvm_hardware_test_chips_rtc146818_fixture;

static void nxvm_hardware_test_chips_rtc146818_output(void *context, lib_bool asserted)
{
    nxvm_hardware_test_chips_rtc146818_fixture *fixture = context;
    fixture->irq = asserted;
}

static void nxvm_hardware_test_chips_rtc146818_initialize(nxvm_hardware_test_chips_rtc146818_fixture *fixture)
{
    const nxvm_hardware_chips_rtc146818_config config = {4u, 0u, 0u, LIB_FALSE};
    fixture->irq = LIB_FALSE;
    lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, nxvm_hardware_test_chips_rtc146818_output, fixture,
        &fixture->rtc) == LIB_STATUS_OK);
}

static lib_i32 nxvm_hardware_test_chips_rtc146818_cmos_test_calendar_and_reset(void)
{
    nxvm_hardware_test_chips_rtc146818_fixture fixture;
    lib_i32 failed = 0;

    nxvm_hardware_test_chips_rtc146818_initialize(&fixture);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, 0x92u);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, 0x59u);
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 4u);
    failed |= nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) != 0x92u ||
        nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 0x59u;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, 0u);
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 4u);
    failed |= nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) != 0x92u ||
        nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE) != 0x01u ||
        nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 0x00u;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, 0x8cu);
    failed |= nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) != 0x8cu;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, 0x14u, 0x5au);
    nxvm_hardware_chips_rtc146818_reset(fixture.rtc);
    failed |= nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, 0x14u) != 0x5au ||
        nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE) != 0x01u ||
        nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 0x00u ||
        fixture.irq;
    nxvm_hardware_chips_rtc146818_destroy(fixture.rtc);
    return failed;
}


static lib_i32 nxvm_hardware_test_chips_rtc146818_cmos_test_phase_and_divider(void)
{
    nxvm_hardware_test_chips_rtc146818_fixture fixture;
    nxvm_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, LIB_FALSE};
    lib_i32 failed = 0;

    fixture.irq = LIB_FALSE;
    lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, nxvm_hardware_test_chips_rtc146818_output, &fixture,
        &fixture.rtc) == LIB_STATUS_OK);
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 32768u - 73u);
    failed |= (nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A) &
        NXVM_HARDWARE_CHIPS_RTC146818_REG_A_UIP) == 0u;
    nxvm_hardware_chips_rtc146818_reset(fixture.rtc);
    failed |= (nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A) &
        NXVM_HARDWARE_CHIPS_RTC146818_REG_A_UIP) == 0u;
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 32768u);
    failed |=
        nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 1u ||
        (nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF) == 0u;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x66u);
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 32768u);
    failed |= nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 1u;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x26u);
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 16384u + 64u);
    failed |= nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 1u;
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 1u);
    failed |= nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) != 2u;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x6fu);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x2fu);
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 8192u);
    failed |= !nxvm_hardware_chips_rtc146818_get_square_wave(fixture.rtc);
    nxvm_hardware_chips_rtc146818_reset(fixture.rtc);
    failed |= nxvm_hardware_chips_rtc146818_get_square_wave(fixture.rtc) ||
        (nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B) & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE) != 0u;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, 0x32u, 0x5au);
    failed |= nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, 0x32u) != 0x5au;
    nxvm_hardware_chips_rtc146818_destroy(fixture.rtc);
    return failed;
}


static lib_i32 nxvm_hardware_test_chips_rtc146818_cmos_test_alarm_deadline(void)
{
    nxvm_hardware_test_chips_rtc146818_fixture fixture;
    lib_u64 ticks = 0u;
    lib_i32 failed = 0;

    nxvm_hardware_test_chips_rtc146818_initialize(&fixture);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 0x02u);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM, 0x00u);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM, 0x00u);
    failed |= nxvm_hardware_chips_rtc146818_ticks_until_irq(fixture.rtc, &ticks) !=
        LIB_STATUS_OK || ticks != 8u;
    nxvm_hardware_chips_rtc146818_advance(fixture.rtc, ticks);
    failed |= !fixture.irq;
    failed |= (nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) &
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF)) !=
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF) ||
        fixture.irq;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM, 0x12u);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM, 0x34u);
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 0x56u);
    failed |= nxvm_hardware_chips_rtc146818_ticks_until_irq(fixture.rtc, &ticks) != LIB_STATUS_OK ||
        ticks != (12u * 3600u + 34u * 60u + 56u - 2u) * 4u;
    nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 0x5au);
    failed |= nxvm_hardware_chips_rtc146818_ticks_until_irq(fixture.rtc, &ticks) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_rtc146818_destroy(fixture.rtc);
    return failed;
}

static void nxvm_hardware_test_chips_rtc146818_cmos_test_daylight(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, LIB_FALSE};
    /* Five independent binary axes, without nested execution loops. */
    for (lib_u8 scenario = 0u; scenario < 32u; ++scenario) {
        lib_bool binary = (scenario & 1u) != 0u;
        lib_bool clock24 = (scenario & 2u) != 0u;
        lib_bool autumn = (scenario & 4u) != 0u;
        lib_bool last = (scenario & 8u) != 0u;
        lib_bool enabled = (scenario & 16u) != 0u;
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_u64 ticks = 0u;
        lib_u8 mode = (binary ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM : 0u) |
            (clock24 ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H : 0u) | (enabled ? 1u : 0u);
        lib_u8 day = (lib_u8)(23u + autumn + last);
        lib_u8 hour = enabled && last ? (autumn ? 1u : 3u) : 2u;
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MONTH, autumn ? (binary ? 10u : 0x10u) : 4u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH,
            binary ? day : (lib_u8)(((day / 10u) << 4u) | day % 10u));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_WEEK, 1u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, 1u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE, binary ? 59u : 0x59u);
        /* Initialize at least two seconds before rollover. */
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, binary ? 58u : 0x58u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM, hour);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM, 0u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 0u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE);
        lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == 65536u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) == (binary ? 58u : 0x58u));
        nxvm_hardware_chips_rtc146818_advance(rtc, ticks);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) == hour);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE) == 0u);
        lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF) != 0u);
        nxvm_hardware_chips_rtc146818_reset(rtc);
        nxvm_hardware_chips_rtc146818_advance(rtc, 32768u * 3600u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) == hour + 1u);
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}


static lib_u8 nxvm_hardware_test_chips_rtc146818_calendar_value(lib_u8 value, lib_bool binary)
{
    return binary ? value : (lib_u8)(((value / 10u) << 4u) | (value % 10u));
}

static void nxvm_hardware_test_chips_rtc146818_cmos_test_alarm_wildcards(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {4u, 1u, 1u, LIB_FALSE};
    static const lib_u8 alarm_registers[] = {
        NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM
    };
    for (lib_u32 scenario = 0u; scenario < 2048u; ++scenario) {
        lib_u8 low = (lib_u8)(scenario % 64u);
        lib_u8 mask = (lib_u8)(scenario / 64u % 8u);
        lib_bool binary = (scenario / 512u & 1u) != 0u;
        lib_bool clock24 = scenario / 1024u != 0u;
        lib_u8 mode = NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE |
            (binary ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM : 0u) |
            (clock24 ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H : 0u);
        lib_u8 alarm[3] = {
            nxvm_hardware_test_chips_rtc146818_calendar_value(13u, binary), nxvm_hardware_test_chips_rtc146818_calendar_value(34u, binary),
            clock24 ? nxvm_hardware_test_chips_rtc146818_calendar_value(23u, binary) :
                (lib_u8)(nxvm_hardware_test_chips_rtc146818_calendar_value(11u, binary) | 0x80u)
        };
        nxvm_hardware_test_chips_rtc146818_fixture fixture = {0};
        lib_u64 ticks = 0u;

        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, nxvm_hardware_test_chips_rtc146818_output, &fixture,
            &fixture.rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x20u);
        nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET);
        nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, nxvm_hardware_test_chips_rtc146818_calendar_value(12u, binary));
        nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE, nxvm_hardware_test_chips_rtc146818_calendar_value(34u, binary));
        nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, alarm[2]);
        for (lib_u8 field = 0u; field < 3u; ++field) {
            if ((mask & (1u << field)) != 0u) alarm[field] = (lib_u8)(0xc0u | low);
            nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, alarm_registers[field], alarm[field]);
        }
        nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode);
        lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(fixture.rtc, &ticks) == LIB_STATUS_OK && ticks == 4u);
        nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 3u);
        lib_test_assert(!fixture.irq);
        nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 1u);
        lib_test_assert(fixture.irq);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) ==
            (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF));
        lib_test_assert(!fixture.irq);
        /* Every non-wildcard field must participate in the comparison. */
        for (lib_u8 field = 0u; field < 3u; ++field) {
            if ((mask & (1u << field)) != 0u) continue;
            nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, nxvm_hardware_test_chips_rtc146818_calendar_value(12u, binary));
            nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, alarm_registers[field], 0u);
            nxvm_hardware_chips_rtc146818_advance(fixture.rtc, 4u);
            lib_test_assert(!fixture.irq);
            lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(fixture.rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) == NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF);
            nxvm_hardware_chips_rtc146818_write_register(fixture.rtc, alarm_registers[field], alarm[field]);
        }
        nxvm_hardware_chips_rtc146818_destroy(fixture.rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_cmos_test_month_rollover(void)
{
    static const lib_u8 days[] = {31u, 28u, 31u, 30u, 31u, 30u,
        31u, 31u, 30u, 31u, 30u, 31u};
    const nxvm_hardware_chips_rtc146818_config config = {4u, 1u, 1u, LIB_FALSE};
    for (lib_u32 scenario = 0u; scenario < 4800u; ++scenario) {
        lib_u8 month = (lib_u8)(scenario % 12u + 1u);
        lib_u8 year = (lib_u8)(scenario / 12u % 100u);
        lib_bool binary = (scenario / 1200u & 1u) != 0u;
        lib_bool clock24 = (scenario / 2400u) != 0u;
        lib_u8 day = (lib_u8)(days[month - 1u] +
            (month == 2u && year % 4u == 0u ? 1u : 0u));
        lib_u8 mode = (binary ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM : 0u) |
            (clock24 ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H : 0u);
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x20u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_YEAR, nxvm_hardware_test_chips_rtc146818_calendar_value(year, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MONTH, nxvm_hardware_test_chips_rtc146818_calendar_value(month, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH, nxvm_hardware_test_chips_rtc146818_calendar_value(day, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_WEEK, 7u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR,
            clock24 ? nxvm_hardware_test_chips_rtc146818_calendar_value(23u, binary) : nxvm_hardware_test_chips_rtc146818_calendar_value(11u, binary) | 0x80u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE, nxvm_hardware_test_chips_rtc146818_calendar_value(59u, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, nxvm_hardware_test_chips_rtc146818_calendar_value(58u, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode);
        nxvm_hardware_chips_rtc146818_advance(rtc, 8u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) == 0u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE) == 0u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) ==
            (clock24 ? 0u : nxvm_hardware_test_chips_rtc146818_calendar_value(12u, binary)));
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_WEEK) == 1u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH) == 1u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MONTH) ==
            nxvm_hardware_test_chips_rtc146818_calendar_value(month == 12u ? 1u : (lib_u8)(month + 1u), binary));
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_YEAR) ==
            nxvm_hardware_test_chips_rtc146818_calendar_value(month == 12u ? (lib_u8)((year + 1u) % 100u) : year, binary));
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_cmos_test_hour_rollover(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {4u, 1u, 1u, LIB_FALSE};
    for (lib_u8 scenario = 0u; scenario < 96u; ++scenario) {
        lib_u8 hour = (lib_u8)(scenario % 24u);
        lib_u8 next = (lib_u8)((hour + 1u) % 24u);
        lib_bool binary = (scenario / 24u & 1u) != 0u;
        lib_bool clock24 = scenario / 48u != 0u;
        lib_u8 mode = (binary ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM : 0u) |
            (clock24 ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H : 0u);
        lib_u8 encoded = clock24 ? nxvm_hardware_test_chips_rtc146818_calendar_value(hour, binary) :
            nxvm_hardware_test_chips_rtc146818_calendar_value(hour % 12u == 0u ? 12u : hour % 12u, binary) |
            (hour >= 12u ? 0x80u : 0u);
        lib_u8 expected = clock24 ? nxvm_hardware_test_chips_rtc146818_calendar_value(next, binary) :
            nxvm_hardware_test_chips_rtc146818_calendar_value(next % 12u == 0u ? 12u : next % 12u, binary) |
            (next >= 12u ? 0x80u : 0u);
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x20u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, encoded);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE, nxvm_hardware_test_chips_rtc146818_calendar_value(59u, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, nxvm_hardware_test_chips_rtc146818_calendar_value(59u, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode);
        nxvm_hardware_chips_rtc146818_advance(rtc, 4u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) == expected);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE) == 0u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) == 0u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH) == (hour == 23u ? 2u : 1u));
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_cmos_test_daylight_alarm_horizon(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {4u, 1u, 1u, LIB_FALSE};
    for (lib_u8 scenario = 0u; scenario < 4u; ++scenario) {
        lib_bool binary = (scenario & 1u) != 0u;
        lib_bool clock24 = (scenario & 2u) != 0u;
        lib_u8 midnight = clock24 ? 0u : nxvm_hardware_test_chips_rtc146818_calendar_value(12u, binary);
        lib_u8 mode = 1u | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE |
            (binary ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM : 0u) | (clock24 ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H : 0u);
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_u64 ticks = 0u;
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x20u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MONTH, nxvm_hardware_test_chips_rtc146818_calendar_value(10u, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH, nxvm_hardware_test_chips_rtc146818_calendar_value(25u, binary));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_WEEK, 1u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, midnight);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, 1u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM, midnight);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode);
        /* The next midnight crosses the one-hour autumn repeat: 25 hours less one second. */
        lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == 359996u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) == 1u);
        nxvm_hardware_chips_rtc146818_advance(rtc, ticks - 1u);
        lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF) == 0u);
        nxvm_hardware_chips_rtc146818_advance(rtc, 1u);
        lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF) != 0u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_DAY_MONTH) == nxvm_hardware_test_chips_rtc146818_calendar_value(26u, binary));
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR) == midnight);
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_cmos_test_alarm_encodings(void)
{
    static const lib_u8 fields[] = {NXVM_HARDWARE_CHIPS_RTC146818_SECOND, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE, NXVM_HARDWARE_CHIPS_RTC146818_HOUR};
    static const lib_u8 limits[] = {60u, 60u, 24u};
    static const lib_u32 steps[] = {1u, 60u, 3600u};
    const nxvm_hardware_chips_rtc146818_config config = {1u, 0u, 0u, LIB_FALSE};

    for (lib_u8 format = 0u; format < 4u; ++format) {
        const lib_u8 mode = NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE |
            ((format & 1u) != 0u ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM : 0u) |
            ((format & 2u) != 0u ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H : 0u);
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, mode);
        for (lib_size field = 0u; field < sizeof(fields); ++field) {
            lib_bool reachable[256] = {LIB_FALSE};
            for (lib_u8 i = 0u; i < limits[field]; ++i) {
                reachable[nxvm_hardware_chips_rtc146818_read_register(rtc, fields[field])] = LIB_TRUE;
                nxvm_hardware_chips_rtc146818_advance(rtc, steps[field]);
            }
            for (lib_size i = 0u; i < sizeof(fields); ++i)
                nxvm_hardware_chips_rtc146818_write_register(rtc, fields[i] + 1u, 0xffu);
            (void)nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C);
            for (lib_u16 alarm = 0u; alarm < 256u; ++alarm) {
                lib_u64 ticks = LIB_UINT64_MAX;
                const lib_bool possible = reachable[alarm] || (alarm & 0xc0u) == 0xc0u;
                nxvm_hardware_chips_rtc146818_write_register(rtc, fields[field] + 1u, (lib_u8)alarm);
                lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) ==
                    (possible ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE));
                lib_test_assert(possible ? ticks > 0u && ticks <= 86400u : ticks == LIB_UINT64_MAX);
                lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, fields[field] + 1u) == alarm);
                lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) == 0u);
            }
        }
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_cmos_test_irq_deadline_reduction(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {32768u, 0u, 0u, LIB_FALSE};
    nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
    lib_u64 ticks = 0u;
    lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM, 0x24u);
    lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == 32u);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM, 0u);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 1u);
    nxvm_hardware_chips_rtc146818_advance(rtc, 32767u);
    (void)nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == 1u);
    nxvm_hardware_chips_rtc146818_advance(rtc, ticks);
    lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) ==
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF));
    nxvm_hardware_chips_rtc146818_destroy(rtc);
}

lib_i32 main(void)
{
    lib_test_assert(nxvm_hardware_test_chips_rtc146818_cmos_test_calendar_and_reset() == 0);
    lib_test_assert(nxvm_hardware_test_chips_rtc146818_cmos_test_phase_and_divider() == 0);
    lib_test_assert(nxvm_hardware_test_chips_rtc146818_cmos_test_alarm_deadline() == 0);
    nxvm_hardware_test_chips_rtc146818_cmos_test_daylight();
    nxvm_hardware_test_chips_rtc146818_cmos_test_alarm_wildcards();
    nxvm_hardware_test_chips_rtc146818_cmos_test_month_rollover();
    nxvm_hardware_test_chips_rtc146818_cmos_test_hour_rollover();
    nxvm_hardware_test_chips_rtc146818_cmos_test_daylight_alarm_horizon();
    nxvm_hardware_test_chips_rtc146818_cmos_test_alarm_encodings();
    nxvm_hardware_test_chips_rtc146818_cmos_test_irq_deadline_reduction();
    return 0;
}
