#ifndef NXVM_HARDWARE_TEST_CHIPS_FDC8272_FIXTURE_H
#define NXVM_HARDWARE_TEST_CHIPS_FDC8272_FIXTURE_H
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/fdc8272/fdc.h"

typedef struct nxvm_hardware_test_chips_fdc8272_fixture {
    nxvm_hardware_chips_fdc8272_device *chip;
    nxvm_hardware_chips_fdc8272_model model;
    lib_u64 now;
    lib_u16 cylinder[4];
    lib_u16 step_count[4];
    lib_u8 bytes[1536];
    lib_u8 head_bytes[1536];
    lib_u8 ready_mask;
    lib_bool deleted[3];
    lib_bool head_deleted[3];
    lib_bool irq, drq;
    lib_bool present, protected;
    lib_bool track_zero_missing, channel_unreadable;
    lib_u32 terminals, read_count, track_queries;
    nxvm_hardware_chips_fdc8272_record last_record;
} nxvm_hardware_test_chips_fdc8272_fixture;

static nxvm_hardware_chips_fdc8272_pins nxvm_hardware_test_chips_fdc8272_sample(void *context, lib_u8 unit)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    return (nxvm_hardware_chips_fdc8272_pins) {.ready = (state->ready_mask & (1u << unit)) != 0u,
        .track_zero = !state->track_zero_missing && state->cylinder[unit] == 0u,
        .two_sided = LIB_TRUE, .write_protected = state->protected,
        .data_available = state->present};
}

static void nxvm_hardware_test_chips_fdc8272_step(void *context, lib_u8 unit, lib_bool outward)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    ++state->step_count[unit];
    if (outward) {
        if (state->cylinder[unit] != 0u) --state->cylinder[unit];
    } else ++state->cylinder[unit];
}

static lib_bool nxvm_hardware_test_chips_fdc8272_track(void *context, lib_u8 unit, lib_bool mfm, nxvm_hardware_chips_fdc8272_track *out_track)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    (void)mfm;
    ++state->track_queries;
    *out_track = (nxvm_hardware_chips_fdc8272_track) {.cylinder = state->cylinder[unit]};
    if (!state->present) return LIB_FALSE;
    *out_track = (nxvm_hardware_chips_fdc8272_track) {state->cylinder[unit], 80u, 2u, 3u, 512u,
        !state->channel_unreadable};
    return LIB_TRUE;
}

static nxvm_hardware_chips_fdc8272_record_result nxvm_hardware_test_chips_fdc8272_read_byte(void *context, lib_u8 unit,
    const nxvm_hardware_chips_fdc8272_record *record, lib_u8 *out_byte)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    (void)unit;
    if (!state->present || record->head > 1u || record->sector == 0u || record->sector > 3u ||
        record->offset >= 512u) return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    ++state->read_count;
    state->last_record = *record;
    *out_byte = (record->head == 0u ? state->bytes : state->head_bytes)
        [(record->sector - 1u) * 512u + record->offset];
    return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_OK;
}

static nxvm_hardware_chips_fdc8272_record_result nxvm_hardware_test_chips_fdc8272_write_byte(void *context, lib_u8 unit,
    const nxvm_hardware_chips_fdc8272_record *record, lib_u8 byte)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    lib_u8 old;
    nxvm_hardware_chips_fdc8272_record_result result = nxvm_hardware_test_chips_fdc8272_read_byte(context, unit, record, &old);
    if (state->protected) return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_PROTECTED;
    if (result != NXVM_HARDWARE_CHIPS_FDC8272_RECORD_OK) return result;
    (record->head == 0u ? state->bytes : state->head_bytes)
        [(record->sector - 1u) * 512u + record->offset] = byte;
    return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_OK;
}

static nxvm_hardware_chips_fdc8272_record_result nxvm_hardware_test_chips_fdc8272_read_mark(void *context, lib_u8 unit,
    const nxvm_hardware_chips_fdc8272_record *record, lib_bool *out_deleted)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    (void)unit;
    if (record->head > 1u || record->sector == 0u || record->sector > 3u)
        return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    *out_deleted = (record->head == 0u ? state->deleted : state->head_deleted)
        [record->sector - 1u];
    return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_OK;
}

static nxvm_hardware_chips_fdc8272_record_result nxvm_hardware_test_chips_fdc8272_write_mark(void *context, lib_u8 unit,
    const nxvm_hardware_chips_fdc8272_record *record, lib_bool deleted)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    (void)unit;
    if (state->protected) return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_PROTECTED;
    if (record->head > 1u || record->sector == 0u || record->sector > 3u)
        return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT;
    (record->head == 0u ? state->deleted : state->head_deleted)
        [record->sector - 1u] = deleted;
    return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_OK;
}

