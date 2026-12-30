/* Original READY and seek-cause regressions, now owned by the chip. */
#include "lib/types/memory_interface.h"
#include "fixture.h"
#include "ibmpc-hardware/chips/fdc8272/fdc.h"
#include "lib/types/file_interface.h"

static lib_bool ibmpc_hardware_test_chips_fdc8272_seek_command(ibmpc_hardware_test_chips_fdc8272_fixture *state, const lib_u8 *bytes, lib_size count)
{
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, bytes, count);
    return ibmpc_hardware_test_chips_fdc8272_fixture_finish_seeks(state);
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_ready_edges(ibmpc_hardware_test_chips_fdc8272_fixture *state)
{
    ibmpc_hardware_chips_fdc8272_device *fdc = state->chip;
    const lib_u8 saved_ready = state->ready_mask;
    const lib_bool saved_present = state->present;
    lib_u8 result[7];
    lib_i32 failed = 0;

    state->ready_mask = 0x0fu;
    ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
    state->now = fdc->data.reset_due_tick;
    ibmpc_hardware_chips_fdc8272_advance_at(fdc, state->now);
    for (lib_u8 drive = 0u; drive < 4u; ++drive) {
        failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x08u}, 1u);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u);
    }
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
    state->present = LIB_FALSE;
    ibmpc_hardware_chips_fdc8272_poll_ready(fdc);
    failed |= state->irq;
    state->present = LIB_TRUE;
    ibmpc_hardware_chips_fdc8272_poll_ready(fdc);
    failed |= state->irq;

    /* Inject electrical transitions independently from media in this fixture.
     * Production's selected IBM boards keep READY tied high. */
    state->ready_mask = 0x0eu;
    ibmpc_hardware_chips_fdc8272_refresh(fdc);
    failed |= state->irq;
    ibmpc_hardware_chips_fdc8272_poll_ready(fdc);
    failed |= !state->irq;
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
        result[0] != 0xc8u || state->irq;
    state->ready_mask = 0x0fu;
    ibmpc_hardware_chips_fdc8272_poll_ready(fdc);
    failed |= !state->irq;
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
        result[0] != 0xc0u || state->irq;
    /* All four causes survive unrelated ST3 reads and retain their own PCN. */
    state->ready_mask = 0u;
    ibmpc_hardware_chips_fdc8272_poll_ready(fdc);
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x4au, 0u}, 2u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 7u) ||
        result[0] != 0x48u || !state->irq;
    for (lib_u8 drive = 0u; drive < 4u; ++drive) {
        fdc->data.pcn[drive] = drive + 3u;
        failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x04u, drive}, 2u);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 1u) ||
            !state->irq;
        failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x08u}, 1u);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
            result[0] != (0xc8u | drive) || result[1] != drive + 3u ||
            !!state->irq != (drive != 3u);
    }
    /* SEEK completion must not overwrite already observed READY changes. */
    state->ready_mask = 0x0fu;
    ibmpc_hardware_chips_fdc8272_poll_ready(fdc);
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x0fu, 0u, 3u}, 3u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
        result[0] != 0x20u || result[1] != 3u || !state->irq;
    for (lib_u8 drive = 0u; drive < 4u; ++drive) {
        failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x08u}, 1u);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
            result[0] != (0xc0u | drive) || result[1] != drive + 3u;
    }
    failed |= state->irq;
    state->ready_mask = saved_ready;
    state->present = saved_present;
    ibmpc_hardware_chips_fdc8272_reset(fdc);
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC READY edge/medium independence failed\n");
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_seek_ownership(ibmpc_hardware_test_chips_fdc8272_fixture *state)
{
    ibmpc_hardware_chips_fdc8272_device *fdc = state->chip;
    lib_u8 result[2];
    lib_i32 failed = 0;

    /* Use absent mechanics to distinguish SEEK from RECALIBRATE under the
       existing model. READY/Track0 qualification is a separate cutover gate. */
    state->track_zero_missing = LIB_TRUE;
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        for (lib_u8 recalibrate = 0u; recalibrate < 2u; ++recalibrate) {
            ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
            failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
            failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x0fu, drive, 4u}, 3u);
            failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x08u}, 1u);
            failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u);
            if (recalibrate) {
                ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x07u, drive}, 2u);
            } else {
                ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, drive, 6u}, 3u);
            }
            ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x04u, drive}, 2u);
            failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 1u);
            failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_finish_seeks(state);
            ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x08u}, 1u);
            failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
                result[0] != ((recalibrate ? 0x70u : 0x20u) | drive) ||
                result[1] != (recalibrate ? 0u : 6u);
        }
    }
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC seek identity changed by intervening command\n");

    /* Mixed commands finish at their own deadlines: absent-mechanism
       recalibration requires 77 pulses, not SEEK's four PCN steps. */
    ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x0fu, drive, 4u}, 3u);
        failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x08u}, 1u);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u);
    }
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        const lib_u8 command[] = {(drive & 1u) ? 0x07u : 0x0fu, drive, 8u};
        ibmpc_hardware_test_chips_fdc8272_fixture_command(state, command, (drive & 1u) ? 2u : 3u);
    }
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_finish_seeks(state);
    for (lib_u8 index = 0u; index < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++index) {
        const lib_u8 drive = (const lib_u8[]){0u, 2u, 1u, 3u}[index];
        ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x08u}, 1u);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
            result[0] != (((drive & 1u) ? 0x70u : 0x20u) | drive) ||
            result[1] != ((drive & 1u) ? 0u : 8u);
    }

    /* A second command cannot replace the same unit's active operation. */
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        lib_u64 due;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
        failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, drive, 3u}, 3u);
        due = fdc->data.seek_due_tick[drive];
        ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, drive, 7u}, 3u);
        if (fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_RESULT ||
            fdc->data.seek_due_tick[drive] != due ||
            fdc->data.seek_target[drive] != 3u ||
            !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 1u) ||
            result[0] != 0x80u || state->irq) {
            lib_c_fprintf(lib_c_stderr, "FDC duplicate unit seek replaced active request\n");
            failed = 1;
        }
    }

    /* Fill the four legal outstanding slots. On the old implementation the
       fifth request is inspected before its deadline, never executing the
       out-of-bounds append as part of the negative control. */
    ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x03u, 0xdfu, 0x02u}, 3u);
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, drive, 1u}, 3u);
    }
    state->now = fdc->data.seek_due_tick[3u];
    ibmpc_hardware_chips_fdc8272_advance_at(fdc, state->now);
    failed |= fdc->data.seek_result_count != IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT;
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, 0u, 2u}, 3u);
    if (fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_RESULT ||
        (fdc->data.seek_pending_mask & (1u << 0u)) ||
        !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 1u) || result[0] != 0x80u) {
        lib_c_fprintf(lib_c_stderr, "FDC accepted fifth undrained seek completion\n");
        failed = 1;
    } else {
        static const lib_u8 blocked[][2] = {
            {0x03u, 3u}, {0x04u, 2u}, {0x07u, 2u}, {0x0fu, 3u},
            {0x0au, 2u}, {0x05u, 9u}, {0x06u, 9u}, {0x09u, 9u},
            {0x0cu, 9u}, {0x11u, 9u}, {0x19u, 9u}, {0x1du, 9u},
            {0x0du, 6u}, {0x02u, 9u}, {0x00u, 1u}
        };
        for (lib_size index = 0u; index < sizeof(blocked) / sizeof(blocked[0]); ++index) {
            lib_u8 command[9] = {0};
            command[0] = blocked[index][0];
            ibmpc_hardware_test_chips_fdc8272_fixture_command(state, command, blocked[index][1]);
            failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 1u) ||
                result[0] != 0x80u ||
                fdc->data.seek_result_count != IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT;
        }
        for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
            ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x08u}, 1u);
            failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
                result[0] != (0x20u | drive) || result[1] != 1u;
        }
        failed |= fdc->data.seek_result_count != 0u;
    }
    ibmpc_hardware_chips_fdc8272_reset(fdc);
    failed |= fdc->data.seek_result_count != 0u || state->irq;
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive)
        failed |= (fdc->data.seek_pending_mask & (1u << drive));
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_specify_reset(ibmpc_hardware_test_chips_fdc8272_fixture *state)
{
    ibmpc_hardware_chips_fdc8272_device *fdc = state->chip;
    lib_i32 failed = 0;

    ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x03u, 0xdfu, 0x03u}, 3u);
    /* Reset retains the complete last Specify command, including ND. */
    failed |= fdc->data.srt != 0x0du || fdc->data.hut != 0x0fu ||
        fdc->data.hlt != 0x01u || !fdc->data.flagNDMA;
    ibmpc_hardware_chips_fdc8272_set_reset(fdc, LIB_FALSE);
    failed |= fdc->data.srt != 0x0du || fdc->data.hut != 0x0fu ||
        fdc->data.hlt != 0x01u || !fdc->data.flagNDMA;
    ibmpc_hardware_chips_fdc8272_set_reset(fdc, LIB_TRUE);
    state->now = fdc->data.reset_due_tick;
    ibmpc_hardware_chips_fdc8272_advance_at(fdc, state->now);
    failed |= fdc->data.srt != 0x0du || fdc->data.hut != 0x0fu ||
        fdc->data.hlt != 0x01u || !fdc->data.flagNDMA;
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC SPECIFY reset retention failed\n");
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_seek_cadence(void)
{
    ibmpc_hardware_test_chips_fdc8272_fixture local = {.present = LIB_TRUE, .ready_mask = 0x0fu};
    ibmpc_hardware_test_chips_fdc8272_fixture *state = &local;
    const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 0u, .step_numerator = 8000u, .step_denominator = 1u, .fm_byte_ticks = 248u, .mfm_byte_ticks = 120u};
    lib_u8 result[2];
    lib_i32 failed = 0;
    if (ibmpc_hardware_test_chips_fdc8272_fixture_create(state, &timing) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_chips_fdc8272_device *fdc = state->chip;

    /* A fresh local axis avoids the old mixed fixture's backward time jump.
     * Only reset latency is zero here; each step retains the 24000-tick oracle. */
    ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
    state->now = 0u;
    state->track_zero_missing = LIB_FALSE;
    lib_memory_set(state->cylinder, 0, sizeof(state->cylinder));
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x03u, 0xdfu, 0x03u}, 3u);
    state->now = 99u;
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, 0u, 3u}, 3u);
    failed |= !(fdc->data.seek_pending_mask & (1u << 0u)) || fdc->data.pcn[0u] != 0u ||
        state->irq || fdc->data.seek_due_tick[0u] != 24100u;
    state->now = 72099u;
    ibmpc_hardware_chips_fdc8272_advance_at(fdc, state->now);
    failed |= !(fdc->data.seek_pending_mask & (1u << 0u)) || state->irq || fdc->data.pcn[0u] != 2u;
    state->now = 72100u;
    ibmpc_hardware_chips_fdc8272_advance_at(fdc, state->now);
    failed |= fdc->data.pcn[0u] != 3u || !state->irq;
    /* Drain without advancing time; the second pair begins at 72101/72102. */
    ibmpc_hardware_chips_fdc8272_write_data(fdc, 0x08u);
    ibmpc_hardware_chips_fdc8272_advance_at(fdc, state->now);
    ibmpc_hardware_chips_fdc8272_read_data(fdc, &result[0]);
    ibmpc_hardware_chips_fdc8272_read_data(fdc, &result[1]);
    failed |= result[0] != 0x20u || result[1] != 3u || state->irq;

    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, 0u, 7u}, 3u);
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, 1u, 1u}, 3u);
    failed |= !(fdc->data.seek_pending_mask & (1u << 0u)) || !(fdc->data.seek_pending_mask & (1u << 1u)) ||
        (ibmpc_hardware_chips_fdc8272_read_status(fdc) & 3u) != 3u;
    state->now = 96102u;
    ibmpc_hardware_chips_fdc8272_advance_at(fdc, state->now);
    failed |= (fdc->data.seek_pending_mask & (1u << 1u)) || !(fdc->data.seek_pending_mask & (1u << 0u)) || !state->irq;
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
        (result[0] & 3u) != 1u || result[1] != 1u;
    state->now = 168101u;
    ibmpc_hardware_chips_fdc8272_advance_at(fdc, state->now);
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
        (result[0] & 3u) != 0u || result[1] != 7u;
    /* Each drive owns its own MSR bit, including drives 2 and 3. */
    ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x0fu, drive, 20u}, 3u);
        failed |= (ibmpc_hardware_chips_fdc8272_read_status(fdc) & 0x0fu) != (lib_u8)((1u << (drive + 1u)) - 1u);
    }
    ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
    failed |= (ibmpc_hardware_chips_fdc8272_read_status(fdc) & 0x0fu) != 0u;
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC step cadence/parallel seek failed\n");
    ibmpc_hardware_chips_fdc8272_destroy(fdc);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_recalibrate_pulses(ibmpc_hardware_test_chips_fdc8272_fixture *state)
{
    static const struct { lib_u16 cylinder, pulses, remaining; lib_u8 st0; } cases[] = {
        {39u, 39u, 0u, 0x20u}, {79u, 77u, 2u, 0x70u}, {2u, 2u, 0u, 0x20u}
    };
    lib_u8 result[2];
    lib_i32 failed = 0;

    state->track_zero_missing = LIB_FALSE;
    state->ready_mask = 0x0fu;
    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
        state->cylinder[0] = cases[index].cylinder;
        state->step_count[0] = 0u;
        failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x07u, 0u}, 2u);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x08u}, 1u);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) ||
            result[0] != cases[index].st0 || result[1] != 0u ||
            state->step_count[0] != cases[index].pulses ||
            state->cylinder[0] != cases[index].remaining;
    }
    state->ready_mask = 0x0eu;
    ibmpc_hardware_test_chips_fdc8272_fixture_arm(state);
    state->step_count[0] = 0u;
    failed |= !ibmpc_hardware_test_chips_fdc8272_seek_command(state, (const lib_u8[]){0x0fu, 0u, 9u}, 3u);
    ibmpc_hardware_test_chips_fdc8272_fixture_command(state, (const lib_u8[]){0x08u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(state, result, 2u) || result[0] != 0x68u ||
        state->step_count[0] != 0u;
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC recalibration pulse count failed\n");
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_ndma_byte_interrupts(void)
{
    static const lib_u8 commands[] = {0x46u, 0x45u, 0x51u, 0x4du};
    lib_i32 failed = 0;

    for (lib_size row = 0u; row < sizeof(commands); ++row) {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 0u, .step_numerator = 1u, .step_denominator = 1u, .fm_byte_ticks = 31u, .mfm_byte_ticks = 15u};
        lib_u8 byte = 0xa5u;
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){3u, 0xdfu, 3u}, 3u);
        if (commands[row] == 0x4du)
            ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){0x4du, 0u, 2u, 1u, 0x1bu, 0u}, 6u);
        else
            ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){commands[row], 0u, 0u, 0u,
                1u, 2u, 1u, 0x1bu, 1u}, 9u);
        failed |= !state.irq || state.drq ||
            (ibmpc_hardware_chips_fdc8272_read_status(state.chip) & 0x80u) == 0u;
        if (commands[row] == 0x46u) ibmpc_hardware_chips_fdc8272_read_data(state.chip, &byte);
        else ibmpc_hardware_chips_fdc8272_write_data(state.chip, 0u);
        failed |= state.irq || state.drq ||
            ibmpc_hardware_chips_fdc8272_read_status(state.chip) !=
                (commands[row] == 0x46u ? 0x70u : 0x30u);
        /* An early data access cannot acknowledge or consume the next byte. */
        const lib_u16 offset = state.chip->data.byte_offset;
        if (commands[row] == 0x46u) ibmpc_hardware_chips_fdc8272_read_data(state.chip, &byte);
        else ibmpc_hardware_chips_fdc8272_write_data(state.chip, 0u);
        failed |= state.chip->data.byte_offset != offset || state.irq;
        state.now = state.chip->data.next_ndma_byte_tick - 1u;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        failed |= state.irq;
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= !state.irq || state.drq ||
            (ibmpc_hardware_chips_fdc8272_read_status(state.chip) & 0x80u) == 0u;
        ibmpc_hardware_chips_fdc8272_reset(state.chip);
        failed |= state.irq || state.drq;
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
        if (failed) {
            lib_c_fprintf(lib_c_stderr, "FDC NDMA byte interrupt command=%02x\n", commands[row]);
            return 1;
        }
    }
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_deadline_boundaries(void)
{
    lib_i32 failed = 0;
    for (lib_u8 row = 0u; row < 4u; ++row) {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 5u, .step_numerator = 5u, .step_denominator = 1u, .fm_byte_ticks = 5u, .mfm_byte_ticks = 5u};
        lib_u64 due = 0u;
        lib_u8 byte = 0u;
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, 10u);
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, 9u);
        failed |= state.chip->data.elapsed_ticks != 10u;
        if (row == 0u) {
            ibmpc_hardware_chips_fdc8272_set_reset(state.chip, LIB_FALSE);
            ibmpc_hardware_chips_fdc8272_advance_at(state.chip, LIB_UINT64_MAX - 2u);
            ibmpc_hardware_chips_fdc8272_set_reset(state.chip, LIB_TRUE);
        } else {
            /* Drain reset completion before isolating seek or byte cadence. */
            for (lib_u8 drive = 0u; drive < 4u; ++drive) {
                ibmpc_hardware_chips_fdc8272_write_data(state.chip, 8u);
                ibmpc_hardware_chips_fdc8272_advance_at(state.chip, 10u);
                ibmpc_hardware_chips_fdc8272_read_data(state.chip, &byte);
                ibmpc_hardware_chips_fdc8272_read_data(state.chip, &byte);
            }
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, 3u);
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, 0xf0u);
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, row == 3u ? 1u : 0u);
            ibmpc_hardware_chips_fdc8272_advance_at(state.chip, 10u);
            ibmpc_hardware_chips_fdc8272_advance_at(state.chip, LIB_UINT64_MAX - 2u);
            const lib_u8 seek[] = {0x0fu, 0u, 2u};
            const lib_u8 read[] = {0x46u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u};
            for (lib_size i = 0u; i < (row == 1u ? sizeof(seek) : sizeof(read)); ++i)
                ibmpc_hardware_chips_fdc8272_write_data(state.chip, row == 1u ? seek[i] : read[i]);
            ibmpc_hardware_chips_fdc8272_advance_at(state.chip, LIB_UINT64_MAX - 2u);
            if (row == 2u) ibmpc_hardware_chips_fdc8272_dma_read(state.chip, &byte);
            if (row == 3u) ibmpc_hardware_chips_fdc8272_read_data(state.chip, &byte);
        }
        failed |= ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_OK ||
            due != LIB_UINT64_MAX;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, LIB_UINT64_MAX - 1u);
        failed |= row == 0u ? state.irq :
            (row == 1u ? state.step_count[0] != 0u : (row == 2u ? state.drq : state.irq));
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, LIB_UINT64_MAX);
        failed |= row == 1u ? state.step_count[0] != 2u :
            (row == 2u ? !state.drq : !state.irq);
        failed |= ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_INVALID_STATE;
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    }
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC deadline boundary failed\n");
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_head_timers(void)
{
    lib_i32 failed = 0;
    for (lib_u8 ndma = 0u; ndma < 2u; ++ndma) {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 0u, .step_numerator = 3u, .step_denominator = 2u, .fm_byte_ticks = 0u, .mfm_byte_ticks = 0u};
        const lib_u8 command[] = {0x46u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u};
        lib_u8 result[7], byte = 0u;
        lib_u64 due, origin;
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){3u, 0xd2u, (lib_u8)(6u | ndma)}, 3u);
        origin = ++state.now;
        for (lib_size i = 0u; i < sizeof(command); ++i)
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, command[i]);
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD ||
            state.drq || state.irq || state.read_count != 0u ||
            ibmpc_hardware_chips_fdc8272_read_status(state.chip) != 0x10u ||
            ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_OK || due != origin + 9u;
        state.now = due - 1u;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        failed |= state.drq || state.irq || state.read_count != 0u;
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ ||
            (ndma ? !state.irq || state.drq : !state.drq || state.irq);
        if (ndma) ibmpc_hardware_chips_fdc8272_read_data(state.chip, &byte);
        else ibmpc_hardware_chips_fdc8272_dma_read(state.chip, &byte);
        ibmpc_hardware_chips_fdc8272_terminal_count(state.chip);
        due = state.now + 48u;
        failed |= state.chip->data.head_unload_due_tick[0] != due ||
            !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u);
        /* Another unit cannot borrow the first unit's loaded head. */
        for (lib_size i = 0u; i < sizeof(command); ++i)
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, i == 1u ? 1u : command[i]);
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD ||
            state.chip->data.selected_drive != 1u;
        state.now = state.chip->data.head_load_due_tick;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        ibmpc_hardware_chips_fdc8272_terminal_count(state.chip);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u);
        /* The selected unit stays loaded throughout HUT: no second HLT. */
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, command, sizeof(command));
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ;
        ibmpc_hardware_chips_fdc8272_terminal_count(state.chip);
        due = state.chip->data.head_unload_due_tick[0];
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u);
        state.now = due - 1u;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        failed |= (state.chip->data.head_loaded_mask & 1u) == 0u;
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= (state.chip->data.head_loaded_mask & 1u) != 0u;
        for (lib_size i = 0u; i < sizeof(command); ++i)
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, command[i]);
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD;
        ibmpc_hardware_chips_fdc8272_reset(state.chip);
        failed |= state.chip->data.head_loaded_mask != 0u ||
            state.chip->data.head_unload_mask != 0u ||
            state.chip->data.hlt != 3u || state.chip->data.hut != 2u;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        state.now = LIB_UINT64_MAX - 2u;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        for (lib_size i = 0u; i < sizeof(command); ++i)
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, command[i]);
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        failed |= ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_OK ||
            due != LIB_UINT64_MAX;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, LIB_UINT64_MAX - 1u);
        failed |= state.drq || state.irq;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, LIB_UINT64_MAX);
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ;
        ibmpc_hardware_chips_fdc8272_terminal_count(state.chip);
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, LIB_UINT64_MAX);
        failed |= state.chip->data.head_loaded_mask != 0u ||
            state.chip->data.head_unload_mask != 0u;
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    }
    {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 0u, .step_numerator = 3u, .step_denominator = 2u, .fm_byte_ticks = 0u, .mfm_byte_ticks = 0u};
        const lib_u8 command[] = {0x4au, 0u};
        lib_u8 result[7];
        lib_u64 due;
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){3u, 0xd2u, 6u}, 3u);
        for (lib_size i = 0u; i < sizeof(command); ++i)
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, command[i]);
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD ||
            state.irq || state.drq ||
            ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_OK ||
            due != state.now + 9u;
        state.now = due - 1u;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        failed |= state.irq || state.drq;
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        due = state.now + 48u;
        failed |= !state.irq || state.drq ||
            state.chip->data.head_unload_due_tick[0] != due ||
            !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) ||
            result[0] != 0u || result[1] != 0u || result[2] != 0u ||
            result[5] != 1u || result[6] != 2u;
        /* Read ID reuses a loaded head and restarts HUT at its own completion. */
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, command, sizeof(command));
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_RESULT ||
            state.chip->data.head_unload_due_tick[0] != state.now + 48u ||
            !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u);
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    }
    for (lib_u8 ndma = 0u; ndma < 2u; ++ndma) {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 0u, .step_numerator = 3u, .step_denominator = 2u, .fm_byte_ticks = 0u, .mfm_byte_ticks = 0u};
        const lib_u8 command[] = {0x4du, 0u, 2u, 1u, 0x1bu, 0xa5u};
        const lib_u8 id[] = {0u, 0u, 1u, 2u};
        lib_u8 result[7];
        lib_u64 due;
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){3u, 0xd2u, (lib_u8)(6u | ndma)}, 3u);
        for (lib_size i = 0u; i < sizeof(command); ++i)
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, command[i]);
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD ||
            state.irq || state.drq || state.bytes[0] != 0u ||
            ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_OK ||
            due != state.now + 9u;
        state.now = due - 1u;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        failed |= state.irq || state.drq;
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT ||
            (ndma ? !state.irq || state.drq : !state.drq || state.irq);
        for (lib_size i = 0u; i < sizeof(id); ++i) {
            if (ndma) ibmpc_hardware_chips_fdc8272_write_data(state.chip, id[i]);
            else ibmpc_hardware_chips_fdc8272_dma_write(state.chip, id[i]);
        }
        failed |= state.chip->data.head_unload_due_tick[0] != state.now + 48u ||
            state.bytes[0] != 0xa5u || state.bytes[511] != 0xa5u ||
            !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) ||
            result[0] != 0u || result[1] != 0u || result[2] != 0u || result[5] != 2u;
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    }
    {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 0u, .step_numerator = LIB_UINT64_MAX / 16u, .step_denominator = LIB_UINT64_MAX, .fm_byte_ticks = 0u, .mfm_byte_ticks = 0u};
        const lib_u8 command[] = {0x46u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u};
        lib_u64 due;
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){3u, 0xdfu, 0xfeu}, 3u);
        for (lib_size i = 0u; i < sizeof(command); ++i)
            ibmpc_hardware_chips_fdc8272_write_data(state.chip, command[i]);
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_OK ||
            due != state.now + 16u;
        state.now = due;
        ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
        ibmpc_hardware_chips_fdc8272_terminal_count(state.chip);
        failed |= state.chip->data.head_unload_due_tick[0] != state.now + 15u;
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    }
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC head load/unload timing failed\n");
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_fdc8272_service_deadlines(void)
{
    static const lib_u8 commands[] = {6u, 12u, 5u, 9u, 17u, 25u, 29u, 2u, 13u};
    const ibmpc_hardware_chips_fdc8272_timing timing = {
        .step_numerator = 1u, .step_denominator = 1u,
        .fm_byte_ticks = 32u, .mfm_byte_ticks = 16u,
        .fm_read_service_ticks = 27u, .mfm_read_service_ticks = 13u,
        .fm_write_service_ticks = 31u, .mfm_write_service_ticks = 15u
    };
    lib_i32 failed = 0;

    for (lib_size command = 0u; command < sizeof(commands); ++command) {
        const lib_bool writing = commands[command] == 5u ||
            commands[command] == 9u || commands[command] == 13u;
        const lib_bool reading = commands[command] == 6u ||
            commands[command] == 12u || commands[command] == 2u;
        for (lib_u8 mode = 0u; mode < 4u; ++mode) {
            const lib_bool ndma = (mode & 1u) != 0u;
            const lib_bool mfm = (mode & 2u) != 0u;
            const lib_u64 service = writing ? (mfm ? 15u : 31u) :
                (mfm ? 13u : 27u);
            for (lib_u8 action = 0u; action < 4u; ++action) {
                ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 15u};
                lib_u8 result[7], byte = 0xa5u;
                lib_u64 due;
                const lib_u8 opcode = commands[command] | (mfm ? 0x40u : 0u);
                if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
                state.deleted[0] = commands[command] == 12u;
                lib_memory_set(state.bytes, 0x5au, sizeof(state.bytes));
                ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
                ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){3u, 0xf0u, ndma}, 3u);
                if (commands[command] == 13u)
                    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){opcode, 0u, 2u, 1u, 0x1bu, 0u}, 6u);
                else
                    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state,
                        (const lib_u8[]){opcode, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 1u}, 9u);
                due = state.now + service;
                failed |= !state.chip->data.service_pending ||
                    ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &state.now) != LIB_STATUS_OK ||
                    state.now != due;
                state.now = due - 1u;
                ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
                /* Polling MSR is not data service and cannot renew the limit. */
                for (lib_u8 poll = 0u; poll < 4u; ++poll)
                    (void)ibmpc_hardware_chips_fdc8272_read_status(state.chip);
                failed |= state.chip->data.service_due_tick != due ||
                    !state.chip->data.service_pending;
                if (action == 1u) {
                    if (reading) {
                        if (ndma) ibmpc_hardware_chips_fdc8272_read_data(state.chip, &byte);
                        else ibmpc_hardware_chips_fdc8272_dma_read(state.chip, &byte);
                        failed |= byte != 0x5au;
                    } else {
                        if (ndma) ibmpc_hardware_chips_fdc8272_write_data(state.chip, byte);
                        else ibmpc_hardware_chips_fdc8272_dma_write(state.chip, byte);
                    }
                    failed |= state.chip->data.service_pending;
                    failed |= ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &state.now) != LIB_STATUS_OK;
                    ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
                    due = state.now + service;
                    failed |= !state.chip->data.service_pending ||
                        state.chip->data.service_due_tick != due;
                } else if (action == 2u) {
                    ibmpc_hardware_chips_fdc8272_terminal_count(state.chip);
                    failed |= state.chip->data.service_pending;
                } else if (action == 3u) {
                    ibmpc_hardware_chips_fdc8272_reset(state.chip);
                    failed |= state.chip->data.service_pending;
                }
                state.now = due;
                ibmpc_hardware_chips_fdc8272_advance_at(state.chip, state.now);
                if (action != 3u) {
                    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) ||
                        result[0] != (action == 2u ? 0u : 0x40u) ||
                        result[1] != (action == 2u ? 0u : 0x10u) ||
                        result[3] != 0u || result[4] != 0u || result[5] != 1u ||
                        state.terminals != 1u || state.drq;
                } else failed |= state.terminals != 0u || state.irq || state.drq;
                failed |= state.read_count != (action == 1u && commands[command] != 13u ? 1u : 0u);
                failed |= state.bytes[0] !=
                    (action == 1u && writing && commands[command] != 13u ? 0xa5u : 0x5au);
                for (lib_size index = 1u; index < sizeof(state.bytes); ++index)
                    failed |= state.bytes[index] != 0x5au;
                ibmpc_hardware_chips_fdc8272_destroy(state.chip);
            }
        }
    }
    if (failed) lib_c_fprintf(lib_c_stderr, "FDC byte-service deadlines failed\n");
    return failed;
}

int main(void)
{
    ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
    const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 8192u, .step_numerator = 8000u, .step_denominator = 1u, .fm_byte_ticks = 248u, .mfm_byte_ticks = 120u};
    if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
    lib_i32 failed = ibmpc_hardware_test_chips_fdc8272_ready_edges(&state);
    failed |= ibmpc_hardware_test_chips_fdc8272_seek_ownership(&state);
    failed |= ibmpc_hardware_test_chips_fdc8272_specify_reset(&state);
    failed |= ibmpc_hardware_test_chips_fdc8272_seek_cadence();
    failed |= ibmpc_hardware_test_chips_fdc8272_recalibrate_pulses(&state);
    failed |= ibmpc_hardware_test_chips_fdc8272_ndma_byte_interrupts();
    failed |= ibmpc_hardware_test_chips_fdc8272_deadline_boundaries();
    failed |= ibmpc_hardware_test_chips_fdc8272_head_timers();
    failed |= ibmpc_hardware_test_chips_fdc8272_service_deadlines();
    ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    return failed != 0;
}
