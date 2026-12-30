/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/fdc8272/fdc.h"

#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_PERPENDICULAR 0x12u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_LOCK 0x14u

#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY 0x03u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_DRIVE_STATUS 0x04u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_RECALIBRATE 0x07u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_INTERRUPT 0x08u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SEEK 0x0fu
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_ID 0x0au
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DATA 0x05u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DATA 0x06u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DELETED_DATA 0x09u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DELETED_DATA 0x0cu
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_EQUAL 0x11u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_LOW_OR_EQUAL 0x19u
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_HIGH_OR_EQUAL 0x1du
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_FORMAT_TRACK 0x0du
#define IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_TRACK 0x02u

#define IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA 0x04u
#define IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NOT_WRITABLE 0x02u
#define IBMPC_HARDWARE_CHIPS_FDC8272_ST1_OVERRUN 0x10u
#define IBMPC_HARDWARE_CHIPS_FDC8272_ST1_END_OF_CYLINDER 0x80u
#define IBMPC_HARDWARE_CHIPS_FDC8272_ST2_WRONG_CYLINDER 0x10u
#define IBMPC_HARDWARE_CHIPS_FDC8272_ST2_BAD_CYLINDER 0x02u

#define IBMPC_HARDWARE_CHIPS_FDC8272_SCAN_EQUAL 0u
#define IBMPC_HARDWARE_CHIPS_FDC8272_SCAN_LOW_OR_EQUAL 1u
#define IBMPC_HARDWARE_CHIPS_FDC8272_SCAN_HIGH_OR_EQUAL 2u


static void ibmpc_hardware_chips_fdc8272_set_irq(ibmpc_hardware_chips_fdc8272_device *fdc, lib_bool asserted)
{
    fdc->irq = asserted;
    fdc->connect.irq(fdc->connect.context, asserted);
}

static lib_bool ibmpc_hardware_chips_fdc8272_track_info(const ibmpc_hardware_chips_fdc8272_device *fdc,
    ibmpc_hardware_chips_fdc8272_track *out_track)
{
    return fdc->connect.track(fdc->connect.context, fdc->data.selected_drive,
        (fdc->data.cmd[0] & 0x40u) != 0u, out_track);
}

static ibmpc_hardware_chips_fdc8272_record ibmpc_hardware_chips_fdc8272_record_at(const ibmpc_hardware_chips_fdc8272_device *fdc)
{
    return (ibmpc_hardware_chips_fdc8272_record) {fdc->data.cylinder, fdc->data.head,
        fdc->data.sector, fdc->data.byte_offset};
}

static lib_bool ibmpc_hardware_chips_fdc8272_record_valid(const ibmpc_hardware_chips_fdc8272_device *fdc,
    const ibmpc_hardware_chips_fdc8272_record *record)
{
    ibmpc_hardware_chips_fdc8272_track track = {0};
    return ibmpc_hardware_chips_fdc8272_track_info(fdc, &track) && record->head < track.heads &&
        record->cylinder < track.cylinders && record->sector != 0u &&
        record->sector <= track.sectors && track.bytes_per_sector == 512u &&
        record->offset < 512u;
}

static lib_u8 ibmpc_hardware_chips_fdc8272_sector_size(lib_u8 code)
{
    return code == 2u ? 0x02u : 0xffu;
}

static lib_u8 ibmpc_hardware_chips_fdc8272_msr(const ibmpc_hardware_chips_fdc8272_device *fdc)
{
    lib_u8 value;

    switch (fdc->data.phase) {
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMMAND:
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD:
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMPLETE:
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE_TAIL:
        value = IBMPC_HARDWARE_CHIPS_FDC8272_MSR_CB; break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_RESULT:
        value = IBMPC_HARDWARE_CHIPS_FDC8272_MSR_RQM | IBMPC_HARDWARE_CHIPS_FDC8272_MSR_DIO | IBMPC_HARDWARE_CHIPS_FDC8272_MSR_CB; break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ:
        value = IBMPC_HARDWARE_CHIPS_FDC8272_MSR_CB;
        if (fdc->data.flagNDMA) {
            value |= IBMPC_HARDWARE_CHIPS_FDC8272_MSR_DIO | IBMPC_HARDWARE_CHIPS_FDC8272_MSR_NDM;
            if (!fdc->data.ndma_byte_gate_pending) value |= IBMPC_HARDWARE_CHIPS_FDC8272_MSR_RQM;
        }
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE:
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN:
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT:
        value = IBMPC_HARDWARE_CHIPS_FDC8272_MSR_CB;
        if (fdc->data.flagNDMA) {
            value |= IBMPC_HARDWARE_CHIPS_FDC8272_MSR_NDM;
            if (!fdc->data.ndma_byte_gate_pending) value |= IBMPC_HARDWARE_CHIPS_FDC8272_MSR_RQM;
        }
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_COMMAND:
        value = IBMPC_HARDWARE_CHIPS_FDC8272_MSR_RQM | (fdc->data.command_index != 0u ? IBMPC_HARDWARE_CHIPS_FDC8272_MSR_CB : 0u);
        break;
    default:
        value = IBMPC_HARDWARE_CHIPS_FDC8272_MSR_RQM; break;
    }
    value |= fdc->data.seek_pending_mask;
    return value;
}

static lib_i32 ibmpc_hardware_chips_fdc8272_drive_status_ready(const ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u8 drive)
{
    return fdc->connect.sample(fdc->connect.context, drive).ready;
}

static void ibmpc_hardware_chips_fdc8272_sample_ready(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    lib_u8 drive;

    for (drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        fdc->data.observed_ready[drive] = ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, drive);
    }
}

static void ibmpc_hardware_chips_fdc8272_deassert_dma(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    fdc->drq = LIB_FALSE;
    fdc->connect.drq(fdc->connect.context, LIB_FALSE);
}

static lib_i32 ibmpc_hardware_chips_fdc8272_execution_active(const ibmpc_hardware_chips_fdc8272_device *fdc);

static void ibmpc_hardware_chips_fdc8272_start_service(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u64 requested_at);

static void ibmpc_hardware_chips_fdc8272_request_assert(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u64 requested_at)
{
    ibmpc_hardware_chips_fdc8272_start_service(fdc, requested_at);
    fdc->drq = LIB_TRUE;
    fdc->connect.drq(fdc->connect.context, LIB_TRUE);
}

static lib_u64 ibmpc_hardware_chips_fdc8272_dma_byte_ticks(const ibmpc_hardware_chips_fdc8272_device *fdc)
{
    return (fdc->data.cmd[0] & 0x40u) != 0u ?
        fdc->timing.mfm_byte_ticks : fdc->timing.fm_byte_ticks;
}

static lib_u64 ibmpc_hardware_chips_fdc8272_deadline(lib_u64 now, lib_u64 ticks)
{
    return ticks > LIB_UINT64_MAX - now ? LIB_UINT64_MAX : now + ticks;
}

static void ibmpc_hardware_chips_fdc8272_start_service(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u64 requested_at)
{
    lib_u64 ticks;
    const lib_bool mfm = (fdc->data.cmd[0] & 0x40u) != 0u;

    if (fdc->data.service_pending) return;
    switch (fdc->data.phase) {
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ:
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN:
        ticks = mfm ? fdc->timing.mfm_read_service_ticks :
            fdc->timing.fm_read_service_ticks;
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE:
    case IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT:
        ticks = mfm ? fdc->timing.mfm_write_service_ticks :
            fdc->timing.fm_write_service_ticks;
        break;
    default:
        return;
    }
    if (ticks == 0u) return;
    /* Retain this byte's admission while its gate is open. The next byte
     * follows that axis, not the host's possibly late acknowledgement. */
    if (fdc->data.flagNDMA) fdc->data.next_ndma_byte_tick = requested_at;
    else fdc->data.next_dma_byte_tick = requested_at;
    fdc->data.service_due_tick = ibmpc_hardware_chips_fdc8272_deadline(requested_at, ticks);
    fdc->data.service_pending = LIB_TRUE;
}

static void ibmpc_hardware_chips_fdc8272_schedule_dma_byte(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    lib_u64 ticks = ibmpc_hardware_chips_fdc8272_dma_byte_ticks(fdc);
    const lib_u64 origin = fdc->data.service_pending ?
        fdc->data.next_dma_byte_tick : fdc->data.elapsed_ticks;

    /* After TC, filling the media tail is internal in both transfer modes. */
    if (fdc == LIB_NULL ||
        (fdc->data.flagNDMA && fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE_TAIL) ||
        (fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ &&
        fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE &&
        fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE_TAIL &&
        fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN &&
        fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT)) return;
    fdc->data.service_pending = LIB_FALSE;
    ibmpc_hardware_chips_fdc8272_deassert_dma(fdc);
    /* No selected service-time conversion retains the existing logical
     * handoff: each completed single-mode DMA service makes the next byte
     * eligible on the next Core progression point.  Reasserting inside the
     * DMA callback would be cleared by that same completed DMA service. */
    if (ticks == 0u) {
        fdc->data.next_dma_byte_tick = ibmpc_hardware_chips_fdc8272_deadline(fdc->data.elapsed_ticks, 1u);
        fdc->data.dma_byte_gate_pending = LIB_TRUE;
        return;
    }
    fdc->data.next_dma_byte_tick = ibmpc_hardware_chips_fdc8272_deadline(origin, ticks);
    fdc->data.dma_byte_gate_pending = LIB_TRUE;
}

