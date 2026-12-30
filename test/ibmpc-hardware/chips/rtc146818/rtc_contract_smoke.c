#include "lib/types/test_interface.h"
#include "ibmpc-hardware/chips/rtc146818/rtc146818_interface.h"

typedef struct ibmpc_hardware_test_chips_rtc146818_output_probe {
    lib_bool level;
    lib_u32 edges;
} ibmpc_hardware_test_chips_rtc146818_output_probe;

static void ibmpc_hardware_test_chips_rtc146818_output(void *context, lib_bool asserted)
{
    ibmpc_hardware_test_chips_rtc146818_output_probe *probe = context;
    probe->level = asserted;
    ++probe->edges;
}

static void ibmpc_hardware_test_chips_rtc146818_check_month_inputs(void)
{
    const ibmpc_hardware_chips_rtc146818_config config = {1u, 0u, 0u, LIB_FALSE};
    lib_u32 binary, month;
    for (binary = 0u; binary < 2u; ++binary) {
        for (month = 0u; month < 256u; ++month) {
            ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
            lib_u64 ticks = 0u;
            lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL,
                &rtc) == LIB_STATUS_OK);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
                IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_AIE |
                (binary ? IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_DM : 0u));
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_MONTH, (lib_u8)month);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_HOUR, binary ? 23u : 0x23u);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_MINUTE, binary ? 59u : 0x59u);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND, binary ? 59u : 0x59u);
            /* Default alarms match midnight. Preview must not mutate state. */
            lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK);
            lib_test_assert(ticks == 1u);
            lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) ==
                (binary ? 59u : 0x59u));
            ibmpc_hardware_chips_rtc146818_advance(rtc, ticks);
            lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) == 0u);
            lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) &
                IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_AF);
            ibmpc_hardware_chips_rtc146818_destroy(rtc);
        }
    }
}

static void ibmpc_hardware_test_chips_rtc146818_check_divider_rates(void)
{
    static const lib_u32 rates[2][16] = {
        {0u, 32768u, 16384u, 8192u, 4096u, 2048u, 1024u, 512u,
            256u, 128u, 64u, 32u, 16u, 8u, 4u, 2u},
        {0u, 256u, 128u, 8192u, 4096u, 2048u, 1024u, 512u,
            256u, 128u, 64u, 32u, 16u, 8u, 4u, 2u}
    };
    const ibmpc_hardware_chips_rtc146818_config config = {65536u, 0u, 0u, LIB_FALSE};
    for (lib_u8 divider = 0u; divider < 8u; ++divider) {
        for (lib_u8 rate = 0u; rate < 16u; ++rate) {
            ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
            ibmpc_hardware_test_chips_rtc146818_output_probe probe = {LIB_FALSE, 0u};
            lib_u64 ticks = 0u;
            lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, ibmpc_hardware_test_chips_rtc146818_output, &probe, &rtc) == LIB_STATUS_OK);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, 0x60u);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(divider * 16u + rate));
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
                IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SET | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
            if (divider >= 3u || rate == 0u) {
                /* Test-mode encodings are inactive, not silicon-qualified. */
                lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_INVALID_STATE);
                ibmpc_hardware_chips_rtc146818_advance(rtc, config.ticks_per_second);
                lib_test_assert(!probe.level && !ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
                lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) == 0u);
            } else {
                lib_u64 period = config.ticks_per_second / rates[divider == 2u][rate];
                lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == period);
                ibmpc_hardware_chips_rtc146818_advance(rtc, period / 2u - 1u);
                lib_test_assert(!probe.level && !ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
                ibmpc_hardware_chips_rtc146818_advance(rtc, 1u);
                lib_test_assert(!probe.level && ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
                ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
                    IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SET | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE);
                lib_test_assert(!ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
                ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
                    IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SET | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
                lib_test_assert(ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
                lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == period / 2u);
                ibmpc_hardware_chips_rtc146818_advance(rtc, ticks);
                lib_test_assert(probe.level && !ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
                lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) ==
                    (IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_IRQF));
                lib_test_assert(!probe.level);
            }
            ibmpc_hardware_chips_rtc146818_destroy(rtc);
        }
    }
}

