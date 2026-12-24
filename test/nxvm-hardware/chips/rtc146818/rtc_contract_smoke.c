#include "lib/types/test_interface.h"
#include "nxvm-hardware/chips/rtc146818/rtc146818_interface.h"

typedef struct nxvm_hardware_test_chips_rtc146818_output_probe {
    lib_bool level;
    lib_u32 edges;
} nxvm_hardware_test_chips_rtc146818_output_probe;

static void nxvm_hardware_test_chips_rtc146818_output(void *context, lib_bool asserted)
{
    nxvm_hardware_test_chips_rtc146818_output_probe *probe = context;
    probe->level = asserted;
    ++probe->edges;
}

static void nxvm_hardware_test_chips_rtc146818_check_month_inputs(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {1u, 0u, 0u, LIB_FALSE};
    lib_u32 binary, month;
    for (binary = 0u; binary < 2u; ++binary) {
        for (month = 0u; month < 256u; ++month) {
            nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
            lib_u64 ticks = 0u;
            lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL,
                &rtc) == LIB_STATUS_OK);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
                NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_AIE |
                (binary ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_DM : 0u));
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MONTH, (lib_u8)month);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR, binary ? 23u : 0x23u);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE, binary ? 59u : 0x59u);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND, binary ? 59u : 0x59u);
            /* Default alarms match midnight. Preview must not mutate state. */
            lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK);
            lib_test_assert(ticks == 1u);
            lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) ==
                (binary ? 59u : 0x59u));
            nxvm_hardware_chips_rtc146818_advance(rtc, ticks);
            lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) == 0u);
            lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) &
                NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF);
            nxvm_hardware_chips_rtc146818_destroy(rtc);
        }
    }
}

static void nxvm_hardware_test_chips_rtc146818_check_divider_rates(void)
{
    static const lib_u32 rates[2][16] = {
        {0u, 32768u, 16384u, 8192u, 4096u, 2048u, 1024u, 512u,
            256u, 128u, 64u, 32u, 16u, 8u, 4u, 2u},
        {0u, 256u, 128u, 8192u, 4096u, 2048u, 1024u, 512u,
            256u, 128u, 64u, 32u, 16u, 8u, 4u, 2u}
    };
    const nxvm_hardware_chips_rtc146818_config config = {65536u, 0u, 0u, LIB_FALSE};
    for (lib_u8 divider = 0u; divider < 8u; ++divider) {
        for (lib_u8 rate = 0u; rate < 16u; ++rate) {
            nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
            nxvm_hardware_test_chips_rtc146818_output_probe probe = {LIB_FALSE, 0u};
            lib_u64 ticks = 0u;
            lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, nxvm_hardware_test_chips_rtc146818_output, &probe, &rtc) == LIB_STATUS_OK);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x60u);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(divider * 16u + rate));
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
                NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
            if (divider >= 3u || rate == 0u) {
                /* Test-mode encodings are inactive, not silicon-qualified. */
                lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_INVALID_STATE);
                nxvm_hardware_chips_rtc146818_advance(rtc, config.ticks_per_second);
                lib_test_assert(!probe.level && !nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
                lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) == 0u);
            } else {
                lib_u64 period = config.ticks_per_second / rates[divider == 2u][rate];
                lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == period);
                nxvm_hardware_chips_rtc146818_advance(rtc, period / 2u - 1u);
                lib_test_assert(!probe.level && !nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
                nxvm_hardware_chips_rtc146818_advance(rtc, 1u);
                lib_test_assert(!probe.level && nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
                nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
                    NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE);
                lib_test_assert(!nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
                nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
                    NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
                lib_test_assert(nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
                lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == period / 2u);
                nxvm_hardware_chips_rtc146818_advance(rtc, ticks);
                lib_test_assert(probe.level && !nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
                lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) ==
                    (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF));
                lib_test_assert(!probe.level);
            }
            nxvm_hardware_chips_rtc146818_destroy(rtc);
        }
    }
}

