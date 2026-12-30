#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "ibmpc-hardware/chips/pit825x/pit825x_interface.h"

typedef struct {
    lib_u8 level[16];
    lib_u32 count;
    lib_bool last_level;
} ibmpc_hardware_test_chips_pit825x_waveform_probe;

static void ibmpc_hardware_test_chips_pit825x_waveform_output(void *owner,
    lib_bool asserted)
{
    ibmpc_hardware_test_chips_pit825x_waveform_probe *probe =
        (ibmpc_hardware_test_chips_pit825x_waveform_probe *)owner;
    if (probe->count < 16u) probe->level[probe->count] = asserted;
    ++probe->count;
    probe->last_level = asserted;
}

static void ibmpc_hardware_test_chips_pit825x_waveform_write(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 control,
    lib_u16 count)
{
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, control);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, count & 0xffu);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, count >> 8);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
}

static lib_u8 ibmpc_hardware_test_chips_pit825x_waveform_read(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 counter)
{
    lib_u8 value = 0u;
    lib_test_assert(ibmpc_hardware_chips_pit825x_read_counter(pit, counter, &value) == LIB_STATUS_OK);
    return value;
}

static lib_i32 ibmpc_hardware_test_chips_pit825x_waveform_expect(lib_u8 actual,
    lib_u8 expected)
{
    return actual == expected ? 0 : 1;
}

static lib_i32 ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u64 expected)
{
    lib_u64 actual = 0u;

    return ibmpc_hardware_chips_pit825x_ticks_until_output(pit, 0u, &actual) !=
        LIB_STATUS_OK || actual != expected;
}

