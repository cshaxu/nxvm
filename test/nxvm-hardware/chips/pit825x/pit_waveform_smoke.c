#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "nxvm-hardware/chips/pit825x/pit825x_interface.h"

typedef struct {
    lib_u8 level[16];
    lib_u32 count;
    lib_bool last_level;
} nxvm_hardware_test_chips_pit825x_waveform_probe;

static void nxvm_hardware_test_chips_pit825x_waveform_output(void *owner,
    lib_bool asserted)
{
    nxvm_hardware_test_chips_pit825x_waveform_probe *probe =
        (nxvm_hardware_test_chips_pit825x_waveform_probe *)owner;
    if (probe->count < 16u) probe->level[probe->count] = asserted;
    ++probe->count;
    probe->last_level = asserted;
}

static void nxvm_hardware_test_chips_pit825x_waveform_write(nxvm_hardware_chips_pit825x_device *pit, lib_u8 control,
    lib_u16 count)
{
    nxvm_hardware_chips_pit825x_write_register(pit, 3u, control);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, count & 0xffu);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, count >> 8);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
}

static lib_u8 nxvm_hardware_test_chips_pit825x_waveform_read(nxvm_hardware_chips_pit825x_device *pit, lib_u8 counter)
{
    lib_u8 value = 0u;
    lib_test_assert(nxvm_hardware_chips_pit825x_read_counter(pit, counter, &value) == LIB_STATUS_OK);
    return value;
}

static lib_i32 nxvm_hardware_test_chips_pit825x_waveform_expect(lib_u8 actual,
    lib_u8 expected)
{
    return actual == expected ? 0 : 1;
}

static lib_i32 nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(const nxvm_hardware_chips_pit825x_device *pit,
    lib_u64 expected)
{
    lib_u64 actual = 0u;

    return nxvm_hardware_chips_pit825x_ticks_until_output(pit, 0u, &actual) !=
        LIB_STATUS_OK || actual != expected;
}

