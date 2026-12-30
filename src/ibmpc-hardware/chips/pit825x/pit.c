/* Copyright 2012-2014 Neko. */

/* VPIT implements the deterministic elapsed-tick subset of Intel 8254. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/pit825x/pit.h"

/* A programmed binary count spans at most 65536 input ticks. */
#define IBMPC_HARDWARE_CHIPS_PIT825X_DEADLINE_UNKNOWN LIB_UINT32_MAX

void ibmpc_hardware_chips_pit825x_bind_deadline_marker(ibmpc_hardware_chips_pit825x_device *pit, lib_u64 *marker)
{
    if (pit != LIB_NULL) pit->deadline_marker = marker;
}

static void ibmpc_hardware_chips_pit825x_invalidate_deadline(ibmpc_hardware_chips_pit825x_device *pit)
{
    pit->output_deadline = IBMPC_HARDWARE_CHIPS_PIT825X_DEADLINE_UNKNOWN;
    if (pit->deadline_marker != LIB_NULL)
        *pit->deadline_marker = 0u;
}

static lib_u8 ibmpc_hardware_chips_pit825x_mode(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id)
{
    lib_u8 mode = IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_M(pit->data.cw[id]);
    return mode == 6u ? 2u : mode == 7u ? 3u : mode;
}

static lib_u32 ibmpc_hardware_chips_pit825x_bcd_decode(lib_u16 value)
{
    return (lib_u32)(value & 0x000fu) +
        (lib_u32)((value >> 4) & 0x000fu) * 10u +
        (lib_u32)((value >> 8) & 0x000fu) * 100u +
        (lib_u32)((value >> 12) & 0x000fu) * 1000u;
}

static lib_u16 ibmpc_hardware_chips_pit825x_bcd_encode(lib_u32 value)
{
    lib_u16 result = 0u;
    result |= (lib_u16)(value % 10u);
    value /= 10u;
    result |= (lib_u16)((value % 10u) << 4);
    value /= 10u;
    result |= (lib_u16)((value % 10u) << 8);
    value /= 10u;
    result |= (lib_u16)((value % 10u) << 12);
    return result;
}

static lib_u32 ibmpc_hardware_chips_pit825x_decode_reload(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id)
{
    if ((pit->data.cw[id] & IBMPC_HARDWARE_CHIPS_PIT825X_CW_BCD) != 0u) {
        lib_u32 result = ibmpc_hardware_chips_pit825x_bcd_decode(pit->data.init[id]);
        return result == 0u ? 10000u : result;
    }
    return pit->data.init[id] == 0u ? 65536u : pit->data.init[id];
}

static lib_u16 ibmpc_hardware_chips_pit825x_encode_count(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id, lib_u32 count)
{
    if ((pit->data.cw[id] & IBMPC_HARDWARE_CHIPS_PIT825X_CW_BCD) != 0u) {
        return count == 10000u ? 0u : ibmpc_hardware_chips_pit825x_bcd_encode(count);
    }
    return count == 65536u ? 0u : (lib_u16)count;
}

static void ibmpc_hardware_chips_pit825x_decrement_count(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    if (pit->data.remaining[id] == 0u) {
        pit->data.remaining[id] =
            (pit->data.cw[id] & IBMPC_HARDWARE_CHIPS_PIT825X_CW_BCD) != 0u ? 10000u : 65536u;
    }
    --pit->data.remaining[id];
}

static void ibmpc_hardware_chips_pit825x_set_output_level(ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id, lib_bool asserted)
{
    if (pit->data.flagOutput[id] == asserted) return;
    pit->data.flagOutput[id] = asserted;
    if (pit->connect.output[id] == LIB_NULL) return;
    /* A reentrant observation must see the current counters, and its
     * intermediate result must not survive the rest of this advance. */
    pit->output_deadline = IBMPC_HARDWARE_CHIPS_PIT825X_DEADLINE_UNKNOWN;
    pit->connect.output[id](pit->connect.output_owner[id], asserted);
    /* An observer in the output callback may have cached partial state. */
    ibmpc_hardware_chips_pit825x_invalidate_deadline(pit);
}