static lib_i32 ibmpc_hardware_chips_fdc8272_prepare_read_sector(ibmpc_hardware_chips_fdc8272_device *fdc);
static lib_i32 ibmpc_hardware_chips_fdc8272_transfer_byte(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 *byte,
    lib_bool write_to_media);

static void ibmpc_hardware_chips_fdc8272_publish_due_dma_byte(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc == LIB_NULL || !fdc->data.dma_byte_gate_pending ||
        fdc->data.elapsed_ticks < fdc->data.next_dma_byte_tick ||
        !ibmpc_hardware_chips_fdc8272_execution_active(fdc)) return;
    fdc->data.dma_byte_gate_pending = LIB_FALSE;
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE_TAIL) {
        lib_u8 zero = 0u;
        (void)ibmpc_hardware_chips_fdc8272_transfer_byte(fdc, &zero, LIB_TRUE);
        ibmpc_hardware_chips_fdc8272_schedule_dma_byte(fdc);
        return;
    }
    /* The completed DMA byte may assert TC before another sector is needed.
     * Inspect the next address mark only when publishing its first DRQ. */
    if (fdc->data.byte_offset == 0u &&
        (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN) &&
        !ibmpc_hardware_chips_fdc8272_prepare_read_sector(fdc)) return;
    ibmpc_hardware_chips_fdc8272_request_assert(fdc, fdc->data.next_dma_byte_tick);
}

static void ibmpc_hardware_chips_fdc8272_schedule_ndma_byte(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    lib_u64 ticks = ibmpc_hardware_chips_fdc8272_dma_byte_ticks(fdc);
    const lib_u64 origin = fdc->data.service_pending ?
        fdc->data.next_ndma_byte_tick : fdc->data.elapsed_ticks;

    fdc->data.service_pending = LIB_FALSE;

    if (fdc == LIB_NULL || !fdc->data.flagNDMA || ticks == 0u ||
        (fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ &&
        fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE &&
        fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN &&
        fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT)) return;
    fdc->data.next_ndma_byte_tick = ibmpc_hardware_chips_fdc8272_deadline(origin, ticks);
    fdc->data.ndma_byte_gate_pending = LIB_TRUE;
}

static void ibmpc_hardware_chips_fdc8272_publish_due_ndma_byte(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc == LIB_NULL || !fdc->data.ndma_byte_gate_pending ||
        fdc->data.elapsed_ticks < fdc->data.next_ndma_byte_tick ||
        !ibmpc_hardware_chips_fdc8272_execution_active(fdc)) return;
    fdc->data.ndma_byte_gate_pending = LIB_FALSE;
    if (fdc->data.byte_offset == 0u &&
        (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN))
        (void)ibmpc_hardware_chips_fdc8272_prepare_read_sector(fdc);
    ibmpc_hardware_chips_fdc8272_start_service(fdc, fdc->data.next_ndma_byte_tick);
}

static void ibmpc_hardware_chips_fdc8272_raise_irq(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    ibmpc_hardware_chips_fdc8272_set_irq(fdc, LIB_TRUE);
    fdc->data.flagINTR = LIB_TRUE;
}

static void ibmpc_hardware_chips_fdc8272_publish_ndma_request(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc->data.flagNDMA && !fdc->data.ndma_byte_gate_pending &&
        (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT)) {
        ibmpc_hardware_chips_fdc8272_start_service(fdc, fdc->data.elapsed_ticks);
        if (!fdc->irq) ibmpc_hardware_chips_fdc8272_raise_irq(fdc);
    }
}

static void ibmpc_hardware_chips_fdc8272_acknowledge_irq(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    /* Byte, result and SIS acknowledgements preserve unconsumed seek and READY causes. */
    fdc->data.flagINTR = fdc->data.seek_result_count != 0u ||
        fdc->data.ready_sense_mask != 0u;
    if (!fdc->data.flagINTR) ibmpc_hardware_chips_fdc8272_set_irq(fdc, LIB_FALSE);
}

static void ibmpc_hardware_chips_fdc8272_cancel_execution(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    fdc->data.service_pending = LIB_FALSE;
    ibmpc_hardware_chips_fdc8272_deassert_dma(fdc);
    fdc->data.dma_byte_gate_pending = LIB_FALSE;
    fdc->data.next_dma_byte_tick = 0u;
    fdc->data.ndma_byte_gate_pending = LIB_FALSE;
    fdc->data.next_ndma_byte_tick = 0u;
    fdc->data.pending_st0 = 0u;
    fdc->data.pending_st1 = 0u;
    fdc->data.pending_st2 = 0u;
    fdc->data.transfer_remaining = 0u;
    fdc->data.byte_offset = 0u;
    fdc->data.format_headers_remaining = 0u;
}

static lib_i32 ibmpc_hardware_chips_fdc8272_execution_active(const ibmpc_hardware_chips_fdc8272_device *fdc)
{
    return fdc != LIB_NULL && (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE_TAIL ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT);
}

static void ibmpc_hardware_chips_fdc8272_command_phase(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_COMMAND;
    fdc->data.command_length = 0u;
    fdc->data.command_index = 0u;
    fdc->data.result_length = 0u;
    fdc->data.result_index = 0u;
    fdc->data.pending_st0 = 0u;
    fdc->data.pending_st1 = 0u;
    fdc->data.pending_st2 = 0u;
}

static void ibmpc_hardware_chips_fdc8272_result_phase(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 length)
{
    ibmpc_hardware_chips_fdc8272_deassert_dma(fdc);
    fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_RESULT;
    fdc->data.result_length = length;
    fdc->data.result_index = 0u;
}

static void ibmpc_hardware_chips_fdc8272_set_result(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 st0,
    lib_u8 st1, lib_u8 st2)
{
    /* HD was captured at completion, separately from the returned next ID. */
    st0 |= fdc->data.selected_drive & 0x03u;
    fdc->data.st0 = st0;
    fdc->data.st1 = st1;
    fdc->data.st2 = st2;
    fdc->data.ret[0] = st0;
    fdc->data.ret[1] = st1;
    fdc->data.ret[2] = st2;
    fdc->data.ret[3] = (lib_u8)fdc->data.cylinder;
    fdc->data.ret[4] = (lib_u8)fdc->data.head;
    fdc->data.ret[5] = (lib_u8)fdc->data.sector;
    fdc->data.ret[6] = 0x02u;
}

static void ibmpc_hardware_chips_fdc8272_publish_terminal_result(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    ibmpc_hardware_chips_fdc8272_terminal observation;
    if (fdc->connect.terminal == LIB_NULL) return;
    observation.command = fdc->data.cmd[0];
    observation.drive = fdc->data.selected_drive;
    lib_memory_copy(observation.result, fdc->data.ret, sizeof(observation.result));
    observation.successful = (fdc->data.st0 & 0xc0u) == IBMPC_HARDWARE_CHIPS_FDC8272_ST0_NORMAL &&
        fdc->data.st1 == 0u;
    fdc->connect.terminal(fdc->connect.context, &observation);
}

static void ibmpc_hardware_chips_fdc8272_end_head_execution(ibmpc_hardware_chips_fdc8272_device *fdc);

static void ibmpc_hardware_chips_fdc8272_complete_transfer_with_status(ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u8 st0, lib_u8 st1)
{
    fdc->data.service_pending = LIB_FALSE;
    if (st1 != 0u || (st0 & 0xc0u) != 0u)
        fdc->data.pending_st2 &= (lib_u8)~IBMPC_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MATCH;
    ibmpc_hardware_chips_fdc8272_deassert_dma(fdc);
    /* A terminal DMA service may finish a command between byte gates.  The
     * result phase owns no future byte transfer, so it must not retain the
     * previous execution gate as a phantom deadline. */
    fdc->data.dma_byte_gate_pending = LIB_FALSE;
    fdc->data.next_dma_byte_tick = 0u;
    fdc->data.ndma_byte_gate_pending = LIB_FALSE;
    fdc->data.next_ndma_byte_tick = 0u;
    fdc->data.pending_st0 = (st0 != 0u ? st0 :
        st1 != 0u ? IBMPC_HARDWARE_CHIPS_FDC8272_ST0_ABNORMAL : IBMPC_HARDWARE_CHIPS_FDC8272_ST0_NORMAL) |
        ((fdc->data.head & 1u) << 2u);
    fdc->data.pending_st1 = st1;
    ibmpc_hardware_chips_fdc8272_end_head_execution(fdc);
    fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMPLETE;
}

static void ibmpc_hardware_chips_fdc8272_complete_transfer(ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u8 st1)
{
    ibmpc_hardware_chips_fdc8272_complete_transfer_with_status(fdc, 0u, st1);
}

static void ibmpc_hardware_chips_fdc8272_complete_missing_input(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (!ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, fdc->data.selected_drive)) {
        ibmpc_hardware_chips_fdc8272_complete_transfer_with_status(fdc,
            IBMPC_HARDWARE_CHIPS_FDC8272_ST0_ABNORMAL | IBMPC_HARDWARE_CHIPS_FDC8272_ST0_NOT_READY, 0u);
        return;
    }
    ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
}

static lib_bool ibmpc_hardware_chips_fdc8272_track_zero(const ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 unit)
{
    return fdc->connect.sample(fdc->connect.context,
        unit).track_zero;
}