static void ibmpc_hardware_test_chips_rtc146818_check_update_bases(void)
{
    for (lib_u8 divider = 0u; divider < 3u; ++divider) {
        const ibmpc_hardware_chips_rtc146818_config config = {1000000u, 0u, 0u, LIB_FALSE};
        ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_u64 ticks = 0u;
        lib_u32 duration = divider == 2u ? 1984u : 248u;
        lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        for (lib_u8 reset = 0x60u; reset <= 0x70u; reset += 0x10u) {
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, reset);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(divider * 16u));
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
            (void)ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C);
            lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK && ticks == 500000u + duration);
            ibmpc_hardware_chips_rtc146818_advance(rtc, 500000u - 245u);
            lib_test_assert((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A) & IBMPC_HARDWARE_CHIPS_RTC146818_REG_A_UIP) == 0u);
            ibmpc_hardware_chips_rtc146818_advance(rtc, 1u);
            lib_test_assert((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A) & IBMPC_HARDWARE_CHIPS_RTC146818_REG_A_UIP) != 0u);
            ibmpc_hardware_chips_rtc146818_advance(rtc, 244u + duration - 1u);
            lib_test_assert((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) & IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF) == 0u);
            ibmpc_hardware_chips_rtc146818_advance(rtc, 1u);
            lib_test_assert((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) & IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF) != 0u);
        }
        ibmpc_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void ibmpc_hardware_test_chips_rtc146818_check_set_phase(void)
{
    const ibmpc_hardware_chips_rtc146818_config config = {7u, 1u, 1u, LIB_FALSE};
    ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
    lib_u64 ticks = 0u;
    lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
    ibmpc_hardware_chips_rtc146818_advance(rtc, 5u);
    lib_test_assert((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A) & IBMPC_HARDWARE_CHIPS_RTC146818_REG_A_UIP) != 0u);
    ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SET | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H);
    lib_test_assert((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B) & IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE) == 0u);
    lib_test_assert((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A) & IBMPC_HARDWARE_CHIPS_RTC146818_REG_A_UIP) == 0u);
    ibmpc_hardware_chips_rtc146818_advance(rtc, LIB_UINT64_MAX);
    lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) == 0u);
    lib_test_assert((ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) &
        (IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_AF)) == 0u);
    ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_OK &&
        ticks == 7u - (5u + LIB_UINT64_MAX % 7u) % 7u);
    ibmpc_hardware_chips_rtc146818_advance(rtc, ticks);
    lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) == 1u);
    ibmpc_hardware_chips_rtc146818_destroy(rtc);
}