static void nxvm_hardware_test_chips_rtc146818_check_update_bases(void)
{
    for (lib_u8 divider = 0u; divider < 3u; ++divider) {
        const nxvm_hardware_chips_rtc146818_config config = {1000000u, 0u, 0u, LIB_FALSE};
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_u64 ticks = 0u;
        lib_u32 duration = divider == 2u ? 1984u : 248u;
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        for (lib_u8 reset = 0x60u; reset <= 0x70u; reset += 0x10u) {
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, reset);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(divider * 16u));
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
            (void)nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C);
            lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == 500000u + duration);
            nxvm_hardware_chips_rtc146818_advance(rtc, 500000u - 245u);
            lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A) & NXVM_HARDWARE_CHIPS_RTC146818_REG_A_UIP) == 0u);
            nxvm_hardware_chips_rtc146818_advance(rtc, 1u);
            lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A) & NXVM_HARDWARE_CHIPS_RTC146818_REG_A_UIP) != 0u);
            nxvm_hardware_chips_rtc146818_advance(rtc, 244u + duration - 1u);
            lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF) == 0u);
            nxvm_hardware_chips_rtc146818_advance(rtc, 1u);
            lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF) != 0u);
        }
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_check_set_phase(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {7u, 1u, 1u, LIB_FALSE};
    nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
    lib_u64 ticks = 0u;
    lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
    nxvm_hardware_chips_rtc146818_advance(rtc, 5u);
    lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A) & NXVM_HARDWARE_CHIPS_RTC146818_REG_A_UIP) != 0u);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H);
    lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B) & NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE) == 0u);
    lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A) & NXVM_HARDWARE_CHIPS_RTC146818_REG_A_UIP) == 0u);
    nxvm_hardware_chips_rtc146818_advance(rtc, LIB_UINT64_MAX);
    lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) == 0u);
    lib_test_assert((nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) &
        (NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF)) == 0u);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK &&
        ticks == 7u - (5u + LIB_UINT64_MAX % 7u) % 7u);
    nxvm_hardware_chips_rtc146818_advance(rtc, ticks);
    lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) == 1u);
    nxvm_hardware_chips_rtc146818_destroy(rtc);
}