static lib_u64 ibmpc_hardware_chips_fdc8272_timer_ticks(const ibmpc_hardware_chips_fdc8272_device *fdc, lib_u16 units)
{
    const lib_u64 denominator = fdc->timing.step_denominator;
    const lib_u64 quotient = fdc->timing.step_numerator / denominator;
    const lib_u64 remainder = fdc->timing.step_numerator % denominator;
    lib_u64 fraction = 0u;
    lib_u64 ticks;
    if (units == 0u) return 0u;
    if (quotient > LIB_UINT64_MAX / units) return LIB_UINT64_MAX;
    ticks = quotient * units;
    /* Bounded Specify units avoid multiplying an arbitrary 64-bit ratio. */
    for (lib_u16 i = 0u; i < units; ++i) {
        if (fraction >= denominator - remainder) {
            fraction -= denominator - remainder;
            if (ticks == LIB_UINT64_MAX) return ticks;
            ++ticks;
        } else fraction += remainder;
    }
    return fraction != 0u && ticks != LIB_UINT64_MAX ? ticks + 1u : ticks;
}

static lib_u64 ibmpc_hardware_chips_fdc8272_step_ticks(const ibmpc_hardware_chips_fdc8272_device *fdc)
{
    return ibmpc_hardware_chips_fdc8272_timer_ticks(fdc, 16u - fdc->data.srt);
}

static void ibmpc_hardware_chips_fdc8272_end_head_execution(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    const lib_u8 drive = fdc->data.selected_drive;
    const lib_u8 mask = (lib_u8)(1u << drive);
    if ((fdc->data.head_loaded_mask & mask) == 0u) return;
    fdc->data.head_unload_due_tick[drive] = ibmpc_hardware_chips_fdc8272_deadline(fdc->data.elapsed_ticks,
        ibmpc_hardware_chips_fdc8272_timer_ticks(fdc, (lib_u16)fdc->data.hut * 16u));
    fdc->data.head_unload_mask |= mask;
}

static void ibmpc_hardware_chips_fdc8272_unload_due_heads(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc->data.head_unload_mask == 0u) return;
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        const lib_u8 mask = (lib_u8)(1u << drive);
        if ((fdc->data.head_unload_mask & mask) != 0u &&
            fdc->data.head_unload_due_tick[drive] <= fdc->data.elapsed_ticks) {
            fdc->data.head_unload_mask &= (lib_u8)~mask;
            fdc->data.head_loaded_mask &= (lib_u8)~mask;
        }
    }
}

static lib_i32 ibmpc_hardware_chips_fdc8272_drive_ready(const ibmpc_hardware_chips_fdc8272_device *fdc);

static lib_bool ibmpc_hardware_chips_fdc8272_wait_head_load(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 opcode)
{
    lib_u8 mask;
    switch (opcode) {
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DELETED_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DELETED_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_TRACK:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_ID:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_FORMAT_TRACK:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_EQUAL:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_LOW_OR_EQUAL:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_HIGH_OR_EQUAL:
        break;
    default: return LIB_FALSE;
    }
    fdc->data.selected_drive = fdc->data.cmd[1] & 3u;
    if (!ibmpc_hardware_chips_fdc8272_drive_ready(fdc)) return LIB_FALSE;
    mask = (lib_u8)(1u << fdc->data.selected_drive);
    fdc->data.head_unload_mask &= (lib_u8)~mask;
    if ((fdc->data.head_loaded_mask & mask) != 0u) return LIB_FALSE;
    fdc->data.head_loaded_mask |= mask;
    fdc->data.head_load_due_tick = ibmpc_hardware_chips_fdc8272_deadline(fdc->data.elapsed_ticks,
        ibmpc_hardware_chips_fdc8272_timer_ticks(fdc, (lib_u16)fdc->data.hlt * 2u));
    if (fdc->data.head_load_due_tick == fdc->data.elapsed_ticks) return LIB_FALSE;
    fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD;
    return LIB_TRUE;
}

static void ibmpc_hardware_chips_fdc8272_begin_seek(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u16 target)
{
    lib_u8 drive = fdc->data.selected_drive;
    lib_bool complete;

    fdc->data.seek_target[drive] = target;
    fdc->data.seek_recalibrate[drive] =
        (fdc->data.cmd[0] & 0x1fu) == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_RECALIBRATE;
    fdc->data.seek_head[drive] = fdc->data.cmd[1] & 0x04u;
    fdc->data.seek_steps[drive] = 0u;
    if (fdc->data.seek_recalibrate[drive]) fdc->data.pcn[drive] = 0u;
    complete = fdc->data.seek_recalibrate[drive] ?
        ibmpc_hardware_chips_fdc8272_track_zero(fdc, fdc->data.selected_drive) : fdc->data.pcn[drive] == target;
    fdc->data.seek_due_tick[drive] = ibmpc_hardware_chips_fdc8272_deadline(fdc->data.elapsed_ticks,
        (complete || !ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, drive) ?
            0u : ibmpc_hardware_chips_fdc8272_step_ticks(fdc)));
    fdc->data.seek_pending_mask |= (lib_u8)(1u << drive);
    ibmpc_hardware_chips_fdc8272_command_phase(fdc);
}

static lib_i32 ibmpc_hardware_chips_fdc8272_drive_ready_for(const ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u8 drive)
{
    ibmpc_hardware_chips_fdc8272_pins pins = fdc->connect.sample(fdc->connect.context, drive);
    return fdc->reset_released && pins.ready && pins.data_available;
}

static lib_i32 ibmpc_hardware_chips_fdc8272_drive_ready(const ibmpc_hardware_chips_fdc8272_device *fdc)
{
    return ibmpc_hardware_chips_fdc8272_drive_ready_for(fdc, fdc->data.selected_drive);
}

static lib_u8 ibmpc_hardware_chips_fdc8272_sector_step(const ibmpc_hardware_chips_fdc8272_device *fdc)
{
    return fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN &&
        fdc->data.cmd[8] == 2u ? 2u : 1u;
}

static void ibmpc_hardware_chips_fdc8272_advance_position(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    fdc->data.byte_offset++;
    if (fdc->data.byte_offset < 512u) return;
    fdc->data.byte_offset = 0u;
    fdc->data.sector += ibmpc_hardware_chips_fdc8272_sector_step(fdc);
}

static void ibmpc_hardware_chips_fdc8272_prepare_next_track(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    /* MT continues at R=1 on side 1 of this cylinder, only after EOT.
     * A Scan step that misses EOT must retain its abnormal termination. */
    if (fdc->data.transfer_remaining != 0u && fdc->data.head == 0u &&
        (fdc->data.cmd[0] & 0x80u) != 0u &&
        fdc->data.sector == fdc->data.eot + ibmpc_hardware_chips_fdc8272_sector_step(fdc)) {
        fdc->data.head = 1u;
        fdc->data.sector = 1u;
    }
}

static void ibmpc_hardware_chips_fdc8272_complete_dma_data(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, 0u);
    /* Intel Table 8 describes the ID after the final transferred sector,
     * including TC within that sector; it does not move the physical head. */
    if (fdc->data.byte_offset != 0u) ++fdc->data.sector;
    fdc->data.byte_offset = 0u;
    if (fdc->data.sector > fdc->data.eot) {
        fdc->data.sector = 1u;
        if ((fdc->data.cmd[0] & 0x80u) != 0u) {
            if ((fdc->data.head & 1u) != 0u) ++fdc->data.cylinder;
            fdc->data.head ^= 1u;
        } else ++fdc->data.cylinder;
    }
}

static lib_i32 ibmpc_hardware_chips_fdc8272_transfer_byte(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 *byte,
    lib_bool write_to_media)
{
    ibmpc_hardware_chips_fdc8272_record record;
    ibmpc_hardware_chips_fdc8272_record_result result;
    ibmpc_hardware_chips_fdc8272_prepare_next_track(fdc);
    record = ibmpc_hardware_chips_fdc8272_record_at(fdc);
    if (fdc->data.transfer_remaining == 0u) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return LIB_TRUE;
    }
    if (!ibmpc_hardware_chips_fdc8272_drive_ready(fdc)) {
        ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
        return LIB_TRUE;
    }
    if (fdc->data.sector > fdc->data.eot || !ibmpc_hardware_chips_fdc8272_record_valid(fdc, &record)) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_END_OF_CYLINDER);
        return LIB_TRUE;
    }
    if (fdc->data.byte_offset == 0u && write_to_media) {
        result = fdc->connect.write_mark(fdc->connect.context, fdc->data.selected_drive,
            &record, fdc->data.transfer_write_deleted);
        if (result != IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_OK) {
            ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, result == IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_PROTECTED ?
                IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NOT_WRITABLE : IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
            return LIB_TRUE;
        }
    }
    result = write_to_media ?
        fdc->connect.write(fdc->connect.context, fdc->data.selected_drive, &record, *byte) :
        fdc->connect.read(fdc->connect.context, fdc->data.selected_drive, &record, byte);
    if (result != IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_OK) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, write_to_media && result == IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_PROTECTED ?
            IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NOT_WRITABLE : IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return LIB_TRUE;
    }
    fdc->data.transfer_remaining--;
    ibmpc_hardware_chips_fdc8272_advance_position(fdc);
    if (fdc->data.transfer_remaining == 0u) {
        if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE_TAIL)
            ibmpc_hardware_chips_fdc8272_complete_dma_data(fdc);
        else ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, 0u);
    }
    return LIB_FALSE;
}