static lib_u32 ibmpc_hardware_chips_pit825x_mode3_high_length(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id)
{
    return (pit->data.reload[id] + 1u) / 2u;
}

static lib_u32 ibmpc_hardware_chips_pit825x_mode3_low_length(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id)
{
    return pit->data.reload[id] / 2u;
}

static lib_u32 ibmpc_hardware_chips_pit825x_mode3_count(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id)
{
    return pit->data.reload[id] -
        (pit->personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254 ?
            (pit->data.reload[id] & 1u) : 0u);
}

static void ibmpc_hardware_chips_pit825x_load(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    lib_u8 mode = ibmpc_hardware_chips_pit825x_mode(pit, id);

    pit->data.reload[id] = ibmpc_hardware_chips_pit825x_decode_reload(pit, id);
    pit->data.remaining[id] = mode == 3u ?
        ibmpc_hardware_chips_pit825x_mode3_count(pit, id) : pit->data.reload[id];
    pit->data.phase[id] = mode == 3u ?
        ibmpc_hardware_chips_pit825x_mode3_high_length(pit, id) : 0u;
    pit->data.flagReady[id] = LIB_TRUE;
    pit->data.flagLoadPending[id] = LIB_FALSE;
    pit->data.flagRestart[id] = LIB_FALSE;
    pit->data.flagActive[id] = mode != 1u && mode != 5u;
    pit->data.flagPulseLow[id] = LIB_FALSE;

}

static ibmpc_hardware_chips_pit825x_data_status_rw ibmpc_hardware_chips_pit825x_read_start(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id)
{
    return IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_RW(pit->data.cw[id]) == 0x02 ?
        IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_MSB : IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_LSB;
}

static lib_u8 ibmpc_hardware_chips_pit825x_capture_status(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id)
{
    lib_u8 status = pit->data.cw[id] &
        (IBMPC_HARDWARE_CHIPS_PIT825X_SB_BCD | IBMPC_HARDWARE_CHIPS_PIT825X_SB_M | IBMPC_HARDWARE_CHIPS_PIT825X_SB_RW);

    if (pit->data.flagOutput[id]) status |= IBMPC_HARDWARE_CHIPS_PIT825X_SB_OUT;
    if (!pit->data.flagReady[id]) status |= IBMPC_HARDWARE_CHIPS_PIT825X_SB_NC;
    return status;
}

static void ibmpc_hardware_chips_pit825x_latch_count(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    if (pit->data.flagLatch[id]) return;
    pit->data.latch[id] = ibmpc_hardware_chips_pit825x_encode_count(pit, id, pit->data.remaining[id]);
    pit->data.flagLatch[id] = LIB_TRUE;
    pit->data.flagRead[id] = ibmpc_hardware_chips_pit825x_read_start(pit, id);
}

static void ibmpc_hardware_chips_pit825x_latch_status(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    if (pit->data.flagStatusLatch[id]) return;
    pit->data.status_latch[id] = ibmpc_hardware_chips_pit825x_capture_status(pit, id);
    pit->data.flagStatusLatch[id] = LIB_TRUE;
}