static void nxvm_hardware_test_chips_rtc146818_check_phase_continuity(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {65536u, 8u, 65u, LIB_FALSE};
    for (lib_u8 divider = 0u; divider < 3u; ++divider) {
        for (lib_u8 rate = 1u; rate < 16u; ++rate) {
            nxvm_hardware_chips_rtc146818_device *whole = LIB_NULL, *split = LIB_NULL;
            lib_u64 whole_ticks = 0u, split_ticks = 0u;
            lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &whole) == LIB_STATUS_OK);
            lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &split) == LIB_STATUS_OK);
            nxvm_hardware_chips_rtc146818_write_register(whole, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(divider * 16u + rate));
            nxvm_hardware_chips_rtc146818_write_register(split, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(divider * 16u + rate));
            nxvm_hardware_chips_rtc146818_write_register(whole, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H |
                NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
            nxvm_hardware_chips_rtc146818_write_register(split, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H |
                NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
            nxvm_hardware_chips_rtc146818_advance(whole, 500123u);
            nxvm_hardware_chips_rtc146818_advance(split, 17u);
            nxvm_hardware_chips_rtc146818_advance(split, 65536u);
            nxvm_hardware_chips_rtc146818_advance(split, 434570u);
            lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(whole, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) ==
                nxvm_hardware_chips_rtc146818_read_register(split, NXVM_HARDWARE_CHIPS_RTC146818_SECOND));
            lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(whole, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) ==
                nxvm_hardware_chips_rtc146818_read_register(split, NXVM_HARDWARE_CHIPS_RTC146818_REG_C));
            lib_test_assert(nxvm_hardware_chips_rtc146818_get_square_wave(whole) == nxvm_hardware_chips_rtc146818_get_square_wave(split));
            lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(whole, &whole_ticks) == LIB_STATUS_OK);
            lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(split, &split_ticks) == LIB_STATUS_OK);
            lib_test_assert(whole_ticks == split_ticks);
            nxvm_hardware_chips_rtc146818_destroy(whole);
            nxvm_hardware_chips_rtc146818_destroy(split);
        }
    }
    {
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x20u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
        nxvm_hardware_chips_rtc146818_advance(rtc, 16384u);
        lib_test_assert(!nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x2fu);
        lib_test_assert(nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) == 0u);
        nxvm_hardware_chips_rtc146818_advance(rtc, 16384u);
        lib_test_assert(!nxvm_hardware_chips_rtc146818_get_square_wave(rtc));
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) == NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF);
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_check_flags_and_enables(void)
{
    static const lib_u8 flags[] = {0u, NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF, NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF};
    const nxvm_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, LIB_FALSE};
    /* AF occurs during an update; AF without UF is not independently reachable. */
    for (lib_u8 scenario = 0u; scenario < 48u; ++scenario) {
        lib_u8 expected = flags[scenario / 8u];
        lib_u8 enable = (lib_u8)((scenario % 8u) << 4u);
        lib_bool asserted = (expected & enable) != 0u;
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        nxvm_hardware_test_chips_rtc146818_output_probe probe = {LIB_FALSE, 0u};
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, nxvm_hardware_test_chips_rtc146818_output, &probe, &rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A,
            (expected & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF) != 0u ? 0x2fu : 0x20u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_HOUR_ALARM,
            (expected & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_AF) != 0u ? 0xc0u : 0x23u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM, 0xc0u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 0xc0u);
        nxvm_hardware_chips_rtc146818_advance(rtc, (expected & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_UF) != 0u ?
            32768u : (expected & NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF) != 0u ? 16384u : 0u);
        lib_test_assert(!probe.level && probe.edges == 0u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C, 0u);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_D, 0u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_D) == NXVM_HARDWARE_CHIPS_RTC146818_REG_D_VRT);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | enable);
        lib_test_assert(probe.level == asserted);
        /* Disabling delivery preserves flags; re-enabling republishes their level. */
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H);
        lib_test_assert(!probe.level);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | enable);
        lib_test_assert(probe.level == asserted);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) ==
            (expected | (asserted ? NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF : 0u)));
        lib_test_assert(!probe.level && probe.edges == (asserted ? 4u : 0u));
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) == 0u);
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_check_ram_reset(void)
{
    for (lib_u8 extended = LIB_FALSE; extended <= LIB_TRUE; ++extended) {
        const nxvm_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, extended};
        const lib_u8 count = extended ? NXVM_HARDWARE_CHIPS_RTC146818_REGISTER_COUNT :
            NXVM_HARDWARE_CHIPS_RTC146818_DEFAULT_REGISTER_COUNT;
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;

        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        for (lib_u8 index = 0x0eu; index < count; ++index)
            nxvm_hardware_chips_rtc146818_write_register(rtc, index, (lib_u8)(index ^ 0xa5u));
        nxvm_hardware_chips_rtc146818_write_register(rtc, count, 0x5au);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, count) == 0u);
        nxvm_hardware_chips_rtc146818_reset(rtc);
        for (lib_u8 index = 0x0eu; index < count; ++index)
            lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, index) == (lib_u8)(index ^ 0xa5u));
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_check_zero_elapsed(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, LIB_FALSE};
    for (lib_u8 scenario = 0u; scenario < 4u; ++scenario) {
        nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        nxvm_hardware_test_chips_rtc146818_output_probe probe = {LIB_FALSE, 0u};
        lib_u64 before, after;
        lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, nxvm_hardware_test_chips_rtc146818_output, &probe, &rtc) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H |
            NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SQWE |
            (scenario >= 2u ? NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET : 0u));
        nxvm_hardware_chips_rtc146818_advance(rtc, scenario & 1u ? 32u : 16u);
        const lib_u32 edges = probe.edges;
        const lib_bool irq = probe.level, square = nxvm_hardware_chips_rtc146818_get_square_wave(rtc);
        lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &before) == LIB_STATUS_OK);
        nxvm_hardware_chips_rtc146818_advance(rtc, 0u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &after) == LIB_STATUS_OK && before == after);
        lib_test_assert(probe.edges == edges && probe.level == irq);
        lib_test_assert(nxvm_hardware_chips_rtc146818_get_square_wave(rtc) == square);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_SECOND) == 0u);
        lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_C) ==
            (scenario & 1u ? NXVM_HARDWARE_CHIPS_RTC146818_REG_C_PF | NXVM_HARDWARE_CHIPS_RTC146818_REG_C_IRQF : 0u));
        nxvm_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void nxvm_hardware_test_chips_rtc146818_check_wide_periodic_deadlines(void)
{
    const lib_u32 divisors[] = {101u, 32768u, 65521u, 65536u, 0x80000007u, LIB_UINT32_MAX};
    for (lib_size i = 0u; i < sizeof(divisors) / sizeof(divisors[0]); ++i) {
        for (lib_u8 rate = 0u; rate < 16u; ++rate) {
            const nxvm_hardware_chips_rtc146818_config config = {divisors[i], 0u, 0u, LIB_FALSE};
            const lib_u32 hz = rate == 0u ? 0u : rate == 1u ? 256u :
                rate == 2u ? 128u : 32768u >> (rate - 1u);
            nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
            lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, 0x60u);
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(0x20u | rate));
            nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B, NXVM_HARDWARE_CHIPS_RTC146818_REG_B_SET | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_PIE);
            for (lib_u32 step = 0u; step < 256u; ++step) {
                const lib_u64 phase = (lib_u64)step * divisors[i] / 256u;
                const lib_u64 previous = step == 0u ? 0u :
                    (lib_u64)(step - 1u) * divisors[i] / 256u;
                lib_u64 ticks = 0u;
                nxvm_hardware_chips_rtc146818_advance(rtc, phase - previous);
                const lib_status status = nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks);
                if (hz == 0u) {
                    lib_test_assert(status == LIB_STATUS_INVALID_STATE && ticks == 0u);
                } else {
                    const lib_u64 remaining = divisors[i] - (phase * hz) % divisors[i];
                    lib_test_assert(status == LIB_STATUS_OK);
                    lib_test_assert(ticks == (remaining + hz - 1u) / hz);
                }
            }
            nxvm_hardware_chips_rtc146818_destroy(rtc);
        }
    }
}