static nxvm_hardware_chips_fdc8272_record_result nxvm_hardware_test_chips_fdc8272_format(void *context, lib_u8 unit,
    const nxvm_hardware_chips_fdc8272_record *record, lib_u8 fill)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    nxvm_hardware_chips_fdc8272_record_result result = nxvm_hardware_test_chips_fdc8272_write_mark(context, unit, record, LIB_FALSE);
    if (result != NXVM_HARDWARE_CHIPS_FDC8272_RECORD_OK) return result;
    lib_memory_set((record->head == 0u ? state->bytes : state->head_bytes) +
        (record->sector - 1u) * 512u, fill, 512u);
    return NXVM_HARDWARE_CHIPS_FDC8272_RECORD_OK;
}

static void nxvm_hardware_test_chips_fdc8272_irq(void *context, lib_bool asserted) { ((nxvm_hardware_test_chips_fdc8272_fixture *)context)->irq = asserted; }
static void nxvm_hardware_test_chips_fdc8272_drq(void *context, lib_bool asserted) { ((nxvm_hardware_test_chips_fdc8272_fixture *)context)->drq = asserted; }
static void nxvm_hardware_test_chips_fdc8272_terminal(void *context, const nxvm_hardware_chips_fdc8272_terminal *result)
{
    nxvm_hardware_test_chips_fdc8272_fixture *state = context;
    (void)result;
    ++state->terminals;
}

static void nxvm_hardware_test_chips_fdc8272_advance(nxvm_hardware_test_chips_fdc8272_fixture *state)
{
    nxvm_hardware_chips_fdc8272_advance_at(state->chip, ++state->now);
}

static void nxvm_hardware_test_chips_fdc8272_fixture_command(nxvm_hardware_test_chips_fdc8272_fixture *state, const lib_u8 *bytes, lib_size count)
{
    for (lib_size index = 0u; index < count; ++index) nxvm_hardware_chips_fdc8272_write_data(state->chip, bytes[index]);
    nxvm_hardware_test_chips_fdc8272_advance(state);
    /* Payload/cause callers request a settled command. Head-timer receivers
     * submit raw command bytes instead, so they can assert the waiting phase. */
    if (state->chip->data.phase == NXVM_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD) {
        state->now = state->chip->data.head_load_due_tick;
        nxvm_hardware_chips_fdc8272_advance_at(state->chip, state->now);
    }
}

static inline void nxvm_hardware_test_chips_fdc8272_fixture_arm(nxvm_hardware_test_chips_fdc8272_fixture *state)
{
    nxvm_hardware_chips_fdc8272_reset(state->chip);
    nxvm_hardware_chips_fdc8272_set_reset(state->chip, LIB_TRUE);
}

static inline lib_bool nxvm_hardware_test_chips_fdc8272_fixture_result(nxvm_hardware_test_chips_fdc8272_fixture *state, lib_u8 *result, lib_size count)
{
    nxvm_hardware_test_chips_fdc8272_advance(state);
    for (lib_size index = 0u; index < count; ++index) {
        if ((nxvm_hardware_chips_fdc8272_read_status(state->chip) & 0xc0u) != 0xc0u) return LIB_FALSE;
        nxvm_hardware_chips_fdc8272_read_data(state->chip, &result[index]);
    }
    return (nxvm_hardware_chips_fdc8272_read_status(state->chip) & 0x50u) == 0u;
}

static inline lib_bool nxvm_hardware_test_chips_fdc8272_fixture_finish_seeks(nxvm_hardware_test_chips_fdc8272_fixture *state)
{
    for (lib_u16 steps = 0u; steps < 1024u; ++steps) {
        if ((nxvm_hardware_chips_fdc8272_read_status(state->chip) & 15u) == 0u) return LIB_TRUE;
        if (nxvm_hardware_chips_fdc8272_next_due_tick(state->chip, &state->now) != LIB_STATUS_OK) return LIB_FALSE;
        nxvm_hardware_chips_fdc8272_advance_at(state->chip, state->now);
    }
    return LIB_FALSE;
}

static lib_status nxvm_hardware_test_chips_fdc8272_fixture_create(nxvm_hardware_test_chips_fdc8272_fixture *state, const nxvm_hardware_chips_fdc8272_timing *timing)
{
    const nxvm_hardware_chips_fdc8272_connection connection = {
        .sample = nxvm_hardware_test_chips_fdc8272_sample, .step = nxvm_hardware_test_chips_fdc8272_step, .track = nxvm_hardware_test_chips_fdc8272_track, .read = nxvm_hardware_test_chips_fdc8272_read_byte, .write = nxvm_hardware_test_chips_fdc8272_write_byte,
        .read_mark = nxvm_hardware_test_chips_fdc8272_read_mark, .write_mark = nxvm_hardware_test_chips_fdc8272_write_mark, .format = nxvm_hardware_test_chips_fdc8272_format,
        .irq = nxvm_hardware_test_chips_fdc8272_irq, .drq = nxvm_hardware_test_chips_fdc8272_drq, .terminal = nxvm_hardware_test_chips_fdc8272_terminal, .context = state
    };
    return nxvm_hardware_chips_fdc8272_create(state->model, &connection, timing, &state->chip);
}
#endif