lib_status ibmpc_hardware_chips_pit825x_read_counter(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id,
    lib_u8 *inout_value)
{
    lib_u16 value;
    if (pit == LIB_NULL || inout_value == LIB_NULL || id >= 3u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (pit->data.flagStatusLatch[id]) {
        *inout_value = pit->data.status_latch[id];
        pit->data.flagStatusLatch[id] = LIB_FALSE;
        return LIB_STATUS_OK;
    }
    if (pit->data.flagLatch[id]) {
        value = pit->data.latch[id];
    } else {
        value = ibmpc_hardware_chips_pit825x_encode_count(pit, id, pit->data.remaining[id]);
    }
    switch (IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_RW(pit->data.cw[id])) {
    case 0x01:
        *inout_value = (lib_u8)(value);
        pit->data.flagRead[id] = IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_READY;
        pit->data.flagLatch[id] = LIB_FALSE;
        break;
    case 0x02:
        *inout_value = (lib_u8)(value >> 8);
        pit->data.flagRead[id] = IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_READY;
        pit->data.flagLatch[id] = LIB_FALSE;
        break;
    case 0x03:
        if (pit->data.flagRead[id] == IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_MSB) {
            *inout_value = (lib_u8)(value >> 8);
            pit->data.flagRead[id] = IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_READY;
            pit->data.flagLatch[id] = LIB_FALSE;
        } else {
            *inout_value = (lib_u8)(value);
            pit->data.flagRead[id] = IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_MSB;
        }
        break;
    default:
        pit->data.flagLatch[id] = LIB_FALSE;
        break;
    }
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_chips_pit825x_write_counter(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id,
    lib_u8 value)
{
    lib_bool complete = LIB_FALSE;
    ibmpc_hardware_chips_pit825x_invalidate_deadline(pit);
    switch (IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_RW(pit->data.cw[id])) {
    case 0x01:
        pit->data.init[id] = (lib_u16)value;
        complete = LIB_TRUE;
        break;
    case 0x02:
        pit->data.init[id] = (lib_u16)(value << 8);
        complete = LIB_TRUE;
        break;
    case 0x03:
        if (pit->data.flagWrite[id] == IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_MSB) {
            pit->data.init[id] = (lib_u16)(value << 8) |
                (lib_u8)(pit->data.init[id]);
            complete = LIB_TRUE;
        } else {
            pit->data.init[id] = (lib_u16)value;
            pit->data.flagWrite[id] = IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_MSB;
            if (ibmpc_hardware_chips_pit825x_mode(pit, id) == 0u) {
                pit->data.flagReady[id] = LIB_FALSE;
                pit->data.flagActive[id] = LIB_FALSE;
                pit->data.flagPulseLow[id] = LIB_FALSE;
                ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_FALSE);
            }
        }
        break;
    default:
        return;
    }
    if (complete) {
        pit->data.flagWrite[id] = IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_READY;
        pit->data.flagReady[id] = LIB_FALSE;
        pit->data.flagLoadPending[id] = LIB_TRUE;
        /* 8254 mode 0 holds OUT high after terminal count only until a new
         * count is written.  The new count restarts the mode with OUT low;
         * this applies equally to an LSB-only count and to the completed
         * second byte of an LSB/MSB count. */
        if (ibmpc_hardware_chips_pit825x_mode(pit, id) == 0u) {
            pit->data.flagActive[id] = LIB_FALSE;
            pit->data.flagPulseLow[id] = LIB_FALSE;
            ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_FALSE);
        }
    }
}

static void ibmpc_hardware_chips_pit825x_commit_pending(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    ibmpc_hardware_chips_pit825x_load(pit, id);
}

static void ibmpc_hardware_chips_pit825x_tick_mode0(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    if (pit->data.flagLoadPending[id]) {
        ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        return;
    }
    if (!pit->data.flagActive[id] || !pit->connect.flagGate[id]) return;
    if (--pit->data.remaining[id] == 0u) {
        pit->data.flagActive[id] = LIB_FALSE;
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_TRUE);
    }
}

static void ibmpc_hardware_chips_pit825x_tick_mode1(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    if (pit->data.flagTrigger[id]) {
        pit->data.flagTrigger[id] = LIB_FALSE;
        if (pit->data.flagLoadPending[id]) ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        else pit->data.remaining[id] = pit->data.reload[id];
        pit->data.flagPulseLow[id] = LIB_FALSE;
        pit->data.flagActive[id] = LIB_TRUE;
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_FALSE);
        return;
    }
    if (!pit->data.flagActive[id]) return;
    if (--pit->data.remaining[id] == 0u) {
        pit->data.flagActive[id] = LIB_FALSE;
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_TRUE);
    }
}

