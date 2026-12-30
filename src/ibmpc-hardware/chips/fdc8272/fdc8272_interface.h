/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_FDC8272_FDC8272_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_FDC8272_FDC8272_INTERFACE_H
#include "lib/types/scalar_interface.h"

#define IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT 4u
typedef struct ibmpc_hardware_chips_fdc8272_device ibmpc_hardware_chips_fdc8272_device;

typedef enum ibmpc_hardware_chips_fdc8272_model {
    IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_8272A,
    /* Selected enhanced configuration commands; not a FIFO/flux model. */
    IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR
} ibmpc_hardware_chips_fdc8272_model;

typedef struct ibmpc_hardware_chips_fdc8272_pins {
    lib_bool ready;
    lib_bool track_zero;
    lib_bool write_protected;
    lib_bool two_sided;
    lib_bool fault;
    /* The connected recording channel can supply data; distinct from READY. */
    lib_bool data_available;
} ibmpc_hardware_chips_fdc8272_pins;

typedef struct ibmpc_hardware_chips_fdc8272_track {
    lib_u16 cylinder;
    lib_u16 cylinders;
    lib_u16 heads;
    lib_u16 sectors;
    lib_u16 bytes_per_sector;
    lib_bool id_readable;
} ibmpc_hardware_chips_fdc8272_track;

typedef struct ibmpc_hardware_chips_fdc8272_record {
    lib_u16 cylinder;
    lib_u16 head;
    lib_u16 sector;
    lib_u16 offset;
} ibmpc_hardware_chips_fdc8272_record;

typedef enum ibmpc_hardware_chips_fdc8272_record_result {
    IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_OK,
    IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT,
    IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_PROTECTED,
    IBMPC_HARDWARE_CHIPS_FDC8272_RECORD_FAILURE
} ibmpc_hardware_chips_fdc8272_record_result;

/* All values use the caller's monotonic guest axis. Step duration is
 * ceil((16-SRT)*step_numerator/step_denominator). Zero byte duration retains
 * the qualified logical next-progression DMA gate, not a physical claim. */
typedef struct ibmpc_hardware_chips_fdc8272_timing {
    lib_u64 reset_ticks;
    lib_u64 step_numerator;
    lib_u64 step_denominator;
    lib_u64 fm_byte_ticks;
    lib_u64 mfm_byte_ticks;
    /* Outstanding-byte service limits, distinct from byte cadence.
     * Zero retains a logical model without a physical overrun deadline. */
    lib_u64 fm_read_service_ticks;
    lib_u64 mfm_read_service_ticks;
    lib_u64 fm_write_service_ticks;
    lib_u64 mfm_write_service_ticks;
} ibmpc_hardware_chips_fdc8272_timing;

typedef struct ibmpc_hardware_chips_fdc8272_terminal {
    lib_u8 command;
    lib_u8 drive;
    lib_u8 result[7];
    lib_bool successful;
} ibmpc_hardware_chips_fdc8272_terminal;