static lib_i32 ibmpc_hardware_chips_fdc8272_prepare_read_sector(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    ibmpc_hardware_chips_fdc8272_record record;
    lib_bool deleted;

    while (fdc->data.transfer_remaining != 0u) {
        ibmpc_hardware_chips_fdc8272_prepare_next_track(fdc);
        record = ibmpc_hardware_chips_fdc8272_record_at(fdc);
        if (fdc->data.sector > fdc->data.eot || !ibmpc_hardware_chips_fdc8272_record_valid(fdc, &record)) {
            ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_END_OF_CYLINDER);
            return LIB_FALSE;
        }
        deleted = LIB_FALSE;
        if (fdc->connect.read_mark(fdc->connect.context, fdc->data.selected_drive,
                &record, &deleted) != IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_OK) {
            ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
            return LIB_FALSE;
        }
        if (deleted ==
            fdc->data.transfer_expect_deleted) return LIB_TRUE;
        if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN ||
            (fdc->data.cmd[0] & 0x20u) == 0u ||
            (fdc->data.cmd[0] & 0x1fu) == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_TRACK)
            fdc->data.pending_st2 |= IBMPC_HARDWARE_CHIPS_FDC8272_ST2_CONTROL_MARK;
        if ((fdc->data.cmd[0] & 0x1fu) == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_TRACK) return LIB_TRUE;
        if ((fdc->data.cmd[0] & 0x20u) == 0u) {
            /* READ/READ DELETED and SCAN end after this sector with SK=0. */
            fdc->data.transfer_remaining = 512u;
            return LIB_TRUE;
        }
        /* Skip without transferring payload or requesting a host byte. */
        fdc->data.transfer_remaining -= 512u;
        fdc->data.sector += ibmpc_hardware_chips_fdc8272_sector_step(fdc);
        fdc->data.scan_sector_satisfies = LIB_TRUE;
    }
    if (fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_END_OF_CYLINDER);
        return LIB_FALSE;
    }
    fdc->data.pending_st2 = (fdc->data.pending_st2 & ~IBMPC_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MATCH) |
        IBMPC_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MISMATCH;
    ibmpc_hardware_chips_fdc8272_complete_transfer(fdc,
        fdc->data.sector - ibmpc_hardware_chips_fdc8272_sector_step(fdc) == fdc->data.eot ?
        0u : IBMPC_HARDWARE_CHIPS_FDC8272_ST1_END_OF_CYLINDER);
    return LIB_FALSE;
}

static void ibmpc_hardware_chips_fdc8272_scan_byte(ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u8 compare_byte)
{
    lib_u8 media_byte;
    ibmpc_hardware_chips_fdc8272_record record;
    lib_i32 byte_satisfies;

    ibmpc_hardware_chips_fdc8272_prepare_next_track(fdc);
    record = ibmpc_hardware_chips_fdc8272_record_at(fdc);

    if (!ibmpc_hardware_chips_fdc8272_drive_ready(fdc)) {
        ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
        return;
    }
    if (fdc->data.transfer_remaining == 0u) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return;
    }
    if (fdc->data.sector > fdc->data.eot || !ibmpc_hardware_chips_fdc8272_record_valid(fdc, &record)) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_END_OF_CYLINDER);
        return;
    }
    if (fdc->connect.read(fdc->connect.context, fdc->data.selected_drive,
            &record, &media_byte) != IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_OK) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return;
    }
    /* Table 10 compares disk against processor data. SH means equality,
     * not merely satisfaction of a Low/High-or-Equal command. */
    if (compare_byte != media_byte)
        fdc->data.pending_st2 &= (lib_u8)~IBMPC_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MATCH;
    switch (fdc->data.scan_mode) {
    case IBMPC_HARDWARE_CHIPS_FDC8272_SCAN_EQUAL:
        byte_satisfies = compare_byte == media_byte;
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_SCAN_LOW_OR_EQUAL:
        byte_satisfies = media_byte <= compare_byte;
        break;
    default:
        byte_satisfies = media_byte >= compare_byte;
        break;
    }
    if (!byte_satisfies) fdc->data.scan_sector_satisfies = LIB_FALSE;
    fdc->data.transfer_remaining--;
    ibmpc_hardware_chips_fdc8272_advance_position(fdc);
    if (fdc->data.byte_offset != 0u) return;
    if (fdc->data.scan_sector_satisfies) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, 0u);
    } else if (fdc->data.transfer_remaining == 0u) {
        fdc->data.pending_st2 |= IBMPC_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MISMATCH;
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc,
            ((fdc->data.pending_st2 & IBMPC_HARDWARE_CHIPS_FDC8272_ST2_CONTROL_MARK) != 0u &&
                (fdc->data.cmd[0] & 0x20u) == 0u) ||
            fdc->data.sector - ibmpc_hardware_chips_fdc8272_sector_step(fdc) == fdc->data.eot ?
            0u : IBMPC_HARDWARE_CHIPS_FDC8272_ST1_END_OF_CYLINDER);
    } else {
        fdc->data.scan_sector_satisfies = LIB_TRUE;
        fdc->data.pending_st2 |= IBMPC_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MATCH;
    }
}

static void ibmpc_hardware_chips_fdc8272_format_byte(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 byte)
{
    ibmpc_hardware_chips_fdc8272_record record;
    ibmpc_hardware_chips_fdc8272_record_result result;
    if (fdc->data.format_headers_remaining == 0u) return;
    if (!ibmpc_hardware_chips_fdc8272_drive_ready(fdc)) {
        ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
        return;
    }
    fdc->data.format_id[fdc->data.format_id_index++] = byte;
    if (fdc->data.format_id_index != 4u) return;
    fdc->data.format_id_index = 0u;
    record = (ibmpc_hardware_chips_fdc8272_record) {fdc->data.cylinder, fdc->data.head, fdc->data.format_id[2], 0u};
    if (fdc->data.format_id[0] != fdc->data.cylinder ||
        fdc->data.format_id[1] != fdc->data.head || fdc->data.format_id[3] != 2u ||
        !ibmpc_hardware_chips_fdc8272_record_valid(fdc, &record)) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return;
    }
    result = fdc->connect.format(fdc->connect.context, fdc->data.selected_drive,
        &record, fdc->data.cmd[5]);
    if (result != IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_OK) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, result == IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_PROTECTED ?
            IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NOT_WRITABLE : IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return;
    }
    fdc->data.format_headers_remaining--;
    fdc->data.sector = (lib_u16)fdc->data.format_id[2] + 1u;
    if (fdc->data.format_headers_remaining == 0u) ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, 0u);
}

void ibmpc_hardware_chips_fdc8272_dma_read(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 *byte)
{
    if (fdc != LIB_NULL && byte != LIB_NULL && fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ) {
        (void)ibmpc_hardware_chips_fdc8272_transfer_byte(fdc, byte, LIB_FALSE);
        ibmpc_hardware_chips_fdc8272_schedule_dma_byte(fdc);
    }
}

void ibmpc_hardware_chips_fdc8272_dma_write(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 value)
{
    if (fdc == LIB_NULL) return;
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE) {
        (void)ibmpc_hardware_chips_fdc8272_transfer_byte(fdc, &value, LIB_TRUE);
        ibmpc_hardware_chips_fdc8272_schedule_dma_byte(fdc);
    } else if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN) {
        ibmpc_hardware_chips_fdc8272_scan_byte(fdc, value);
        ibmpc_hardware_chips_fdc8272_schedule_dma_byte(fdc);
    } else if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT) {
        ibmpc_hardware_chips_fdc8272_format_byte(fdc, value);
        ibmpc_hardware_chips_fdc8272_schedule_dma_byte(fdc);
    }
}

void ibmpc_hardware_chips_fdc8272_terminal_count(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    lib_u8 opcode;
    if (fdc == LIB_NULL) return;
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE &&
        fdc->data.byte_offset != 0u) {
        /* Intel 6-232: TC stops host transfers, not the current data field.
         * Finish its zero tail through the same byte service, without DRQ. */
        fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE_TAIL;
        fdc->data.transfer_remaining = 512u - fdc->data.byte_offset;
        ibmpc_hardware_chips_fdc8272_schedule_dma_byte(fdc);
        return;
    }
    opcode = fdc->data.cmd[0] & 0x1fu;
    if ((opcode == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DATA ||
        opcode == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DELETED_DATA ||
        opcode == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DATA ||
        opcode == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DELETED_DATA) &&
        (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE ||
        (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMPLETE &&
        fdc->data.transfer_remaining == 0u && (fdc->data.pending_st0 & 0xf8u) == 0u &&
        fdc->data.pending_st1 == 0u && fdc->data.pending_st2 == 0u))) {
        ibmpc_hardware_chips_fdc8272_complete_dma_data(fdc);
        return;
    }
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, 0u);
    }
}

static lib_u8 ibmpc_hardware_chips_fdc8272_command_opcode(const ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 command)
{
    lib_u8 flags;
    lib_u8 opcode = command & 0x1fu;

    /* Intel Table 4 fixes the unused high bits for each command form. */
    switch (opcode) {
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_PERPENDICULAR:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_LOCK:
        if (fdc->model != IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR) return 0xffu;
        flags = opcode == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_LOCK ? 0x80u : 0u;
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DELETED_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_EQUAL:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_LOW_OR_EQUAL:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_HIGH_OR_EQUAL: flags = 0xe0u; break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DELETED_DATA: flags = 0xc0u; break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_TRACK: flags = 0x60u; break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_ID:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_FORMAT_TRACK: flags = 0x40u; break;
    default: flags = 0u; break;
    }
    return (command & 0xe0u & (lib_u8)~flags) == 0u ? opcode : 0xffu;
}