static void ibmpc_hardware_test_chips_rtc146818_check_phase_continuity(void)
{
    const ibmpc_hardware_chips_rtc146818_config config = {65536u, 8u, 65u, LIB_FALSE};
    for (lib_u8 divider = 0u; divider < 3u; ++divider) {
        for (lib_u8 rate = 1u; rate < 16u; ++rate) {
            ibmpc_hardware_chips_rtc146818_device *whole = LIB_NULL, *split = LIB_NULL;
            lib_u64 whole_ticks = 0u, split_ticks = 0u;
            lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &whole) == LIB_STATUS_OK);
            lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &split) == LIB_STATUS_OK);
            ibmpc_hardware_chips_rtc146818_write_register(whole, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(divider * 16u + rate));
            ibmpc_hardware_chips_rtc146818_write_register(split, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(divider * 16u + rate));
            ibmpc_hardware_chips_rtc146818_write_register(whole, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H |
                IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
            ibmpc_hardware_chips_rtc146818_write_register(split, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H |
                IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
            ibmpc_hardware_chips_rtc146818_advance(whole, 500123u);
            ibmpc_hardware_chips_rtc146818_advance(split, 17u);
            ibmpc_hardware_chips_rtc146818_advance(split, 65536u);
            ibmpc_hardware_chips_rtc146818_advance(split, 434570u);
            lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(whole, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) ==
                ibmpc_hardware_chips_rtc146818_read_register(split, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND));
            lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(whole, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) ==
                ibmpc_hardware_chips_rtc146818_read_register(split, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C));
            lib_test_assert(ibmpc_hardware_chips_rtc146818_get_square_wave(whole) == ibmpc_hardware_chips_rtc146818_get_square_wave(split));
            lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(whole, &whole_ticks) == LIB_STATUS_OK);
            lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(split, &split_ticks) == LIB_STATUS_OK);
            lib_test_assert(whole_ticks == split_ticks);
            ibmpc_hardware_chips_rtc146818_destroy(whole);
            ibmpc_hardware_chips_rtc146818_destroy(split);
        }
    }
    {
        ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, 0x20u);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SET | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SQWE);
        ibmpc_hardware_chips_rtc146818_advance(rtc, 16384u);
        lib_test_assert(!ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, 0x2fu);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
        lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) == 0u);
        ibmpc_hardware_chips_rtc146818_advance(rtc, 16384u);
        lib_test_assert(!ibmpc_hardware_chips_rtc146818_get_square_wave(rtc));
        lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) == IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF);
        ibmpc_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void ibmpc_hardware_test_chips_rtc146818_check_flags_and_enables(void)
{
    static const lib_u8 flags[] = {0u, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_AF,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_AF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF};
    const ibmpc_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, LIB_FALSE};
    /* AF occurs during an update; AF without UF is not independently reachable. */
    for (lib_u8 scenario = 0u; scenario < 48u; ++scenario) {
        lib_u8 expected = flags[scenario / 8u];
        lib_u8 enable = (lib_u8)((scenario % 8u) << 4u);
        lib_bool asserted = (expected & enable) != 0u;
        ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        ibmpc_hardware_test_chips_rtc146818_output_probe probe = {LIB_FALSE, 0u};
        lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, ibmpc_hardware_test_chips_rtc146818_output, &probe, &rtc) == LIB_STATUS_OK);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A,
            (expected & IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF) != 0u ? 0x2fu : 0x20u);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_HOUR_ALARM,
            (expected & IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_AF) != 0u ? 0xc0u : 0x23u);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM, 0xc0u);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND_ALARM, 0xc0u);
        ibmpc_hardware_chips_rtc146818_advance(rtc, (expected & IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF) != 0u ?
            32768u : (expected & IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF) != 0u ? 16384u : 0u);
        lib_test_assert(!probe.level && probe.edges == 0u);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C, 0u);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_D, 0u);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_D) == IBMPC_HARDWARE_CHIPS_RTC146818_REG_D_VRT);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | enable);
        lib_test_assert(probe.level == asserted);
        /* Disabling delivery preserves flags; re-enabling republishes their level. */
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H);
        lib_test_assert(!probe.level);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | enable);
        lib_test_assert(probe.level == asserted);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) ==
            (expected | (asserted ? IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_IRQF : 0u)));
        lib_test_assert(!probe.level && probe.edges == (asserted ? 4u : 0u));
        lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) == 0u);
        ibmpc_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void ibmpc_hardware_test_chips_rtc146818_check_ram_reset(void)
{
    for (lib_u8 extended = LIB_FALSE; extended <= LIB_TRUE; ++extended) {
        const ibmpc_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, extended};
        const lib_u8 count = extended ? IBMPC_HARDWARE_CHIPS_RTC146818_REGISTER_COUNT :
            IBMPC_HARDWARE_CHIPS_RTC146818_DEFAULT_REGISTER_COUNT;
        ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;

        lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
        for (lib_u8 index = 0x0eu; index < count; ++index)
            ibmpc_hardware_chips_rtc146818_write_register(rtc, index, (lib_u8)(index ^ 0xa5u));
        ibmpc_hardware_chips_rtc146818_write_register(rtc, count, 0x5au);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, count) == 0u);
        ibmpc_hardware_chips_rtc146818_reset(rtc);
        for (lib_u8 index = 0x0eu; index < count; ++index)
            lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, index) == (lib_u8)(index ^ 0xa5u));
        ibmpc_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void ibmpc_hardware_test_chips_rtc146818_check_zero_elapsed(void)
{
    const ibmpc_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, LIB_FALSE};
    for (lib_u8 scenario = 0u; scenario < 4u; ++scenario) {
        ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
        ibmpc_hardware_test_chips_rtc146818_output_probe probe = {LIB_FALSE, 0u};
        lib_u64 before, after;
        lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, ibmpc_hardware_test_chips_rtc146818_output, &probe, &rtc) == LIB_STATUS_OK);
        ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H |
            IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SQWE |
            (scenario >= 2u ? IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SET : 0u));
        ibmpc_hardware_chips_rtc146818_advance(rtc, scenario & 1u ? 32u : 16u);
        const lib_u32 edges = probe.edges;
        const lib_bool irq = probe.level, square = ibmpc_hardware_chips_rtc146818_get_square_wave(rtc);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &before) == LIB_STATUS_OK);
        ibmpc_hardware_chips_rtc146818_advance(rtc, 0u);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &after) == LIB_STATUS_OK && before == after);
        lib_test_assert(probe.edges == edges && probe.level == irq);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_get_square_wave(rtc) == square);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) == 0u);
        lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_C) ==
            (scenario & 1u ? IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF | IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_IRQF : 0u));
        ibmpc_hardware_chips_rtc146818_destroy(rtc);
    }
}