static lib_i32 nxvm_hardware_test_chips_pit825x_waveform_deadline_cases(nxvm_hardware_chips_pit825x_device *pit)
{
    lib_i32 failed = 0;

    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 2u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    failed |= nxvm_hardware_chips_pit825x_ticks_until_output(pit, 0u, &(lib_u64) {0u}) !=
        LIB_STATUS_INVALID_STATE;

    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x32u, 3u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);

    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 2u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);

    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 4u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 2u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);

    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x38u, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);

    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x3au, 3u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_pit825x_waveform_terminal_cases(nxvm_hardware_chips_pit825x_device *pit)
{
    static const lib_u8 modes[] = {0u, 1u, 4u, 5u};
    nxvm_hardware_test_chips_pit825x_waveform_probe probe;
    lib_uptr row;
    lib_i32 failed = 0;
    lib_memory_set(&probe, 0u, sizeof(probe));
    nxvm_hardware_chips_pit825x_set_output(pit, 0u, nxvm_hardware_test_chips_pit825x_waveform_output, &probe);
    for (row = 0u; row < 8u; ++row) {
        lib_u8 mode = modes[row / 2u];
        lib_bool bcd = (row & 1u) != 0u;
        lib_bool triggered = mode == 1u || mode == 5u;
        lib_u16 count;
        lib_u64 ticks = 0u;
        nxvm_hardware_chips_pit825x_reset(pit);
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, triggered ? LIB_FALSE : LIB_TRUE);
        nxvm_hardware_test_chips_pit825x_waveform_write(pit, (lib_u8)(0x30u | mode << 1u | bcd), 2u);
        if (triggered) {
            nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
            nxvm_hardware_chips_pit825x_advance(pit, 1u);
        }
        nxvm_hardware_chips_pit825x_advance(pit, 3u);
        nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0u);
        count = nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u);
        count |= (lib_u16)nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) << 8u;
        failed |= count != (bcd ? 0x9999u : 0xffffu);
        failed |= !nxvm_hardware_chips_pit825x_get_output(pit, 0u);
        failed |= nxvm_hardware_chips_pit825x_ticks_until_output(pit, 0u, &ticks) != LIB_STATUS_INVALID_STATE;
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        nxvm_hardware_chips_pit825x_advance(pit, 1u);
        nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0u);
        count = nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u);
        count |= (lib_u16)nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) << 8u;
        failed |= count != (triggered ? (bcd ? 0x9998u : 0xfffeu) :
            (bcd ? 0x9999u : 0xffffu));
        if (!triggered) nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
        lib_memory_set(&probe, 0u, sizeof(probe));
        nxvm_hardware_chips_pit825x_advance(pit, bcd ? 10000u : 65536u);
        nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0u);
        lib_u16 wrapped = nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u);
        wrapped |= (lib_u16)nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) << 8u;
        failed |= wrapped != count;
        failed |= !nxvm_hardware_chips_pit825x_get_output(pit, 0u) || probe.count != 0u;
    }
    for (row = 0u; row < 2u; ++row) {
        nxvm_hardware_chips_pit825x_reset(pit);
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, row == 1u ? LIB_FALSE : LIB_TRUE);
        nxvm_hardware_test_chips_pit825x_waveform_write(pit, row == 1u ? 0x3au : 0x38u, 2u);
        if (row == 1u) {
            nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
            nxvm_hardware_chips_pit825x_advance(pit, 1u);
        }
        nxvm_hardware_chips_pit825x_advance(pit, 2u);
        failed |= nxvm_hardware_chips_pit825x_get_output(pit, 0u);
        lib_memory_set(&probe, 0u, sizeof(probe));
        nxvm_hardware_chips_pit825x_write_register(pit, 0u, 3u);
        nxvm_hardware_chips_pit825x_write_register(pit, 0u, 0u);
        if (row == 1u) {
            nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
            nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
        }
        nxvm_hardware_chips_pit825x_advance(pit, 1u);
        failed |= !nxvm_hardware_chips_pit825x_get_output(pit, 0u);
        failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
        failed |= probe.count != 1u || probe.level[0] != LIB_TRUE;
    }
    nxvm_hardware_chips_pit825x_set_output(pit, 0u, LIB_NULL, LIB_NULL);
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_pit825x_waveform_mode3_count_cases(nxvm_hardware_chips_pit825x_device *pit,
    nxvm_hardware_chips_pit825x_personality personality)
{
    static const lib_u8 count_8253[] = {5u, 4u, 2u, 5u, 2u, 5u};
    static const lib_u8 count_8254[] = {4u, 2u, 0u, 4u, 2u, 4u};
    static const lib_u8 deadlines[] = {3u, 2u, 1u, 2u, 1u, 3u};
    const lib_u8 *counts = personality == NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ?
        count_8253 : count_8254;
    lib_u8 bcd;
    lib_u32 index;
    lib_i32 failed = 0;

    for (bcd = 0u; bcd < 2u; ++bcd) {
        nxvm_hardware_chips_pit825x_reset(pit);
        nxvm_hardware_test_chips_pit825x_waveform_write(pit, (lib_u8)(0x36u | bcd), 5u);
        for (index = 0u; index < sizeof(count_8253); ++index) {
            nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0u);
            failed |= nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) != counts[index];
            failed |= nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;
            failed |= nxvm_hardware_chips_pit825x_get_output(pit, 0u) !=
                (index < 3u || index == 5u);
            failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, deadlines[index]);
            nxvm_hardware_chips_pit825x_advance(pit, 1u);
        }
    }
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_pit825x_waveform_mode2_count_cases(nxvm_hardware_chips_pit825x_device *pit,
    nxvm_hardware_chips_pit825x_personality personality)
{
    static const lib_u8 count_8253[] = {3u, 2u, 1u, 0u, 2u, 1u, 0u};
    static const lib_u8 count_8254[] = {3u, 2u, 1u, 3u, 2u, 1u, 3u};
    lib_bool is_8253 = personality == NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253;
    const lib_u8 *counts = is_8253 ? count_8253 : count_8254;
    lib_u8 bcd;
    lib_i32 failed = 0;

    for (bcd = 0u; bcd < 2u; ++bcd) {
        lib_uptr index;
        nxvm_hardware_chips_pit825x_reset(pit);
        nxvm_hardware_test_chips_pit825x_waveform_write(pit, (lib_u8)(0x34u | bcd), 3u);
        for (index = 0u; index < sizeof(count_8253); ++index) {
            lib_u16 count;
            lib_bool low = counts[index] == (is_8253 ? 0u : 1u);
            lib_u64 deadline = low ? 1u : counts[index] - (is_8253 ? 0u : 1u);
            nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0u);
            count = nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u);
            count |= (lib_u16)nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) << 8u;
            failed |= count != counts[index] ||
                nxvm_hardware_chips_pit825x_get_output(pit, 0u) != !low;
            failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, deadline);
            nxvm_hardware_chips_pit825x_advance(pit, 1u);
        }
    }
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_pit825x_waveform_output_cases(nxvm_hardware_chips_pit825x_device *pit,
    nxvm_hardware_chips_pit825x_personality personality)
{
    nxvm_hardware_test_chips_pit825x_waveform_probe probe = {0};
    lib_u8 mode;
    lib_i32 failed = 0;

    nxvm_hardware_chips_pit825x_set_output(pit, 0u, nxvm_hardware_test_chips_pit825x_waveform_output, &probe);
    for (mode = 1u; mode < 6u; ++mode) {
        nxvm_hardware_chips_pit825x_reset(pit);
        lib_memory_set(&probe, 0u, sizeof(probe));
        nxvm_hardware_chips_pit825x_write_register(pit, 3u, (lib_u8)(0x30u | mode << 1u));
        failed |= probe.count != 1u || probe.level[0] != LIB_TRUE;
        nxvm_hardware_chips_pit825x_write_register(pit, 3u, (lib_u8)(0x30u | mode << 1u));
        failed |= probe.count != 1u;
        nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0x30u);
        failed |= probe.count != 2u || probe.level[1] != LIB_FALSE;
    }
    for (mode = 2u; mode <= 3u; ++mode) {
        nxvm_hardware_chips_pit825x_reset(pit);
        nxvm_hardware_test_chips_pit825x_waveform_write(pit, (lib_u8)(0x30u | mode << 1u), 4u);
        nxvm_hardware_chips_pit825x_advance(pit, mode == 2u ?
            (personality == NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ? 4u : 3u) : 2u);
        failed |= nxvm_hardware_chips_pit825x_get_output(pit, 0u);
        lib_memory_set(&probe, 0u, sizeof(probe));
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        failed |= !nxvm_hardware_chips_pit825x_get_output(pit, 0u) ||
            probe.count != 1u || probe.level[0] != LIB_TRUE;
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        nxvm_hardware_chips_pit825x_advance(pit, 3u);
        failed |= probe.count != 1u;
    }
    nxvm_hardware_chips_pit825x_set_output(pit, 0u, LIB_NULL, LIB_NULL);
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_pit825x_waveform_pending_cases(nxvm_hardware_chips_pit825x_device *pit,
    nxvm_hardware_chips_pit825x_personality personality)
{
    static const lib_u8 controls[] = {0x32u, 0x3au};
    lib_uptr index;
    lib_i32 failed = 0;
    lib_u64 ticks = 0u;

    for (index = 0u; index < sizeof(controls) / sizeof(controls[0]); ++index) {
        nxvm_hardware_chips_pit825x_reset(pit);
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        nxvm_hardware_chips_pit825x_write_register(pit, 3u, controls[index]);
        nxvm_hardware_chips_pit825x_write_register(pit, 0u, 4u);
        nxvm_hardware_chips_pit825x_write_register(pit, 0u, 0u);
        failed |= nxvm_hardware_chips_pit825x_ticks_until_output(pit, 0u, &ticks) !=
            LIB_STATUS_INVALID_STATE;
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
        nxvm_hardware_chips_pit825x_advance(pit, 1u);
        failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 4u);
        failed |= nxvm_hardware_chips_pit825x_get_output(pit, 0u) != (index != 0u);
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
        nxvm_hardware_chips_pit825x_advance(pit, 1u);
        failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
        nxvm_hardware_chips_pit825x_write_register(pit, 0u, 6u);
        nxvm_hardware_chips_pit825x_write_register(pit, 0u, 0u);
        failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 3u);
        nxvm_hardware_chips_pit825x_advance(pit, 3u);
        failed |= nxvm_hardware_chips_pit825x_get_output(pit, 0u) != (index == 0u);
        if (index != 0u) {
            failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);
            nxvm_hardware_chips_pit825x_advance(pit, 1u);
        }
        failed |= nxvm_hardware_chips_pit825x_ticks_until_output(pit, 0u, &ticks) !=
            LIB_STATUS_INVALID_STATE;
        nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
        nxvm_hardware_chips_pit825x_advance(pit, 1u);
        failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 6u);
    }

    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 6u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 8u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit,
        personality == NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ? 6u : 5u);
    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 8u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 6u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 4u);
    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x38u, 2u);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_chips_pit825x_get_output(pit, 0u) != LIB_FALSE;
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect_deadline(pit, 1u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_chips_pit825x_get_output(pit, 0u) != LIB_TRUE;
    nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;
    failed |= nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;
    return failed;
}