static void ibmpc_hardware_chips_pit825x_tick_mode2(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    lib_u32 terminal = pit->personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ? 0u : 1u;
    if (pit->data.flagRestart[id]) {
        ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        return;
    }
    if (pit->data.flagLoadPending[id] && !pit->data.flagActive[id]) {
        ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        return;
    }
    if (!pit->data.flagActive[id] || !pit->connect.flagGate[id]) return;
    if (pit->data.flagPulseLow[id]) {
        pit->data.flagPulseLow[id] = LIB_FALSE;
        if (pit->data.flagLoadPending[id]) ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        else pit->data.remaining[id] = pit->data.reload[id];
        if (terminal == 0u) --pit->data.remaining[id];
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_TRUE);
    } else if (pit->data.remaining[id] <= terminal + 1u) {
        pit->data.remaining[id] = terminal;
        pit->data.flagPulseLow[id] = LIB_TRUE;
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_FALSE);
    } else {
        --pit->data.remaining[id];
    }
}

static void ibmpc_hardware_chips_pit825x_mode3_decrement(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id, lib_u32 ticks)
{
    lib_u32 decrement = ticks * 2u;
    if (pit->personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 &&
        (pit->data.reload[id] & 1u) != 0u &&
        pit->data.phase[id] == (pit->data.flagOutput[id] ?
            ibmpc_hardware_chips_pit825x_mode3_high_length(pit, id) : ibmpc_hardware_chips_pit825x_mode3_low_length(pit, id)))
        decrement = pit->data.flagOutput[id] ? decrement - 1u : decrement + 1u;
    pit->data.remaining[id] = pit->data.remaining[id] > decrement ?
        pit->data.remaining[id] - decrement : 0u;
}

static void ibmpc_hardware_chips_pit825x_tick_mode3(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    lib_bool was_output;
    if (pit->data.flagRestart[id]) {
        ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        return;
    }
    if (pit->data.flagLoadPending[id] && !pit->data.flagActive[id]) {
        ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        return;
    }
    if (!pit->data.flagActive[id] || !pit->connect.flagGate[id]) return;
    ibmpc_hardware_chips_pit825x_mode3_decrement(pit, id, 1u);
    if (--pit->data.phase[id] == 0u) {
        was_output = pit->data.flagOutput[id];
        if (pit->data.flagLoadPending[id]) ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        pit->data.remaining[id] = ibmpc_hardware_chips_pit825x_mode3_count(pit, id);
        if (was_output) {
            pit->data.phase[id] = ibmpc_hardware_chips_pit825x_mode3_low_length(pit, id);
            if (pit->data.phase[id] == 0u) {
                pit->data.phase[id] = ibmpc_hardware_chips_pit825x_mode3_high_length(pit, id);
            } else {
                ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_FALSE);
            }
        } else {
            pit->data.phase[id] = ibmpc_hardware_chips_pit825x_mode3_high_length(pit, id);
            ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_TRUE);
        }
    }
}

static void ibmpc_hardware_chips_pit825x_tick_mode4_or_5(ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id)
{
    if (ibmpc_hardware_chips_pit825x_mode(pit, id) == 4u && pit->data.flagLoadPending[id]) {
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_TRUE);
        ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        return;
    }
    if (ibmpc_hardware_chips_pit825x_mode(pit, id) == 5u && pit->data.flagTrigger[id]) {
        pit->data.flagTrigger[id] = LIB_FALSE;
        if (pit->data.flagLoadPending[id]) ibmpc_hardware_chips_pit825x_commit_pending(pit, id);
        else {
            pit->data.remaining[id] = pit->data.reload[id];
            pit->data.flagPulseLow[id] = LIB_FALSE;
        }
        pit->data.flagActive[id] = LIB_TRUE;
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_TRUE);
        return;
    }
    if (!pit->data.flagActive[id]) return;
    if (ibmpc_hardware_chips_pit825x_mode(pit, id) == 4u && !pit->connect.flagGate[id] &&
        !pit->data.flagPulseLow[id]) {
        return;
    }
    if (pit->data.flagPulseLow[id]) {
        if (pit->connect.flagGate[id] || ibmpc_hardware_chips_pit825x_mode(pit, id) == 5u) {
            ibmpc_hardware_chips_pit825x_decrement_count(pit, id);
        }
        pit->data.flagPulseLow[id] = LIB_FALSE;
        pit->data.flagActive[id] = LIB_FALSE;
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_TRUE);
    } else if (--pit->data.remaining[id] == 0u) {
        pit->data.flagPulseLow[id] = LIB_TRUE;
        ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_FALSE);
    }
}