lib_i32 main(void)
{
    const nxvm_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, LIB_FALSE};
    const nxvm_hardware_chips_rtc146818_config invalid = {0u, 0u, 0u, LIB_FALSE};
    const nxvm_hardware_chips_rtc146818_config invalid_extended = {32768u, 8u, 65u, 2u};
    nxvm_hardware_chips_rtc146818_device *rtc = LIB_NULL;
    nxvm_hardware_test_chips_rtc146818_output_probe probe = {LIB_FALSE, 0u};
    lib_u64 ticks = 123u;
    lib_test_assert(nxvm_hardware_chips_rtc146818_create(&invalid, LIB_NULL, LIB_NULL, &rtc) ==
        LIB_STATUS_INVALID_ARGUMENT && rtc == LIB_NULL);
    lib_test_assert(nxvm_hardware_chips_rtc146818_create(&invalid_extended, LIB_NULL, LIB_NULL, &rtc) ==
        LIB_STATUS_INVALID_ARGUMENT && rtc == LIB_NULL);
    lib_test_assert(nxvm_hardware_chips_rtc146818_create(&config, nxvm_hardware_test_chips_rtc146818_output, &probe, &rtc) == LIB_STATUS_OK);
    lib_test_assert(nxvm_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(ticks == 123u);
    nxvm_hardware_chips_rtc146818_write_register(rtc, 64u, 255u);
    lib_test_assert(nxvm_hardware_chips_rtc146818_read_register(rtc, 64u) == 0u);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    nxvm_hardware_chips_rtc146818_advance(rtc, 32768u);
    lib_test_assert(probe.level && probe.edges == 1u);
    nxvm_hardware_chips_rtc146818_advance(rtc, 32768u);
    lib_test_assert(probe.edges == 1u);
    nxvm_hardware_chips_rtc146818_reset(rtc);
    lib_test_assert(!probe.level && probe.edges == 2u);
    nxvm_hardware_chips_rtc146818_write_register(rtc, NXVM_HARDWARE_CHIPS_RTC146818_REG_B,
        NXVM_HARDWARE_CHIPS_RTC146818_REG_B_24H | NXVM_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    nxvm_hardware_chips_rtc146818_advance(rtc, 32768u);
    nxvm_hardware_chips_rtc146818_destroy(rtc);
    lib_test_assert(!probe.level && probe.edges == 4u);
    nxvm_hardware_chips_rtc146818_destroy(LIB_NULL);
    nxvm_hardware_test_chips_rtc146818_check_month_inputs();
    nxvm_hardware_test_chips_rtc146818_check_divider_rates();
    nxvm_hardware_test_chips_rtc146818_check_wide_periodic_deadlines();
    nxvm_hardware_test_chips_rtc146818_check_update_bases();
    nxvm_hardware_test_chips_rtc146818_check_set_phase();
    nxvm_hardware_test_chips_rtc146818_check_phase_continuity();
    nxvm_hardware_test_chips_rtc146818_check_flags_and_enables();
    nxvm_hardware_test_chips_rtc146818_check_ram_reset();
    nxvm_hardware_test_chips_rtc146818_check_zero_elapsed();
    return 0;
}