static lib_u8 ibmpc_hardware_chips_fdc8272_command_length(const ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 opcode)
{
    switch (ibmpc_hardware_chips_fdc8272_command_opcode(fdc, opcode)) {
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_PERPENDICULAR: return 2u;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY: return 3u;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_DRIVE_STATUS: return 2u;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_RECALIBRATE: return 2u;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_INTERRUPT: return 1u;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SEEK: return 3u;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_ID: return 2u;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DELETED_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DELETED_DATA:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_EQUAL:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_LOW_OR_EQUAL:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_HIGH_OR_EQUAL:
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_TRACK: return 9u;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_FORMAT_TRACK: return 6u;
    default: return 1u;
    }
}

static void ibmpc_hardware_chips_fdc8272_start_transfer(ibmpc_hardware_chips_fdc8272_device *fdc,
    ibmpc_hardware_chips_fdc8272_phase phase, lib_i32 deleted_data, lib_u8 scan_mode)
{
    lib_u8 size = ibmpc_hardware_chips_fdc8272_sector_size(fdc->data.cmd[5]);
    ibmpc_hardware_chips_fdc8272_track info = {0};
    fdc->data.selected_drive = fdc->data.cmd[1] & 0x03u;
    fdc->data.cylinder = fdc->data.cmd[2];
    fdc->data.head = fdc->data.cmd[3];
    fdc->data.sector = fdc->data.cmd[4];
    fdc->data.eot = fdc->data.cmd[6];
    fdc->data.byte_offset = 0u;
    fdc->data.transfer_expect_deleted = phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ &&
        deleted_data;
    fdc->data.transfer_write_deleted = phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE &&
        deleted_data;
    fdc->data.scan_mode = scan_mode;
    fdc->data.scan_sector_satisfies = LIB_TRUE;
    if (!ibmpc_hardware_chips_fdc8272_drive_ready(fdc)) {
        ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
        return;
    }
    if (size != 2u ||
        !ibmpc_hardware_chips_fdc8272_track_info(fdc, &info) || !info.id_readable ||
        fdc->data.head >= info.heads || fdc->data.sector == 0u ||
        fdc->data.sector > fdc->data.eot) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return;
    }
    /* Flat media IDs follow the physical track, not the command's C or PCN.
     * Intel 6-234: data commands do not perform an implied seek. */
    if (fdc->data.cylinder != info.cylinder) {
        fdc->data.cylinder = info.cylinder;
        fdc->data.pending_st2 |= IBMPC_HARDWARE_CHIPS_FDC8272_ST2_WRONG_CYLINDER;
        if (fdc->data.cylinder == 0xffu)
            fdc->data.pending_st2 |= IBMPC_HARDWARE_CHIPS_FDC8272_ST2_BAD_CYLINDER;
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return;
    }
    fdc->data.phase = phase;
    fdc->data.transfer_remaining = (lib_u32)((fdc->data.eot -
        fdc->data.sector) / ibmpc_hardware_chips_fdc8272_sector_step(fdc) + 1u) * 512u;
    if (fdc->data.head == 0u && (fdc->data.cmd[0] & 0x80u) != 0u &&
        (fdc->data.eot - fdc->data.sector) % ibmpc_hardware_chips_fdc8272_sector_step(fdc) == 0u)
        fdc->data.transfer_remaining += (lib_u32)((fdc->data.eot - 1u) /
            ibmpc_hardware_chips_fdc8272_sector_step(fdc) + 1u) * 512u;
    if (phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN) {
        fdc->data.pending_st2 |= IBMPC_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MATCH;
    }
    if ((phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN ||
        phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ) &&
        !ibmpc_hardware_chips_fdc8272_prepare_read_sector(fdc)) return;
    ibmpc_hardware_chips_fdc8272_start_service(fdc, fdc->data.elapsed_ticks);
    if (!fdc->data.flagNDMA) {
        ibmpc_hardware_chips_fdc8272_request_assert(fdc, fdc->data.elapsed_ticks);
    }
}

static void ibmpc_hardware_chips_fdc8272_start_read_track(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    ibmpc_hardware_chips_fdc8272_track info = {0};
    fdc->data.selected_drive = fdc->data.cmd[1] & 0x03u;
    fdc->data.cylinder = fdc->data.cmd[2];
    fdc->data.head = fdc->data.cmd[3];
    fdc->data.sector = fdc->data.cmd[4];
    fdc->data.eot = fdc->data.cmd[6];
    fdc->data.byte_offset = 0u;
    if (!ibmpc_hardware_chips_fdc8272_drive_ready(fdc)) {
        ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
        return;
    }
    if (ibmpc_hardware_chips_fdc8272_sector_size(fdc->data.cmd[5]) != 2u ||
        !ibmpc_hardware_chips_fdc8272_track_info(fdc, &info) || !info.id_readable ||
        fdc->data.head >= info.heads ||
        fdc->data.cylinder >= info.cylinders ||
        fdc->data.cylinder != info.cylinder ||
        fdc->data.sector != 1u ||
        fdc->data.eot == 0u || fdc->data.eot > info.sectors) {
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        return;
    }
    fdc->data.transfer_remaining = (lib_u32)
        fdc->data.eot * 512u;
    fdc->data.transfer_expect_deleted = LIB_FALSE;
    fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ;
    if (!ibmpc_hardware_chips_fdc8272_prepare_read_sector(fdc)) return;
    ibmpc_hardware_chips_fdc8272_start_service(fdc, fdc->data.elapsed_ticks);
    if (!fdc->data.flagNDMA) {
        ibmpc_hardware_chips_fdc8272_request_assert(fdc, fdc->data.elapsed_ticks);
    }
}

static lib_u8 ibmpc_hardware_chips_fdc8272_take_drive(lib_u8 *mask)
{
    lib_u8 drive = 0u;
    while ((*mask & (1u << drive)) == 0u) ++drive;
    *mask &= (lib_u8)~(1u << drive);
    return drive;
}

static void ibmpc_hardware_chips_fdc8272_sense_interrupt(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc->data.reset_sense_mask != 0u) {
        const lib_u8 drive = ibmpc_hardware_chips_fdc8272_take_drive(&fdc->data.reset_sense_mask);
        fdc->data.ret[0] = IBMPC_HARDWARE_CHIPS_FDC8272_ST0_READY_CHANGE | drive;
        fdc->data.ret[1] = fdc->data.pcn[drive];
        fdc->data.flagINTR = LIB_FALSE;
        ibmpc_hardware_chips_fdc8272_set_irq(fdc, LIB_FALSE);
    } else if (fdc->data.seek_result_count != 0u) {
        fdc->data.ret[0] = fdc->data.seek_result_st0[0u];
        fdc->data.ret[1] = fdc->data.seek_result_cylinder[0u];
        for (lib_u8 index = 1u; index < fdc->data.seek_result_count; ++index) {
            fdc->data.seek_result_st0[index - 1u] = fdc->data.seek_result_st0[index];
            fdc->data.seek_result_cylinder[index - 1u] = fdc->data.seek_result_cylinder[index];
        }
        --fdc->data.seek_result_count;
        ibmpc_hardware_chips_fdc8272_acknowledge_irq(fdc);
    } else if (fdc->data.ready_sense_mask != 0u) {
        const lib_u8 drive = ibmpc_hardware_chips_fdc8272_take_drive(&fdc->data.ready_sense_mask);
        fdc->data.ret[0] = IBMPC_HARDWARE_CHIPS_FDC8272_ST0_READY_CHANGE | drive |
            (fdc->data.observed_ready[drive] ? 0u : IBMPC_HARDWARE_CHIPS_FDC8272_ST0_NOT_READY);
        fdc->data.ret[1] = fdc->data.pcn[drive];
        ibmpc_hardware_chips_fdc8272_acknowledge_irq(fdc);
    } else {
        /* No pending cause: reference-model invalid-command result. */
        fdc->data.ret[0] = 0x80u;
        ibmpc_hardware_chips_fdc8272_result_phase(fdc, 1u);
        return;
    }
    ibmpc_hardware_chips_fdc8272_result_phase(fdc, 2u);
}