static lib_bool ibmpc_hardware_chips_pit825x_free_counting(const ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id, lib_u8 mode)
{
    if (pit->data.flagActive[id] || pit->data.reload[id] == 0u) return LIB_FALSE;
    if (mode == 1u || mode == 5u) return !pit->data.flagTrigger[id];
    return (mode == 0u || mode == 4u) && !pit->data.flagLoadPending[id] &&
        pit->connect.flagGate[id];
}

static lib_bool ibmpc_hardware_chips_pit825x_clocked(const ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    /* A trigger requires a loaded or pending count. Reset alone makes
     * status ready, but leaves the effective reload at zero. */
    return pit->data.flagActive[id] || pit->data.flagLoadPending[id] ||
        (pit->data.flagReady[id] && pit->data.reload[id] != 0u);
}

static void ibmpc_hardware_chips_pit825x_tick(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    if (!ibmpc_hardware_chips_pit825x_clocked(pit, id)) return;
    const lib_u8 mode = ibmpc_hardware_chips_pit825x_mode(pit, id);

    /* Terminal count ends the OUT sequence, not the loaded counter. */
    if (ibmpc_hardware_chips_pit825x_free_counting(pit, id, mode)) {
        ibmpc_hardware_chips_pit825x_decrement_count(pit, id);
        return;
    }
    switch (mode) {
    case 0u: ibmpc_hardware_chips_pit825x_tick_mode0(pit, id); break;
    case 1u: ibmpc_hardware_chips_pit825x_tick_mode1(pit, id); break;
    case 2u: ibmpc_hardware_chips_pit825x_tick_mode2(pit, id); break;
    case 3u: ibmpc_hardware_chips_pit825x_tick_mode3(pit, id); break;
    case 4u:
    case 5u: ibmpc_hardware_chips_pit825x_tick_mode4_or_5(pit, id); break;
    default: break;
    }
}

static void ibmpc_hardware_chips_pit825x_write_control(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 value)
{
    lib_u8 id = IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_SC(value);
    lib_u8 selected;
    if (id == 3u) {
        if (pit->personality != IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254) return;
        for (selected = 0u; selected < 3u; ++selected) {
            if ((value & IBMPC_HARDWARE_CHIPS_PIT825X_RB_CNT(selected)) == 0u) continue;
            if ((value & IBMPC_HARDWARE_CHIPS_PIT825X_RB_COUNT) == 0u) {
                ibmpc_hardware_chips_pit825x_latch_count(pit, selected);
            }
            if ((value & IBMPC_HARDWARE_CHIPS_PIT825X_RB_STATUS) == 0u) {
                ibmpc_hardware_chips_pit825x_latch_status(pit, selected);
            }
        }
        return;
    }
    if (IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_RW(value) == 0u) {
        ibmpc_hardware_chips_pit825x_latch_count(pit, id);
        return;
    }
    /* Count latches and read-back leave the waveform and its deadline intact. */
    ibmpc_hardware_chips_pit825x_invalidate_deadline(pit);
    pit->data.flagLatch[id] = LIB_FALSE;
    pit->data.flagStatusLatch[id] = LIB_FALSE;
    pit->data.cw[id] = value;
    pit->data.flagReady[id] = LIB_FALSE;
    pit->data.flagLoadPending[id] = LIB_FALSE;
    pit->data.flagTrigger[id] = LIB_FALSE;
    pit->data.flagRestart[id] = LIB_FALSE;
    pit->data.flagActive[id] = LIB_FALSE;
    pit->data.flagPulseLow[id] = LIB_FALSE;
    pit->data.remaining[id] = 0u;
    pit->data.reload[id] = 0u;
    pit->data.phase[id] = 0u;
    pit->data.flagRead[id] = IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_RW(value) == 2u ?
        IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_MSB : IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_LSB;
    pit->data.flagWrite[id] = pit->data.flagRead[id];
    ibmpc_hardware_chips_pit825x_set_output_level(pit, id,
        ibmpc_hardware_chips_pit825x_mode(pit, id) != 0u);
}