static void ibmpc_hardware_test_chips_rtc146818_check_wide_periodic_deadlines(void)
{
    const lib_u32 divisors[] = {101u, 32768u, 65521u, 65536u, 0x80000007u, LIB_UINT32_MAX};
    for (lib_size i = 0u; i < sizeof(divisors) / sizeof(divisors[0]); ++i) {
        for (lib_u8 rate = 0u; rate < 16u; ++rate) {
            const ibmpc_hardware_chips_rtc146818_config config = {divisors[i], 0u, 0u, LIB_FALSE};
            const lib_u32 hz = rate == 0u ? 0u : rate == 1u ? 256u :
                rate == 2u ? 128u : 32768u >> (rate - 1u);
            ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
            lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, LIB_NULL, LIB_NULL, &rtc) == LIB_STATUS_OK);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, 0x60u);
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_A, (lib_u8)(0x20u | rate));
            ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SET | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE);
            for (lib_u32 step = 0u; step < 256u; ++step) {
                const lib_u64 phase = (lib_u64)step * divisors[i] / 256u;
                const lib_u64 previous = step == 0u ? 0u :
                    (lib_u64)(step - 1u) * divisors[i] / 256u;
                lib_u64 ticks = 0u;
                ibmpc_hardware_chips_rtc146818_advance(rtc, phase - previous);
                const lib_status status = ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks);
                if (hz == 0u) {
                    lib_test_assert(status == LIB_STATUS_INVALID_STATE && ticks == 0u);
                } else {
                    const lib_u64 remaining = divisors[i] - (phase * hz) % divisors[i];
                    lib_test_assert(status == LIB_STATUS_OK);
                    lib_test_assert(ticks == (remaining + hz - 1u) / hz);
                }
            }
            ibmpc_hardware_chips_rtc146818_destroy(rtc);
        }
    }
}

lib_i32 main(void)
{
    const ibmpc_hardware_chips_rtc146818_config config = {32768u, 8u, 65u, LIB_FALSE};
    const ibmpc_hardware_chips_rtc146818_config invalid = {0u, 0u, 0u, LIB_FALSE};
    const ibmpc_hardware_chips_rtc146818_config invalid_extended = {32768u, 8u, 65u, 2u};
    ibmpc_hardware_chips_rtc146818_device *rtc = LIB_NULL;
    ibmpc_hardware_test_chips_rtc146818_output_probe probe = {LIB_FALSE, 0u};
    lib_u64 ticks = 123u;
    lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&invalid, LIB_NULL, LIB_NULL, &rtc) ==
        LIB_STATUS_INVALID_ARGUMENT && rtc == LIB_NULL);
    lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&invalid_extended, LIB_NULL, LIB_NULL, &rtc) ==
        LIB_STATUS_INVALID_ARGUMENT && rtc == LIB_NULL);
    lib_test_assert(ibmpc_hardware_chips_rtc146818_create(&config, ibmpc_hardware_test_chips_rtc146818_output, &probe, &rtc) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_rtc146818_ticks_until_irq(rtc, &ticks) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(ticks == 123u);
    ibmpc_hardware_chips_rtc146818_write_register(rtc, 64u, 255u);
    lib_test_assert(ibmpc_hardware_chips_rtc146818_read_register(rtc, 64u) == 0u);
    ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    ibmpc_hardware_chips_rtc146818_advance(rtc, 32768u);
    lib_test_assert(probe.level && probe.edges == 1u);
    ibmpc_hardware_chips_rtc146818_advance(rtc, 32768u);
    lib_test_assert(probe.edges == 1u);
    ibmpc_hardware_chips_rtc146818_reset(rtc);
    lib_test_assert(!probe.level && probe.edges == 2u);
    ibmpc_hardware_chips_rtc146818_write_register(rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE);
    ibmpc_hardware_chips_rtc146818_advance(rtc, 32768u);
    ibmpc_hardware_chips_rtc146818_destroy(rtc);
    lib_test_assert(!probe.level && probe.edges == 4u);
    ibmpc_hardware_chips_rtc146818_destroy(LIB_NULL);
    ibmpc_hardware_test_chips_rtc146818_check_month_inputs();
    ibmpc_hardware_test_chips_rtc146818_check_divider_rates();
    ibmpc_hardware_test_chips_rtc146818_check_wide_periodic_deadlines();
    ibmpc_hardware_test_chips_rtc146818_check_update_bases();
    ibmpc_hardware_test_chips_rtc146818_check_set_phase();
    ibmpc_hardware_test_chips_rtc146818_check_phase_continuity();
    ibmpc_hardware_test_chips_rtc146818_check_flags_and_enables();
    ibmpc_hardware_test_chips_rtc146818_check_ram_reset();
    ibmpc_hardware_test_chips_rtc146818_check_zero_elapsed();
    return 0;
}