static void ibmpc_hardware_chips_fdc8272_execute(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    lib_u8 opcode = ibmpc_hardware_chips_fdc8272_command_opcode(fdc, fdc->data.cmd[0]);
    ibmpc_hardware_chips_fdc8272_track info = {0};
    lib_i32 media_ok;

    /* Intel requires SIS after seek/recalibrate completion. Until then no
     * new command may overwrite a result. While seeking, each unit has one
     * operation: reject a duplicate rather than replacing its target/deadline.
     * Together these admission rules bound outstanding results to four. */
    if ((opcode != IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_INTERRUPT &&
            fdc->data.seek_result_count != 0u) ||
        ((opcode == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SEEK ||
            opcode == IBMPC_HARDWARE_CHIPS_FDC8272_CMD_RECALIBRATE) &&
            (fdc->data.seek_pending_mask & (1u << (fdc->data.cmd[1] & 3u))))) {
        fdc->data.ret[0] = 0x80u;
        ibmpc_hardware_chips_fdc8272_result_phase(fdc, 1u);
        return;
    }

    /* A command that changes controller activity supersedes reset's stale
     * Sense Interrupt notifications.  Sense Interrupt itself is the sole
     * command allowed to drain them. */
    if (opcode != IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_INTERRUPT &&
        fdc->data.reset_sense_mask != 0u) {
        fdc->data.reset_sense_mask = 0u;
        fdc->data.reset_pending = LIB_FALSE;
        ibmpc_hardware_chips_fdc8272_set_irq(fdc, LIB_FALSE);
    }
    if (ibmpc_hardware_chips_fdc8272_wait_head_load(fdc, opcode)) return;
    switch (opcode) {
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_PERPENDICULAR:
        /* OW replaces drive bits; GAP/WGATE are written on every command. */
        fdc->data.perpendicular = (fdc->data.cmd[1] & 0x80u ?
            fdc->data.cmd[1] & 0x3cu : fdc->data.perpendicular & 0x3cu) |
            (fdc->data.cmd[1] & 3u);
        ibmpc_hardware_chips_fdc8272_command_phase(fdc);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_LOCK:
        fdc->data.locked = (fdc->data.cmd[0] & 0x80u) != 0u;
        fdc->data.ret[0] = fdc->data.locked ? 0x10u : 0u;
        ibmpc_hardware_chips_fdc8272_result_phase(fdc, 1u);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY:
        fdc->data.hut = fdc->data.cmd[1] & 0x0fu;
        fdc->data.srt = fdc->data.cmd[1] >> 4u;
        fdc->data.hlt = fdc->data.cmd[2] >> 1u;
        fdc->data.flagNDMA = (fdc->data.cmd[2] & 1u) != 0u;
        fdc->data.ready_poll_enabled = LIB_TRUE;
        ibmpc_hardware_chips_fdc8272_command_phase(fdc);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_DRIVE_STATUS:
        fdc->data.selected_drive = fdc->data.cmd[1] & 0x03u;
        fdc->data.head = (fdc->data.cmd[1] >> 2u) & 1u;
        {
            ibmpc_hardware_chips_fdc8272_pins pins = fdc->connect.sample(fdc->connect.context, fdc->data.selected_drive);
            fdc->data.st3 = (fdc->data.selected_drive & 3u) | (fdc->data.head << 2u) |
                (pins.write_protected ? 0x40u : 0u) | (pins.ready ? 0x20u : 0u) |
                (pins.two_sided ? 0x08u : 0u) | (pins.track_zero ? 0x10u : 0u) |
                (pins.fault ? 0x80u : 0u);
        }
        fdc->data.ret[0] = fdc->data.st3;
        ibmpc_hardware_chips_fdc8272_result_phase(fdc, 1u);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_RECALIBRATE:
        fdc->data.selected_drive = fdc->data.cmd[1] & 0x03u;
        fdc->data.head = 0u; fdc->data.sector = 1u;
        ibmpc_hardware_chips_fdc8272_begin_seek(fdc, 0u);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_INTERRUPT:
        ibmpc_hardware_chips_fdc8272_sense_interrupt(fdc);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SEEK:
        fdc->data.selected_drive = fdc->data.cmd[1] & 0x03u;
        fdc->data.head = (fdc->data.cmd[1] >> 2u) & 1u;
        fdc->data.sector = 1u;
        ibmpc_hardware_chips_fdc8272_begin_seek(fdc, fdc->data.cmd[2]);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_ID:
        fdc->data.selected_drive = fdc->data.cmd[1] & 0x03u;
        media_ok = ibmpc_hardware_chips_fdc8272_track_info(fdc, &info);
        fdc->data.cylinder = info.cylinder;
        fdc->data.head = (fdc->data.cmd[1] >> 2u) & 1u;
        if (!ibmpc_hardware_chips_fdc8272_drive_ready(fdc) || !media_ok) {
            ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
        } else if (!info.id_readable || info.sectors == 0u ||
            info.bytes_per_sector != 512u || fdc->data.head >= info.heads) {
            ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        } else {
            /* Flat sequential IDs have no rotational position: the first is 1. */
            fdc->data.sector = 1u;
            ibmpc_hardware_chips_fdc8272_set_result(fdc, (fdc->data.head & 1u) << 2u, 0u, 0u);
            ibmpc_hardware_chips_fdc8272_end_head_execution(fdc);
            ibmpc_hardware_chips_fdc8272_result_phase(fdc, 7u);
            ibmpc_hardware_chips_fdc8272_publish_terminal_result(fdc);
            ibmpc_hardware_chips_fdc8272_raise_irq(fdc);
        }
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DATA:
        ibmpc_hardware_chips_fdc8272_start_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ,
            LIB_FALSE, 0u);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_TRACK:
        ibmpc_hardware_chips_fdc8272_start_read_track(fdc);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DATA:
        ibmpc_hardware_chips_fdc8272_start_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE,
            LIB_FALSE, 0u);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_READ_DELETED_DATA:
        ibmpc_hardware_chips_fdc8272_start_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ,
            LIB_TRUE, 0u);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_WRITE_DELETED_DATA:
        ibmpc_hardware_chips_fdc8272_start_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE,
            LIB_TRUE, 0u);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_EQUAL:
        ibmpc_hardware_chips_fdc8272_start_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN,
            LIB_FALSE, IBMPC_HARDWARE_CHIPS_FDC8272_SCAN_EQUAL);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_LOW_OR_EQUAL:
        ibmpc_hardware_chips_fdc8272_start_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN,
            LIB_FALSE, IBMPC_HARDWARE_CHIPS_FDC8272_SCAN_LOW_OR_EQUAL);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SCAN_HIGH_OR_EQUAL:
        ibmpc_hardware_chips_fdc8272_start_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN,
            LIB_FALSE, IBMPC_HARDWARE_CHIPS_FDC8272_SCAN_HIGH_OR_EQUAL);
        break;
    case IBMPC_HARDWARE_CHIPS_FDC8272_CMD_FORMAT_TRACK:
        fdc->data.selected_drive = fdc->data.cmd[1] & 0x03u;
        media_ok = ibmpc_hardware_chips_fdc8272_track_info(fdc, &info);
        fdc->data.cylinder = info.cylinder;
        fdc->data.head = (fdc->data.cmd[1] >> 2u) & 1u;
        fdc->data.sector = 1u;
        fdc->data.eot = fdc->data.cmd[3];
        fdc->data.format_headers_remaining = fdc->data.cmd[3];
        fdc->data.format_id_index = 0u;
        if (!ibmpc_hardware_chips_fdc8272_drive_ready(fdc)) {
            ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
            break;
        }
        if (ibmpc_hardware_chips_fdc8272_sector_size(fdc->data.cmd[2]) != 2u ||
            fdc->data.eot == 0u ||
            !media_ok || !info.id_readable ||
            fdc->data.eot > info.sectors) {
            ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_NO_DATA);
        } else {
            fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT;
            ibmpc_hardware_chips_fdc8272_start_service(fdc, fdc->data.elapsed_ticks);
            if (!fdc->data.flagNDMA) {
                ibmpc_hardware_chips_fdc8272_request_assert(fdc, fdc->data.elapsed_ticks);
            }
        }
        break;
    default:
        fdc->data.ret[0] = 0x80u;
        ibmpc_hardware_chips_fdc8272_result_phase(fdc, 1u);
        break;
    }
}

static void ibmpc_hardware_chips_fdc8272_reset_controller(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    lib_u8 hut = fdc->data.hut, hlt = fdc->data.hlt, srt = fdc->data.srt;
    lib_bool ndma = fdc->data.flagNDMA;
    lib_u8 perpendicular = fdc->data.perpendicular & 0x3cu;
    lib_bool locked = fdc->data.locked;
    lib_u64 elapsed_ticks = fdc->data.elapsed_ticks;
    ibmpc_hardware_chips_fdc8272_cancel_execution(fdc);
    lib_memory_set(&fdc->data, 0u, sizeof(fdc->data));
    fdc->data.hut = hut;
    fdc->data.hlt = hlt;
    fdc->data.srt = srt;
    fdc->data.flagNDMA = ndma;
    fdc->data.perpendicular = perpendicular;
    fdc->data.locked = locked;
    fdc->data.elapsed_ticks = elapsed_ticks;
    ibmpc_hardware_chips_fdc8272_sample_ready(fdc);
    ibmpc_hardware_chips_fdc8272_command_phase(fdc);
}

static void ibmpc_hardware_chips_fdc8272_publish_due_reset(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc == LIB_NULL || !fdc->data.reset_pending ||
        fdc->data.elapsed_ticks < fdc->data.reset_due_tick) return;
    fdc->data.reset_pending = LIB_FALSE;
    if (fdc->data.reset_sense_mask != 0u) ibmpc_hardware_chips_fdc8272_raise_irq(fdc);
}

static void ibmpc_hardware_chips_fdc8272_schedule_reset_completion(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    /* Reset completion queues one Sense Interrupt Status result for every
     * controller drive select.  This is controller state, not a sample of
     * the board READY inputs: system firmware drains all four results even
     * when fewer mechanical drives are fitted. */
    fdc->data.reset_sense_mask = !(ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, 0u) ||
        ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, 1u) ||
        ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, 2u) ||
        ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, 3u)) ? 0u :
        (lib_u8)((1u << IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT) - 1u);
    fdc->data.reset_due_tick = ibmpc_hardware_chips_fdc8272_deadline(fdc->data.elapsed_ticks,
        fdc->timing.reset_ticks);
    fdc->data.reset_pending = fdc->data.reset_sense_mask != 0u;
    ibmpc_hardware_chips_fdc8272_publish_due_reset(fdc);
}