void ibmpc_hardware_chips_pit825x_set_output(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id,
    ibmpc_hardware_chips_pit825x_output_provider provider, void *owner)
{
    if (pit == LIB_NULL || id >= 3u) return;
    ibmpc_hardware_chips_pit825x_invalidate_deadline(pit);
    pit->connect.output[id] = provider;
    pit->connect.output_owner[id] = owner;
}

void ibmpc_hardware_chips_pit825x_set_gate(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id,
    lib_bool asserted)
{
    lib_bool was_asserted;
    lib_u8 mode;
    if (pit == LIB_NULL || id >= 3u) return;
    was_asserted = pit->connect.flagGate[id];
    if (was_asserted == asserted) return;
    ibmpc_hardware_chips_pit825x_invalidate_deadline(pit);
    pit->connect.flagGate[id] = asserted;
    mode = ibmpc_hardware_chips_pit825x_mode(pit, id);
    if (!asserted) {
        if (mode == 2u || mode == 3u) {
            pit->data.flagPulseLow[id] = LIB_FALSE;
            ibmpc_hardware_chips_pit825x_set_output_level(pit, id, LIB_TRUE);
        }
        return;
    }
    if (!ibmpc_hardware_chips_pit825x_clocked(pit, id)) return;
    if (mode == 1u || mode == 5u) {
        pit->data.flagTrigger[id] = LIB_TRUE;
    } else if (mode == 2u || mode == 3u) {
        pit->data.flagRestart[id] = LIB_TRUE;
    }
}

lib_bool ibmpc_hardware_chips_pit825x_get_output(const ibmpc_hardware_chips_pit825x_device *pit, lib_u8 id)
{
    return pit != LIB_NULL && id < 3u ? pit->data.flagOutput[id] : LIB_FALSE;
}