static lib_i32 ibmpc_hardware_test_chips_pit825x_waveform_deadline_cases(ibmpc_hardware_chips_pit825x_device *pit)
{
    lib_i32 failed = 0;

    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 2u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    failed |= ibmpc_hardware_chips_pit825x_ticks_until_output(pit, 0u, &(lib_u64) {0u}) !=
        LIB_STATUS_INVALID_STATE;

    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x32u, 3u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);

    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 2u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);

    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 4u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 2u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);

    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x38u, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);

    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x3au, 3u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_pit825x_waveform_terminal_cases(ibmpc_hardware_chips_pit825x_device *pit)
{
    static const lib_u8 modes[] = {0u, 1u, 4u, 5u};
    ibmpc_hardware_test_chips_pit825x_waveform_probe probe;
    lib_uptr row;
    lib_i32 failed = 0;
    lib_memory_set(&probe, 0u, sizeof(probe));
    ibmpc_hardware_chips_pit825x_set_output(pit, 0u, ibmpc_hardware_test_chips_pit825x_waveform_output, &probe);
    for (row = 0u; row < 8u; ++row) {
        lib_u8 mode = modes[row / 2u];
        lib_bool bcd = (row & 1u) != 0u;
        lib_bool triggered = mode == 1u || mode == 5u;
        lib_u16 count;
        lib_u64 ticks = 0u;
        ibmpc_hardware_chips_pit825x_reset(pit);
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, triggered ? LIB_FALSE : LIB_TRUE);
        ibmpc_hardware_test_chips_pit825x_waveform_write(pit, (lib_u8)(0x30u | mode << 1u | bcd), 2u);
        if (triggered) {
            ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
            ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        }
        ibmpc_hardware_chips_pit825x_advance(pit, 3u);
        ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0u);
        count = ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u);
        count |= (lib_u16)ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) << 8u;
        failed |= count != (bcd ? 0x9999u : 0xffffu);
        failed |= !ibmpc_hardware_chips_pit825x_get_output(pit, 0u);
        failed |= ibmpc_hardware_chips_pit825x_ticks_until_output(pit, 0u, &ticks) != LIB_STATUS_INVALID_STATE;
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0u);
        count = ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u);
        count |= (lib_u16)ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) << 8u;
        failed |= count != (triggered ? (bcd ? 0x9998u : 0xfffeu) :
            (bcd ? 0x9999u : 0xffffu));
        if (!triggered) ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
        lib_memory_set(&probe, 0u, sizeof(probe));
        ibmpc_hardware_chips_pit825x_advance(pit, bcd ? 10000u : 65536u);
        ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0u);
        lib_u16 wrapped = ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u);
        wrapped |= (lib_u16)ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) << 8u;
        failed |= wrapped != count;
        failed |= !ibmpc_hardware_chips_pit825x_get_output(pit, 0u) || probe.count != 0u;
    }
    for (row = 0u; row < 2u; ++row) {
        ibmpc_hardware_chips_pit825x_reset(pit);
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, row == 1u ? LIB_FALSE : LIB_TRUE);
        ibmpc_hardware_test_chips_pit825x_waveform_write(pit, row == 1u ? 0x3au : 0x38u, 2u);
        if (row == 1u) {
            ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
            ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        }
        ibmpc_hardware_chips_pit825x_advance(pit, 2u);
        failed |= ibmpc_hardware_chips_pit825x_get_output(pit, 0u);
        lib_memory_set(&probe, 0u, sizeof(probe));
        ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 3u);
        ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u);
        if (row == 1u) {
            ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
            ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
        }
        ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        failed |= !ibmpc_hardware_chips_pit825x_get_output(pit, 0u);
        failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
        failed |= probe.count != 1u || probe.level[0] != LIB_TRUE;
    }
    ibmpc_hardware_chips_pit825x_set_output(pit, 0u, LIB_NULL, LIB_NULL);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_pit825x_waveform_mode3_count_cases(ibmpc_hardware_chips_pit825x_device *pit,
    ibmpc_hardware_chips_pit825x_personality personality)
{
    static const lib_u8 count_8253[] = {5u, 4u, 2u, 5u, 2u, 5u};
    static const lib_u8 count_8254[] = {4u, 2u, 0u, 4u, 2u, 4u};
    static const lib_u8 deadlines[] = {3u, 2u, 1u, 2u, 1u, 3u};
    const lib_u8 *counts = personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ?
        count_8253 : count_8254;
    lib_u8 bcd;
    lib_u32 index;
    lib_i32 failed = 0;

    for (bcd = 0u; bcd < 2u; ++bcd) {
        ibmpc_hardware_chips_pit825x_reset(pit);
        ibmpc_hardware_test_chips_pit825x_waveform_write(pit, (lib_u8)(0x36u | bcd), 5u);
        for (index = 0u; index < sizeof(count_8253); ++index) {
            ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0u);
            failed |= ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) != counts[index];
            failed |= ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;
            failed |= ibmpc_hardware_chips_pit825x_get_output(pit, 0u) !=
                (index < 3u || index == 5u);
            failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, deadlines[index]);
            ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        }
    }
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_pit825x_waveform_mode2_count_cases(ibmpc_hardware_chips_pit825x_device *pit,
    ibmpc_hardware_chips_pit825x_personality personality)
{
    static const lib_u8 count_8253[] = {3u, 2u, 1u, 0u, 2u, 1u, 0u};
    static const lib_u8 count_8254[] = {3u, 2u, 1u, 3u, 2u, 1u, 3u};
    lib_bool is_8253 = personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253;
    const lib_u8 *counts = is_8253 ? count_8253 : count_8254;
    lib_u8 bcd;
    lib_i32 failed = 0;

    for (bcd = 0u; bcd < 2u; ++bcd) {
        lib_uptr index;
        ibmpc_hardware_chips_pit825x_reset(pit);
        ibmpc_hardware_test_chips_pit825x_waveform_write(pit, (lib_u8)(0x34u | bcd), 3u);
        for (index = 0u; index < sizeof(count_8253); ++index) {
            lib_u16 count;
            lib_bool low = counts[index] == (is_8253 ? 0u : 1u);
            lib_u64 deadline = low ? 1u : counts[index] - (is_8253 ? 0u : 1u);
            ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0u);
            count = ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u);
            count |= (lib_u16)ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) << 8u;
            failed |= count != counts[index] ||
                ibmpc_hardware_chips_pit825x_get_output(pit, 0u) != !low;
            failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, deadline);
            ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        }
    }
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_pit825x_waveform_output_cases(ibmpc_hardware_chips_pit825x_device *pit,
    ibmpc_hardware_chips_pit825x_personality personality)
{
    ibmpc_hardware_test_chips_pit825x_waveform_probe probe = {0};
    lib_u8 mode;
    lib_i32 failed = 0;

    ibmpc_hardware_chips_pit825x_set_output(pit, 0u, ibmpc_hardware_test_chips_pit825x_waveform_output, &probe);
    for (mode = 1u; mode < 6u; ++mode) {
        ibmpc_hardware_chips_pit825x_reset(pit);
        lib_memory_set(&probe, 0u, sizeof(probe));
        ibmpc_hardware_chips_pit825x_write_register(pit, 3u, (lib_u8)(0x30u | mode << 1u));
        failed |= probe.count != 1u || probe.level[0] != LIB_TRUE;
        ibmpc_hardware_chips_pit825x_write_register(pit, 3u, (lib_u8)(0x30u | mode << 1u));
        failed |= probe.count != 1u;
        ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x30u);
        failed |= probe.count != 2u || probe.level[1] != LIB_FALSE;
    }
    for (mode = 2u; mode <= 3u; ++mode) {
        ibmpc_hardware_chips_pit825x_reset(pit);
        ibmpc_hardware_test_chips_pit825x_waveform_write(pit, (lib_u8)(0x30u | mode << 1u), 4u);
        ibmpc_hardware_chips_pit825x_advance(pit, mode == 2u ?
            (personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ? 4u : 3u) : 2u);
        failed |= ibmpc_hardware_chips_pit825x_get_output(pit, 0u);
        lib_memory_set(&probe, 0u, sizeof(probe));
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        failed |= !ibmpc_hardware_chips_pit825x_get_output(pit, 0u) ||
            probe.count != 1u || probe.level[0] != LIB_TRUE;
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        ibmpc_hardware_chips_pit825x_advance(pit, 3u);
        failed |= probe.count != 1u;
    }
    ibmpc_hardware_chips_pit825x_set_output(pit, 0u, LIB_NULL, LIB_NULL);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_pit825x_waveform_pending_cases(ibmpc_hardware_chips_pit825x_device *pit,
    ibmpc_hardware_chips_pit825x_personality personality)
{
    static const lib_u8 controls[] = {0x32u, 0x3au};
    lib_uptr index;
    lib_i32 failed = 0;
    lib_u64 ticks = 0u;

    for (index = 0u; index < sizeof(controls) / sizeof(controls[0]); ++index) {
        ibmpc_hardware_chips_pit825x_reset(pit);
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        ibmpc_hardware_chips_pit825x_write_register(pit, 3u, controls[index]);
        ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 4u);
        ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u);
        failed |= ibmpc_hardware_chips_pit825x_ticks_until_output(pit, 0u, &ticks) !=
            LIB_STATUS_INVALID_STATE;
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
        ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 4u);
        failed |= ibmpc_hardware_chips_pit825x_get_output(pit, 0u) != (index != 0u);
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
        ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 6u);
        ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u);
        failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
        ibmpc_hardware_chips_pit825x_advance(pit, 3u);
        failed |= ibmpc_hardware_chips_pit825x_get_output(pit, 0u) != (index == 0u);
        if (index != 0u) {
            failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);
            ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        }
        failed |= ibmpc_hardware_chips_pit825x_ticks_until_output(pit, 0u, &ticks) !=
            LIB_STATUS_INVALID_STATE;
        ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
        ibmpc_hardware_chips_pit825x_advance(pit, 1u);
        failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 6u);
    }

    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 6u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 8u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit,
        personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ? 6u : 5u);
    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 8u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 6u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 4u);
    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x38u, 2u);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_chips_pit825x_get_output(pit, 0u) != LIB_FALSE;
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_chips_pit825x_get_output(pit, 0u) != LIB_TRUE;
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;
    return failed;
}