/* Copied diagnostics for observers, never an execution or mutation handle. */
typedef struct ibmpc_hardware_chips_fdc8272_observation {
    lib_u64 elapsed_ticks;
    lib_u64 reset_due_tick;
    lib_u64 next_dma_byte_tick;
    lib_u32 transfer_remaining;
    lib_u16 cylinder, head, sector, eot;
    lib_u8 phase, msr;
    lib_u8 command[9], result[7];
    lib_u8 pcn[IBMPC_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 command_index, result_length, result_index;
    lib_u8 st0, st1, st2, st3;
    lib_u8 reset_sense_mask, seek_result_count;
    lib_bool reset_pending, dma_byte_gate_pending, interrupt_pending;
    lib_bool irq, drq;
} ibmpc_hardware_chips_fdc8272_observation;

/* Unit is the chip's US output. The board resolves it against its select
 * wiring. Track succeeds when record bounds are available; id_readable says
 * whether the selected channel can read an ID at command entry. A failed
 * query leaves zero bounds and may retain the physical cylinder for status.
 * No media handle or image offset crosses this contract.
 * Providers execute synchronously on the sole owner; no reentrant chip calls.
 * Every callback/context remains valid until after destroy. */
typedef struct ibmpc_hardware_chips_fdc8272_connection {
    ibmpc_hardware_chips_fdc8272_pins (*sample)(void *context, lib_u8 unit);
    void (*step)(void *context, lib_u8 unit, lib_bool outward);
    lib_bool (*track)(void *context, lib_u8 unit, lib_bool mfm,
        ibmpc_hardware_chips_fdc8272_track *out_track);
    ibmpc_hardware_chips_fdc8272_record_result (*read)(void *context, lib_u8 unit,
        const ibmpc_hardware_chips_fdc8272_record *record, lib_u8 *out_byte);
    ibmpc_hardware_chips_fdc8272_record_result (*write)(void *context, lib_u8 unit,
        const ibmpc_hardware_chips_fdc8272_record *record, lib_u8 byte);
    ibmpc_hardware_chips_fdc8272_record_result (*read_mark)(void *context, lib_u8 unit,
        const ibmpc_hardware_chips_fdc8272_record *record, lib_bool *out_deleted);
    ibmpc_hardware_chips_fdc8272_record_result (*write_mark)(void *context, lib_u8 unit,
        const ibmpc_hardware_chips_fdc8272_record *record, lib_bool deleted);
    ibmpc_hardware_chips_fdc8272_record_result (*format)(void *context, lib_u8 unit,
        const ibmpc_hardware_chips_fdc8272_record *record, lib_u8 fill);
    void (*irq)(void *context, lib_bool asserted);
    void (*drq)(void *context, lib_bool asserted);
    void (*terminal)(void *context, const ibmpc_hardware_chips_fdc8272_terminal *result);
    void *context;
} ibmpc_hardware_chips_fdc8272_connection;

lib_status ibmpc_hardware_chips_fdc8272_create(ibmpc_hardware_chips_fdc8272_model model, const ibmpc_hardware_chips_fdc8272_connection *connection,
    const ibmpc_hardware_chips_fdc8272_timing *timing, ibmpc_hardware_chips_fdc8272_device **out_fdc);
void ibmpc_hardware_chips_fdc8272_destroy(ibmpc_hardware_chips_fdc8272_device *fdc);
void ibmpc_hardware_chips_fdc8272_reset(ibmpc_hardware_chips_fdc8272_device *fdc);
void ibmpc_hardware_chips_fdc8272_set_reset(ibmpc_hardware_chips_fdc8272_device *fdc, lib_bool released);
lib_status ibmpc_hardware_chips_fdc8272_set_timing(ibmpc_hardware_chips_fdc8272_device *fdc, const ibmpc_hardware_chips_fdc8272_timing *timing);
lib_u8 ibmpc_hardware_chips_fdc8272_read_status(const ibmpc_hardware_chips_fdc8272_device *fdc);
/* Unavailable reads leave *io_byte unchanged. */
void ibmpc_hardware_chips_fdc8272_read_data(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 *io_byte);
void ibmpc_hardware_chips_fdc8272_write_data(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 byte);
void ibmpc_hardware_chips_fdc8272_dma_read(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 *io_byte);
void ibmpc_hardware_chips_fdc8272_dma_write(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u8 byte);
void ibmpc_hardware_chips_fdc8272_terminal_count(ibmpc_hardware_chips_fdc8272_device *fdc);
/* Resample transfer inputs and republish native IRQ/DRQ levels. Board-owned
 * output gates do not cancel chip causes or restart its service deadlines. */
void ibmpc_hardware_chips_fdc8272_refresh(ibmpc_hardware_chips_fdc8272_device *fdc);
/* Sample READY transitions into SIS causes; distinct from transfer-input
 * refresh, which aborts unavailable records without manufacturing a poll. */
void ibmpc_hardware_chips_fdc8272_poll_ready(ibmpc_hardware_chips_fdc8272_device *fdc);
void ibmpc_hardware_chips_fdc8272_advance_at(ibmpc_hardware_chips_fdc8272_device *fdc, lib_u64 now);
/* OK includes due-now; INVALID_STATE means no pending event. */
lib_bool ibmpc_hardware_chips_fdc8272_dma_byte_active(const ibmpc_hardware_chips_fdc8272_device *fdc, lib_u64 tick);
lib_status ibmpc_hardware_chips_fdc8272_next_due_tick(const ibmpc_hardware_chips_fdc8272_device *fdc, lib_u64 *out_tick);
lib_status ibmpc_hardware_chips_fdc8272_capture(const ibmpc_hardware_chips_fdc8272_device *fdc, ibmpc_hardware_chips_fdc8272_observation *out_observation);
#endif