lib_i32 main(void)
{
    nxvm_hardware_chips_pit825x_device *pit = LIB_NULL;
    nxvm_hardware_test_chips_pit825x_waveform_probe probe;
    lib_i32 failed = 0;

    lib_memory_set(&probe, 0, sizeof(probe));
    if (nxvm_hardware_chips_pit825x_create(NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254, &pit) != LIB_STATUS_OK) return 1;
    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_chips_pit825x_set_output(pit, 0u, nxvm_hardware_test_chips_pit825x_waveform_output,
        &probe);

    /* The output consumer observes OUT; it is not the counter's GATE source. */
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_chips_pit825x_set_output(pit, 0u, nxvm_hardware_test_chips_pit825x_waveform_output,
        &probe);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 3u);
    nxvm_hardware_chips_pit825x_advance(pit, 4u);
    failed |= nxvm_hardware_chips_pit825x_get_output(pit, 0u) != LIB_FALSE;
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);

    /* Mode 0: a low GATE pauses the terminal-count transition. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 3u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 4u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 3u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    nxvm_hardware_chips_pit825x_advance(pit, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    nxvm_hardware_chips_pit825x_advance(pit, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* An LSB-only mode-0 count is complete at its single write, so a rewrite
     * must also restart OUT low before its new terminal transition. */
    nxvm_hardware_chips_pit825x_reset(pit);
    nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0x10u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    nxvm_hardware_chips_pit825x_advance(pit, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Mode 1 only starts on a rising GATE and supports retrigger. */
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x32u, 3u);
    nxvm_hardware_chips_pit825x_advance(pit, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);

    /* Mode 2 rewrites take effect at the current period boundary. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 3u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Mode 2 produces one low tick, then reloads high. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 3u);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(probe.last_level, LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(probe.last_level, LIB_FALSE);

    /* Encodings 6 and 7 are the documented aliases of modes 2 and 3. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x3cu, 2u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x3eu, 4u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);

    /* Mode 3 has ceil(N/2) high ticks and floor(N/2) low ticks. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 5u);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Odd mode 3 starts CE at N-1 and decrements it by two. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 5u);
    nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0x0000u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 4u;
    failed |= nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    nxvm_hardware_chips_pit825x_write_register(pit, 3u, 0x0000u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 2u;
    failed |= nxvm_hardware_test_chips_pit825x_waveform_read(pit, 0u) != 0u;

    /* Mode 3 rewrites take effect only at the current half-cycle boundary. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 4u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 2u);
    nxvm_hardware_chips_pit825x_write_register(pit, 0u, 0u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Modes 4 and 5 retain a single low strobe. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x38u, 3u);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Modes 2/3 sample a rising GATE and reload on its next CLK. */
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x34u, 3u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 4u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 2u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);

    /* The mode-3 count-one edge case stays high without counter underflow. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x36u, 1u);
    nxvm_hardware_chips_pit825x_advance(pit, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_FALSE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x3au, 2u);
    nxvm_hardware_chips_pit825x_set_gate(pit, 0u, LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(pit, 3u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Zero loads are 65536 binary ticks and 10000 packed-BCD ticks. */
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x30u, 0u);
    nxvm_hardware_chips_pit825x_advance(pit, 65535u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);
    nxvm_hardware_test_chips_pit825x_waveform_write(pit, 0x31u, 0u);
    nxvm_hardware_chips_pit825x_advance(pit, 9999u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(pit, 1u);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_expect(
        nxvm_hardware_chips_pit825x_get_output(pit, 0u), LIB_TRUE);

    /* Mode 2 contributes an OUT low/high pair to its output consumer. */
    failed |= probe.count < 2u;
    failed |= nxvm_hardware_test_chips_pit825x_waveform_deadline_cases(pit);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_pending_cases(pit, NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_terminal_cases(pit);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_output_cases(pit, NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_mode2_count_cases(pit, NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_mode3_count_cases(pit, NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254);
    nxvm_hardware_chips_pit825x_destroy(pit);
    if (nxvm_hardware_chips_pit825x_create(NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253, &pit) != LIB_STATUS_OK) return 1;
    failed |= nxvm_hardware_test_chips_pit825x_waveform_pending_cases(pit, NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_terminal_cases(pit);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_output_cases(pit, NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_mode2_count_cases(pit, NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
    failed |= nxvm_hardware_test_chips_pit825x_waveform_mode3_count_cases(pit, NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
    nxvm_hardware_chips_pit825x_destroy(pit);
    if (failed) return 1;
    return 0;
}