lib_i32 main(void)
{
    ibmpc_hardware_chips_pit825x_device *pit = LIB_NULL;
    ibmpc_hardware_test_chips_pit825x_waveform_probe probe;
    lib_i32 failed = 0;

    lib_memory_set(&probe, 0, sizeof(probe));
    if (ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254, &pit) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_chips_pit825x_set_output(pit, 0u, ibmpc_hardware_test_chips_pit825x_waveform_output,
        &probe);

    /* The output consumer observes OUT; it is not the counter's GATE source. */
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_chips_pit825x_set_output(pit, 0u, ibmpc_hardware_test_chips_pit825x_waveform_output,
        &probe);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 4u);
    failed |= ibmpc_hardware_chips_pit825x_get_output(pit, 0u) != LIB_FALSE;
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);

    /* Mode 0: a low GATE pauses the terminal-count transition. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 4u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    ibmpc_hardware_chips_pit825x_advance(pit, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    ibmpc_hardware_chips_pit825x_advance(pit, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* An LSB-only mode-0 count is complete at its single write, so a rewrite
     * must also restart OUT low before its new terminal transition. */
    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x10u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    ibmpc_hardware_chips_pit825x_advance(pit, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Mode 1 only starts on a rising GATE and supports retrigger. */
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x32u, 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);

    /* Mode 2 rewrites take effect at the current period boundary. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Mode 2 produces one low tick, then reloads high. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(probe.last_level, LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(probe.last_level, LIB_FALSE);

    /* Encodings 6 and 7 are the documented aliases of modes 2 and 3. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x3cu, 2u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x3eu, 4u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);

    /* Mode 3 has ceil(N/2) high ticks and floor(N/2) low ticks. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 5u);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Odd mode 3 starts CE at N-1 and decrements it by two. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 5u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x0000u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 4u;
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 3u, 0x0000u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 2u;
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;

    /* Mode 3 rewrites take effect only at the current half-cycle boundary. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 4u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    ibmpc_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Modes 4 and 5 retain a single low strobe. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x38u, 3u);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Modes 2/3 sample a rising GATE and reload on its next CLK. */
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 3u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 4u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 2u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);

    /* The mode-3 count-one edge case stays high without counter underflow. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 1u);
    ibmpc_hardware_chips_pit825x_advance(pit, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x3au, 2u);
    ibmpc_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    ibmpc_hardware_chips_pit825x_advance(pit, 3u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Zero loads are 65536 binary ticks and 10000 packed-BCD ticks. */
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 0u);
    ibmpc_hardware_chips_pit825x_advance(pit, 65535u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    ibmpc_hardware_test_chips_pit825x_waveform_write(pit, 0x31u, 0u);
    ibmpc_hardware_chips_pit825x_advance(pit, 9999u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    ibmpc_hardware_chips_pit825x_advance(pit, 1u);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_expect(
        ibmpc_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Mode 2 contributes an OUT low/high pair to its output consumer. */
    failed |= probe.count < 2u;
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_deadline_cases(pit);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_pending_cases(pit, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_terminal_cases(pit);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_output_cases(pit, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_mode2_count_cases(pit, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_mode3_count_cases(pit, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254);
    ibmpc_hardware_chips_pit825x_destroy(pit);
    if (ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253, &pit) != LIB_STATUS_OK) return 1;
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_pending_cases(pit, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_terminal_cases(pit);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_output_cases(pit, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_mode2_count_cases(pit, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
    failed |= ibmpc_hardware_test_chips_pit825x_waveform_mode3_count_cases(pit, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
    ibmpc_hardware_chips_pit825x_destroy(pit);
    if (failed) return 1;
    return 0;
}