lib_u8 ibmpc_hardware_chips_fdc8272_read_status(const ibmpc_hardware_chips_fdc8272_device *fdc)
{
    return fdc == LIB_NULL ? 0u : ibmpc_hardware_chips_fdc8272_msr(fdc);
}

void ibmpc_hardware_chips_fdc8272_read_data(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 *io_byte)
{
    lib_u8 value;
    if (fdc == LIB_NULL || io_byte == LIB_NULL) return;
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_RESULT) {
        if (fdc->data.result_index == 0u && fdc->data.flagINTR &&
            (fdc->data.cmd[0] & 0x1fu) != IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_INTERRUPT &&
            (fdc->data.cmd[0] & 0x1fu) != IBMPC_HARDWARE_CHIPS_FDC8272_CMD_SENSE_DRIVE_STATUS) {
            ibmpc_hardware_chips_fdc8272_acknowledge_irq(fdc);
        }
        *io_byte = fdc->data.ret[fdc->data.result_index++];
        if (fdc->data.result_index >= fdc->data.result_length) ibmpc_hardware_chips_fdc8272_command_phase(fdc);
    } else if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ &&
        fdc->data.flagNDMA && !fdc->data.ndma_byte_gate_pending) {
        /* Zero-cadence logical callers may request the next byte without an
         * advance. Defer its address mark until that actual admission, not TC. */
        if (fdc->data.byte_offset == 0u && !ibmpc_hardware_chips_fdc8272_prepare_read_sector(fdc)) return;
        ibmpc_hardware_chips_fdc8272_acknowledge_irq(fdc);
        value = 0u;
        (void)ibmpc_hardware_chips_fdc8272_transfer_byte(fdc, &value, LIB_FALSE);
        ibmpc_hardware_chips_fdc8272_schedule_ndma_byte(fdc);
        ibmpc_hardware_chips_fdc8272_publish_ndma_request(fdc);
        *io_byte = value;
    }
}

void ibmpc_hardware_chips_fdc8272_write_data(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 byte)
{
    if (fdc == LIB_NULL) return;
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE && fdc->data.flagNDMA &&
        !fdc->data.ndma_byte_gate_pending) {
        ibmpc_hardware_chips_fdc8272_acknowledge_irq(fdc);
        (void)ibmpc_hardware_chips_fdc8272_transfer_byte(fdc, &byte, LIB_TRUE);
        ibmpc_hardware_chips_fdc8272_schedule_ndma_byte(fdc);
        ibmpc_hardware_chips_fdc8272_publish_ndma_request(fdc);
        return;
    }
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN && fdc->data.flagNDMA &&
        !fdc->data.ndma_byte_gate_pending) {
        if (fdc->data.byte_offset == 0u && !ibmpc_hardware_chips_fdc8272_prepare_read_sector(fdc)) return;
        ibmpc_hardware_chips_fdc8272_acknowledge_irq(fdc);
        ibmpc_hardware_chips_fdc8272_scan_byte(fdc, byte);
        ibmpc_hardware_chips_fdc8272_schedule_ndma_byte(fdc);
        ibmpc_hardware_chips_fdc8272_publish_ndma_request(fdc);
        return;
    }
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT && fdc->data.flagNDMA &&
        !fdc->data.ndma_byte_gate_pending) {
        ibmpc_hardware_chips_fdc8272_acknowledge_irq(fdc);
        ibmpc_hardware_chips_fdc8272_format_byte(fdc, byte);
        ibmpc_hardware_chips_fdc8272_schedule_ndma_byte(fdc);
        ibmpc_hardware_chips_fdc8272_publish_ndma_request(fdc);
        return;
    }
    if (fdc->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_COMMAND) return;
    if (fdc->data.command_index == 0u) {
        fdc->data.command_length = ibmpc_hardware_chips_fdc8272_command_length(
            fdc, byte);
    }
    if (fdc->data.command_index >= sizeof(fdc->data.cmd)) return;
    fdc->data.cmd[fdc->data.command_index++] = byte;
    if (fdc->data.command_index == fdc->data.command_length) {
        fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMMAND;
    }
}

void ibmpc_hardware_chips_fdc8272_reset(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc == LIB_NULL) return;
    ibmpc_hardware_chips_fdc8272_set_irq(fdc, LIB_FALSE);
    fdc->data.elapsed_ticks = 0u;
    ibmpc_hardware_chips_fdc8272_reset_controller(fdc);
    fdc->data.perpendicular = 0u;
    fdc->data.locked = LIB_FALSE;
    fdc->reset_released = LIB_FALSE;
}

static void ibmpc_hardware_chips_fdc8272_finish_seek(ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u8 drive, lib_u8 status)
{
    const lib_u8 index = fdc->data.seek_result_count++;
    fdc->data.seek_pending_mask &= (lib_u8)~(1u << drive);
    fdc->data.seek_result_st0[index] = status | IBMPC_HARDWARE_CHIPS_FDC8272_ST0_SEEK_END |
        fdc->data.seek_head[drive] | drive;
    fdc->data.seek_result_cylinder[index] = fdc->data.pcn[drive];
    ibmpc_hardware_chips_fdc8272_raise_irq(fdc);
}

static void ibmpc_hardware_chips_fdc8272_step_drive(ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u8 unit, lib_bool outward)
{
    fdc->connect.step(fdc->connect.context, unit, outward);
}

static void ibmpc_hardware_chips_fdc8272_advance_seeks(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc->data.seek_pending_mask == 0u) return;
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        if ((fdc->data.seek_pending_mask & (1u << drive)) &&
            !ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, drive)) {
            ibmpc_hardware_chips_fdc8272_finish_seek(fdc, drive,
                IBMPC_HARDWARE_CHIPS_FDC8272_ST0_ABNORMAL | IBMPC_HARDWARE_CHIPS_FDC8272_ST0_NOT_READY);
        }
    }
    for (;;) {
        lib_u8 next = IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT;
        lib_u64 due = LIB_UINT64_MAX;
        lib_bool complete;
        for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
            if ((fdc->data.seek_pending_mask & (1u << drive)) && fdc->data.seek_due_tick[drive] <=
                fdc->data.elapsed_ticks && (next == IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT ||
                fdc->data.seek_due_tick[drive] < due)) {
                next = drive;
                due = fdc->data.seek_due_tick[drive];
            }
        }
        if (next == IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT) return;
        complete = fdc->data.seek_recalibrate[next] ? ibmpc_hardware_chips_fdc8272_track_zero(fdc, next) :
            fdc->data.pcn[next] == fdc->data.seek_target[next];
        if (!complete) {
            const lib_bool outward = fdc->data.seek_recalibrate[next] ||
                fdc->data.pcn[next] > fdc->data.seek_target[next];
            ibmpc_hardware_chips_fdc8272_step_drive(fdc, next, outward);
            ++fdc->data.seek_steps[next];
            if (!fdc->data.seek_recalibrate[next]) {
                if (outward) --fdc->data.pcn[next];
                else ++fdc->data.pcn[next];
            }
            complete = fdc->data.seek_recalibrate[next] ? ibmpc_hardware_chips_fdc8272_track_zero(fdc, next) :
                fdc->data.pcn[next] == fdc->data.seek_target[next];
        }
        if (complete) ibmpc_hardware_chips_fdc8272_finish_seek(fdc, next, IBMPC_HARDWARE_CHIPS_FDC8272_ST0_NORMAL);
        else if (fdc->data.seek_recalibrate[next] && fdc->data.seek_steps[next] == 77u)
            ibmpc_hardware_chips_fdc8272_finish_seek(fdc, next,
                IBMPC_HARDWARE_CHIPS_FDC8272_ST0_ABNORMAL | IBMPC_HARDWARE_CHIPS_FDC8272_ST0_EQUIPMENT_CHECK);
        else fdc->data.seek_due_tick[next] = ibmpc_hardware_chips_fdc8272_deadline(due, ibmpc_hardware_chips_fdc8272_step_ticks(fdc));
    }
}

void ibmpc_hardware_chips_fdc8272_advance_at(ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u64 elapsed_ticks)
{
    if (fdc == LIB_NULL || elapsed_ticks < fdc->data.elapsed_ticks) return;
    fdc->data.elapsed_ticks = elapsed_ticks;
    if ((fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_COMMAND ||
         fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_RESULT) &&
        !fdc->data.reset_pending && fdc->data.seek_pending_mask == 0u &&
        fdc->data.head_unload_mask == 0u && !fdc->data.service_pending) return;
    ibmpc_hardware_chips_fdc8272_unload_due_heads(fdc);
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD &&
        (elapsed_ticks >= fdc->data.head_load_due_tick || !ibmpc_hardware_chips_fdc8272_drive_ready(fdc)))
        fdc->data.phase = IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMMAND;
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMMAND) {
        ibmpc_hardware_chips_fdc8272_execute(fdc);
    } else if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMPLETE) {
        ibmpc_hardware_chips_fdc8272_set_result(fdc, fdc->data.pending_st0,
            fdc->data.pending_st1, fdc->data.pending_st2);
        ibmpc_hardware_chips_fdc8272_result_phase(fdc, 7u);
        ibmpc_hardware_chips_fdc8272_publish_terminal_result(fdc);
        ibmpc_hardware_chips_fdc8272_raise_irq(fdc);
    }
    ibmpc_hardware_chips_fdc8272_publish_due_reset(fdc);
    if (ibmpc_hardware_chips_fdc8272_execution_active(fdc) && !ibmpc_hardware_chips_fdc8272_drive_ready(fdc))
        ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
    ibmpc_hardware_chips_fdc8272_advance_seeks(fdc);
    ibmpc_hardware_chips_fdc8272_publish_due_dma_byte(fdc);
    ibmpc_hardware_chips_fdc8272_publish_due_ndma_byte(fdc);
    ibmpc_hardware_chips_fdc8272_publish_ndma_request(fdc);
    if (fdc->data.service_pending && elapsed_ticks >= fdc->data.service_due_tick)
        ibmpc_hardware_chips_fdc8272_complete_transfer(fdc, IBMPC_HARDWARE_CHIPS_FDC8272_ST1_OVERRUN);
}