lib_status ibmpc_hardware_chips_pit825x_ticks_until_output(const ibmpc_hardware_chips_pit825x_device *pit,
    lib_u8 id, lib_u64 *out_ticks)
{
    lib_u8 mode;

    if (pit == LIB_NULL || out_ticks == LIB_NULL || id >= 3u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    mode = ibmpc_hardware_chips_pit825x_mode(pit, id);
    if (pit->data.flagRestart[id] || pit->data.flagTrigger[id] ||
        (pit->data.flagLoadPending[id] &&
            (mode == 0u || mode == 4u ||
                ((mode == 2u || mode == 3u) && !pit->data.flagActive[id])))) {
        *out_ticks = 1u;
        return LIB_STATUS_OK;
    }
    if (!pit->data.flagActive[id] ||
        (!pit->connect.flagGate[id] && mode != 1u && mode != 5u &&
            !(mode == 4u && pit->data.flagPulseLow[id]))) {
        return LIB_STATUS_INVALID_STATE;
    }
    switch (mode) {
    case 0u:
    case 1u:
        *out_ticks = pit->data.remaining[id];
        break;
    case 2u:
        *out_ticks = pit->data.flagPulseLow[id] ||
            pit->data.remaining[id] <= 1u ? 1u : pit->data.remaining[id] -
                (pit->personality == IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ? 0u : 1u);
        break;
    case 3u:
        *out_ticks = pit->data.phase[id];
        break;
    case 4u:
    case 5u:
        *out_ticks = pit->data.flagPulseLow[id] ? 1u : pit->data.remaining[id];
        break;
    default:
        return LIB_STATUS_INVALID_STATE;
    }
    return *out_ticks == 0u ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK;
}

static lib_u32 ibmpc_hardware_chips_pit825x_nearest_output(const ibmpc_hardware_chips_pit825x_device *pit, lib_u8 skip)
{
    lib_u32 nearest = 0u;
    for (lib_u8 id = 0u; id < 3u && nearest != 1u; ++id) {
        lib_u64 ticks;
        if (id != skip && ibmpc_hardware_chips_pit825x_ticks_until_output(pit, id, &ticks) == LIB_STATUS_OK &&
            (nearest == 0u || ticks < nearest)) nearest = (lib_u32)ticks;
    }
    return nearest;
}

lib_status ibmpc_hardware_chips_pit825x_ticks_until_wake(const ibmpc_hardware_chips_pit825x_device *pit, lib_u8 polled_counter,
    lib_u64 *out_cycles)
{
    if (pit == LIB_NULL || polled_counter >= 3u || out_cycles == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    const lib_u32 ticks = ibmpc_hardware_chips_pit825x_nearest_output(pit,
        pit->connect.output[polled_counter] == LIB_NULL ? polled_counter : 3u);
    if (!ticks) return LIB_STATUS_INVALID_STATE;
    *out_cycles = ticks;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_pit825x_ticks_until_next_output(ibmpc_hardware_chips_pit825x_device *pit, lib_u64 *out_ticks)
{
    if (pit == LIB_NULL || out_ticks == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (pit->output_deadline == IBMPC_HARDWARE_CHIPS_PIT825X_DEADLINE_UNKNOWN) {
        pit->output_deadline = ibmpc_hardware_chips_pit825x_nearest_output(pit, 3u);
    }
    if (pit->output_deadline == 0u) return LIB_STATUS_INVALID_STATE;
    *out_ticks = pit->output_deadline;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_pit825x_write_register(ibmpc_hardware_chips_pit825x_device *pit, lib_u8 selector, lib_u8 value)
{
    if (pit == LIB_NULL || selector >= 4u) return LIB_STATUS_INVALID_ARGUMENT;
    if (selector == 3u) ibmpc_hardware_chips_pit825x_write_control(pit, value);
    else ibmpc_hardware_chips_pit825x_write_counter(pit, selector, value);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_pit825x_create(ibmpc_hardware_chips_pit825x_personality personality, ibmpc_hardware_chips_pit825x_device **out_pit)
{
    ibmpc_hardware_chips_pit825x_device *pit;
    if (out_pit == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_pit = LIB_NULL;
    if (personality != IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254 &&
        personality != IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253) return LIB_STATUS_INVALID_ARGUMENT;
    pit = lib_allocate_zero(1u, sizeof(*pit));
    if (pit == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    pit->personality = personality;
    *out_pit = pit;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_pit825x_reset(ibmpc_hardware_chips_pit825x_device *pit)
{
    lib_uptr id;
    if (pit == LIB_NULL) return;
    ibmpc_hardware_chips_pit825x_invalidate_deadline(pit);
    /*
     * The PIT owns the output level but not its consumer.  Drop every live
     * output before clearing the local latch so a bound PIC source also
     * releases its asserted state across a machine reset.
     */
    for (id = 0u; id < 3u; ++id) {
        if (pit->data.flagOutput[id] && pit->connect.output[id] != LIB_NULL) {
            pit->output_deadline = IBMPC_HARDWARE_CHIPS_PIT825X_DEADLINE_UNKNOWN;
            pit->connect.output[id](pit->connect.output_owner[id], LIB_FALSE);
        }
    }
    ibmpc_hardware_chips_pit825x_invalidate_deadline(pit);
    pit->output_deadline = 0u;
    lib_memory_set((void *)&pit->data, 0u, sizeof(pit->data));
    for (id = 0u; id < 3u; ++id) {
        pit->data.flagReady[id] = LIB_TRUE;
        pit->data.flagRead[id] = IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_READY;
        pit->data.flagWrite[id] = IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_READY;
        pit->connect.flagGate[id] = LIB_TRUE;
    }
}

static void ibmpc_hardware_chips_pit825x_advance_one(ibmpc_hardware_chips_pit825x_device *pit)
{
    for (lib_u8 id = 0u; id < 3u; ++id) ibmpc_hardware_chips_pit825x_tick(pit, id);
}

/* Between events no callback can observe an intermediate count. Keep
 * the event tick in advance_one so callback order remains chronological. */
static lib_u64 ibmpc_hardware_chips_pit825x_advance_quiet(ibmpc_hardware_chips_pit825x_device *pit, lib_u64 limit)
{
    enum { IDLE, COUNT_DOWN, SQUARE_WAVE, FREE_COUNT } motion[3] = { IDLE };
    for (lib_u8 id = 0u; id < 3u; ++id) {
        if (!ibmpc_hardware_chips_pit825x_clocked(pit, id)) continue;
        const lib_u8 mode = ibmpc_hardware_chips_pit825x_mode(pit, id);
        lib_u64 distance;
        if (ibmpc_hardware_chips_pit825x_free_counting(pit, id, mode)) {
            motion[id] = FREE_COUNT;
        } else if (ibmpc_hardware_chips_pit825x_ticks_until_output(pit, id, &distance) == LIB_STATUS_OK) {
            if (distance <= limit) limit = distance - 1u;
            if (limit == 0u) return 0u;
            motion[id] = mode == 3u ? SQUARE_WAVE : COUNT_DOWN;
        } else if (pit->data.flagActive[id] &&
            (pit->connect.flagGate[id] || mode == 1u || mode == 5u)) {
            /* An active counter without a positive known boundary needs a tick. */
            return 0u;
        }
    }

    for (lib_u8 id = 0u; id < 3u; ++id) {
        if (motion[id] == IDLE) continue;
        if (motion[id] == FREE_COUNT && limit > pit->data.remaining[id]) {
            const lib_u32 period = (pit->data.cw[id] & IBMPC_HARDWARE_CHIPS_PIT825X_CW_BCD) != 0u ?
                10000u : 65536u;
            const lib_u64 past_zero = limit - pit->data.remaining[id] - 1u;
            pit->data.remaining[id] = period - 1u - (lib_u32)(past_zero % period);
        } else if (motion[id] == SQUARE_WAVE) {
            ibmpc_hardware_chips_pit825x_mode3_decrement(pit, id, (lib_u32)limit);
            pit->data.phase[id] -= (lib_u32)limit;
        } else {
            pit->data.remaining[id] -= (lib_u32)limit;
        }
    }
    return limit;
}

void ibmpc_hardware_chips_pit825x_advance(ibmpc_hardware_chips_pit825x_device *pit, lib_u64 elapsed_ticks)
{
    if (pit == LIB_NULL || elapsed_ticks == 0u) return;
    if (pit->output_deadline != 0u &&
        pit->output_deadline != IBMPC_HARDWARE_CHIPS_PIT825X_DEADLINE_UNKNOWN) {
        /* A quiet interval advances all outstanding countdowns equally. */
        pit->output_deadline = elapsed_ticks < pit->output_deadline ?
            pit->output_deadline - (lib_u32)elapsed_ticks : IBMPC_HARDWARE_CHIPS_PIT825X_DEADLINE_UNKNOWN;
    }
    while (elapsed_ticks != 0u) {
        if (elapsed_ticks > 3u) {
            const lib_u64 quiet = ibmpc_hardware_chips_pit825x_advance_quiet(pit, elapsed_ticks);
            elapsed_ticks -= quiet;
            if (elapsed_ticks == 0u) break;
        }
        ibmpc_hardware_chips_pit825x_advance_one(pit);
        --elapsed_ticks;
    }
}

void ibmpc_hardware_chips_pit825x_destroy(ibmpc_hardware_chips_pit825x_device *pit)
{
    lib_uptr id;
    if (pit == LIB_NULL) return;
    for (id = 0u; id < 3u; ++id) {
        if (pit->data.flagOutput[id] && pit->connect.output[id] != LIB_NULL) {
            pit->connect.output[id](pit->connect.output_owner[id], LIB_FALSE);
        }
    }
    lib_release(pit);
}