lib_bool ibmpc_hardware_chips_fdc8272_dma_byte_active(const ibmpc_hardware_chips_fdc8272_device *fdc, lib_u64 tick)
{
    if (fdc == LIB_NULL || fdc->irq || fdc->data.flagINTR || fdc->data.flagNDMA ||
        !fdc->data.transfer_remaining || fdc->data.reset_pending ||
        fdc->data.seek_pending_mask || fdc->data.head_unload_mask) return LIB_FALSE;
    if (fdc->data.service_pending && fdc->data.service_due_tick <= tick) return LIB_FALSE;
    /* The DMA controller can still own the bus after dropping DRQ. */
    return fdc->drq || (fdc->data.dma_byte_gate_pending && tick <= fdc->data.next_dma_byte_tick);
}

lib_status ibmpc_hardware_chips_fdc8272_next_due_tick(const ibmpc_hardware_chips_fdc8272_device *fdc,
    lib_u64 *out_due_tick)
{
    lib_u64 due_tick = LIB_UINT64_MAX;
    lib_u8 drive;
    lib_bool pending;

    if (fdc == LIB_NULL || out_due_tick == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMMAND ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMPLETE) {
        *out_due_tick = fdc->data.elapsed_ticks;
        return LIB_STATUS_OK;
    }
    pending = fdc->data.reset_pending || fdc->data.dma_byte_gate_pending ||
        fdc->data.ndma_byte_gate_pending || fdc->data.service_pending ||
        fdc->data.head_unload_mask != 0u || fdc->data.seek_pending_mask != 0u ||
        fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD;
    if (!pending) return LIB_STATUS_INVALID_STATE;
    if (fdc->data.phase == IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD)
        due_tick = fdc->data.head_load_due_tick;
    if (fdc->data.reset_pending && fdc->data.reset_due_tick < due_tick) {
        due_tick = fdc->data.reset_due_tick;
    }
    for (drive = 0u; (fdc->data.head_unload_mask | fdc->data.seek_pending_mask) != 0u &&
            drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        if ((fdc->data.head_unload_mask & (1u << drive)) != 0u &&
            fdc->data.head_unload_due_tick[drive] < due_tick)
            due_tick = fdc->data.head_unload_due_tick[drive];
        if ((fdc->data.seek_pending_mask & (1u << drive)) && fdc->data.seek_due_tick[drive] < due_tick) {
            due_tick = fdc->data.seek_due_tick[drive];
        }
    }
    if (fdc->data.dma_byte_gate_pending && fdc->data.next_dma_byte_tick < due_tick) {
        due_tick = fdc->data.next_dma_byte_tick;
    }
    if (fdc->data.ndma_byte_gate_pending && fdc->data.next_ndma_byte_tick < due_tick) {
        due_tick = fdc->data.next_ndma_byte_tick;
    }
    if (fdc->data.service_pending && fdc->data.service_due_tick < due_tick)
        due_tick = fdc->data.service_due_tick;
    *out_due_tick = due_tick;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_fdc8272_poll_ready(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc == LIB_NULL) return;
    for (lib_u8 drive = 0u; drive < IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT; ++drive) {
        lib_bool ready = ibmpc_hardware_chips_fdc8272_drive_status_ready(fdc, drive);
        if (fdc->data.ready_poll_enabled && ready != fdc->data.observed_ready[drive] &&
            (fdc->data.ready_sense_mask & (1u << drive)) == 0u) {
            fdc->data.observed_ready[drive] = ready;
            fdc->data.ready_sense_mask |= (lib_u8)(1u << drive);
            ibmpc_hardware_chips_fdc8272_raise_irq(fdc);
        }
    }
}

void ibmpc_hardware_chips_fdc8272_refresh(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc == LIB_NULL) return;
    if (fdc->reset_released && ibmpc_hardware_chips_fdc8272_execution_active(fdc) &&
        !ibmpc_hardware_chips_fdc8272_drive_ready(fdc)) ibmpc_hardware_chips_fdc8272_complete_missing_input(fdc);
    fdc->connect.irq(fdc->connect.context, fdc->irq);
    fdc->connect.drq(fdc->connect.context, fdc->drq);
}

lib_status ibmpc_hardware_chips_fdc8272_set_timing(ibmpc_hardware_chips_fdc8272_device *fdc, const ibmpc_hardware_chips_fdc8272_timing *timing)
{
    if (fdc == LIB_NULL || timing == LIB_NULL || timing->step_denominator == 0u ||
        timing->step_numerator > LIB_UINT64_MAX / 16u) return LIB_STATUS_INVALID_ARGUMENT;
    fdc->timing = *timing;
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_fdc8272_create(ibmpc_hardware_chips_fdc8272_model model, const ibmpc_hardware_chips_fdc8272_connection *connection,
    const ibmpc_hardware_chips_fdc8272_timing *timing, ibmpc_hardware_chips_fdc8272_device **out_fdc)
{
    ibmpc_hardware_chips_fdc8272_device *fdc;
    lib_status status;
    if (out_fdc == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_fdc = LIB_NULL;
    if ((model != IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_8272A && model != IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR) ||
        connection == LIB_NULL || connection->sample == LIB_NULL ||
        connection->step == LIB_NULL || connection->track == LIB_NULL ||
        connection->read == LIB_NULL || connection->write == LIB_NULL ||
        connection->read_mark == LIB_NULL || connection->write_mark == LIB_NULL ||
        connection->format == LIB_NULL || connection->irq == LIB_NULL ||
        connection->drq == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    fdc = lib_allocate_zero(1u, sizeof(*fdc));
    if (fdc == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = ibmpc_hardware_chips_fdc8272_set_timing(fdc, timing);
    if (status != LIB_STATUS_OK) {
        lib_release(fdc);
        return status;
    }
    fdc->model = model;
    fdc->connect = *connection;
    ibmpc_hardware_chips_fdc8272_sample_ready(fdc);
    ibmpc_hardware_chips_fdc8272_command_phase(fdc);
    *out_fdc = fdc;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_fdc8272_set_reset(ibmpc_hardware_chips_fdc8272_device *fdc, lib_bool released)
{
    lib_bool old;
    if (fdc == LIB_NULL) return;
    old = fdc->reset_released;
    if (!released || !old) {
        ibmpc_hardware_chips_fdc8272_set_irq(fdc, LIB_FALSE);
        ibmpc_hardware_chips_fdc8272_reset_controller(fdc);
    }
    fdc->reset_released = released;
    if (released && !old) ibmpc_hardware_chips_fdc8272_schedule_reset_completion(fdc);
}

void ibmpc_hardware_chips_fdc8272_destroy(ibmpc_hardware_chips_fdc8272_device *fdc)
{
    if (fdc == LIB_NULL) return;
    ibmpc_hardware_chips_fdc8272_deassert_dma(fdc);
    ibmpc_hardware_chips_fdc8272_set_irq(fdc, LIB_FALSE);
    lib_release(fdc);
}

lib_status ibmpc_hardware_chips_fdc8272_capture(const ibmpc_hardware_chips_fdc8272_device *fdc, ibmpc_hardware_chips_fdc8272_observation *out_observation)
{
    if (fdc == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_observation = (ibmpc_hardware_chips_fdc8272_observation) {
        .elapsed_ticks = fdc->data.elapsed_ticks,
        .reset_due_tick = fdc->data.reset_due_tick,
        .next_dma_byte_tick = fdc->data.next_dma_byte_tick,
        .transfer_remaining = fdc->data.transfer_remaining,
        .cylinder = fdc->data.cylinder, .head = fdc->data.head,
        .sector = fdc->data.sector, .eot = fdc->data.eot,
        .phase = (lib_u8)fdc->data.phase, .msr = ibmpc_hardware_chips_fdc8272_msr(fdc),
        .command_index = fdc->data.command_index,
        .result_length = fdc->data.result_length, .result_index = fdc->data.result_index,
        .st0 = fdc->data.st0, .st1 = fdc->data.st1,
        .st2 = fdc->data.st2, .st3 = fdc->data.st3,
        .reset_sense_mask = fdc->data.reset_sense_mask,
        .seek_result_count = fdc->data.seek_result_count,
        .reset_pending = fdc->data.reset_pending,
        .dma_byte_gate_pending = fdc->data.dma_byte_gate_pending,
        .interrupt_pending = fdc->data.flagINTR,
        .irq = fdc->irq, .drq = fdc->drq
    };
    lib_memory_copy(out_observation->command, fdc->data.cmd, sizeof(out_observation->command));
    lib_memory_copy(out_observation->result, fdc->data.ret, sizeof(out_observation->result));
    lib_memory_copy(out_observation->pcn, fdc->data.pcn, sizeof(out_observation->pcn));
    return LIB_STATUS_OK;
}
