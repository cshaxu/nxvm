/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_FDC8272_FDC8272_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_FDC8272_FDC8272_INTERFACE_H
#include "lib/types/scalar_interface.h"

#define NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT 4u
typedef struct nxvm_hardware_chips_fdc8272_device nxvm_hardware_chips_fdc8272_device;

typedef enum nxvm_hardware_chips_fdc8272_model {
    NXVM_HARDWARE_CHIPS_FDC8272_MODEL_8272A,
    /* Selected enhanced configuration commands; not a FIFO/flux model. */
    NXVM_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR
} nxvm_hardware_chips_fdc8272_model;

typedef struct nxvm_hardware_chips_fdc8272_pins {
    lib_bool ready;
    lib_bool track_zero;
    lib_bool write_protected;
    lib_bool two_sided;
    lib_bool fault;
    /* The connected recording channel can supply data; distinct from READY. */
    lib_bool data_available;
} nxvm_hardware_chips_fdc8272_pins;

typedef struct nxvm_hardware_chips_fdc8272_track {
    lib_u16 cylinder;
    lib_u16 cylinders;
    lib_u16 heads;
    lib_u16 sectors;
    lib_u16 bytes_per_sector;
    lib_bool id_readable;
} nxvm_hardware_chips_fdc8272_track;

typedef struct nxvm_hardware_chips_fdc8272_record {
    lib_u16 cylinder;
    lib_u16 head;
    lib_u16 sector;
    lib_u16 offset;
} nxvm_hardware_chips_fdc8272_record;

typedef enum nxvm_hardware_chips_fdc8272_record_result {
    NXVM_HARDWARE_CHIPS_FDC8272_RECORD_OK,
    NXVM_HARDWARE_CHIPS_FDC8272_RECORD_ABSENT,
    NXVM_HARDWARE_CHIPS_FDC8272_RECORD_PROTECTED,
    NXVM_HARDWARE_CHIPS_FDC8272_RECORD_FAILURE
} nxvm_hardware_chips_fdc8272_record_result;

/* All values use the caller's monotonic guest axis. Step duration is
 * ceil((16-SRT)*step_numerator/step_denominator). Zero byte duration retains
 * the qualified logical next-progression DMA gate, not a physical claim. */
typedef struct nxvm_hardware_chips_fdc8272_timing {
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
} nxvm_hardware_chips_fdc8272_timing;

typedef struct nxvm_hardware_chips_fdc8272_terminal {
    lib_u8 command;
    lib_u8 drive;
    lib_u8 result[7];
    lib_bool successful;
} nxvm_hardware_chips_fdc8272_terminal;

/* Copied diagnostics for observers, never an execution or mutation handle. */
typedef struct nxvm_hardware_chips_fdc8272_observation {
    lib_u64 elapsed_ticks;
    lib_u64 reset_due_tick;
    lib_u64 next_dma_byte_tick;
    lib_u32 transfer_remaining;
    lib_u16 cylinder, head, sector, eot;
    lib_u8 phase, msr;
    lib_u8 command[9], result[7];
    lib_u8 pcn[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 command_index, result_length, result_index;
    lib_u8 st0, st1, st2, st3;
    lib_u8 reset_sense_mask, seek_result_count;
    lib_bool reset_pending, dma_byte_gate_pending, interrupt_pending;
    lib_bool irq, drq;
} nxvm_hardware_chips_fdc8272_observation;

/* Unit is the chip's US output. The board resolves it against its select
 * wiring. Track succeeds when record bounds are available; id_readable says
 * whether the selected channel can read an ID at command entry. A failed
 * query leaves zero bounds and may retain the physical cylinder for status.
 * No media handle or image offset crosses this contract.
 * Providers execute synchronously on the sole owner; no reentrant chip calls.
 * Every callback/context remains valid until after destroy. */
typedef struct nxvm_hardware_chips_fdc8272_connection {
    nxvm_hardware_chips_fdc8272_pins (*sample)(void *context, lib_u8 unit);
    void (*step)(void *context, lib_u8 unit, lib_bool outward);
    lib_bool (*track)(void *context, lib_u8 unit, lib_bool mfm,
        nxvm_hardware_chips_fdc8272_track *out_track);
    nxvm_hardware_chips_fdc8272_record_result (*read)(void *context, lib_u8 unit,
        const nxvm_hardware_chips_fdc8272_record *record, lib_u8 *out_byte);
    nxvm_hardware_chips_fdc8272_record_result (*write)(void *context, lib_u8 unit,
        const nxvm_hardware_chips_fdc8272_record *record, lib_u8 byte);
    nxvm_hardware_chips_fdc8272_record_result (*read_mark)(void *context, lib_u8 unit,
        const nxvm_hardware_chips_fdc8272_record *record, lib_bool *out_deleted);
    nxvm_hardware_chips_fdc8272_record_result (*write_mark)(void *context, lib_u8 unit,
        const nxvm_hardware_chips_fdc8272_record *record, lib_bool deleted);
    nxvm_hardware_chips_fdc8272_record_result (*format)(void *context, lib_u8 unit,
        const nxvm_hardware_chips_fdc8272_record *record, lib_u8 fill);
    void (*irq)(void *context, lib_bool asserted);
    void (*drq)(void *context, lib_bool asserted);
    void (*terminal)(void *context, const nxvm_hardware_chips_fdc8272_terminal *result);
    void *context;
} nxvm_hardware_chips_fdc8272_connection;

lib_status nxvm_hardware_chips_fdc8272_create(nxvm_hardware_chips_fdc8272_model model, const nxvm_hardware_chips_fdc8272_connection *connection,
    const nxvm_hardware_chips_fdc8272_timing *timing, nxvm_hardware_chips_fdc8272_device **out_fdc);
void nxvm_hardware_chips_fdc8272_destroy(nxvm_hardware_chips_fdc8272_device *fdc);
void nxvm_hardware_chips_fdc8272_reset(nxvm_hardware_chips_fdc8272_device *fdc);
void nxvm_hardware_chips_fdc8272_set_reset(nxvm_hardware_chips_fdc8272_device *fdc, lib_bool released);
lib_status nxvm_hardware_chips_fdc8272_set_timing(nxvm_hardware_chips_fdc8272_device *fdc, const nxvm_hardware_chips_fdc8272_timing *timing);
lib_u8 nxvm_hardware_chips_fdc8272_read_status(const nxvm_hardware_chips_fdc8272_device *fdc);
/* Unavailable reads leave *io_byte unchanged. */
void nxvm_hardware_chips_fdc8272_read_data(nxvm_hardware_chips_fdc8272_device *fdc, lib_u8 *io_byte);
void nxvm_hardware_chips_fdc8272_write_data(nxvm_hardware_chips_fdc8272_device *fdc, lib_u8 byte);
void nxvm_hardware_chips_fdc8272_dma_read(nxvm_hardware_chips_fdc8272_device *fdc, lib_u8 *io_byte);
void nxvm_hardware_chips_fdc8272_dma_write(nxvm_hardware_chips_fdc8272_device *fdc, lib_u8 byte);
void nxvm_hardware_chips_fdc8272_terminal_count(nxvm_hardware_chips_fdc8272_device *fdc);
/* Resample transfer inputs and republish native IRQ/DRQ levels. Board-owned
 * output gates do not cancel chip causes or restart its service deadlines. */
void nxvm_hardware_chips_fdc8272_refresh(nxvm_hardware_chips_fdc8272_device *fdc);
/* Sample READY transitions into SIS causes; distinct from transfer-input
 * refresh, which aborts unavailable records without manufacturing a poll. */
void nxvm_hardware_chips_fdc8272_poll_ready(nxvm_hardware_chips_fdc8272_device *fdc);
void nxvm_hardware_chips_fdc8272_advance_at(nxvm_hardware_chips_fdc8272_device *fdc, lib_u64 now);
/* OK includes due-now; INVALID_STATE means no pending event. */
lib_bool nxvm_hardware_chips_fdc8272_dma_byte_active(const nxvm_hardware_chips_fdc8272_device *fdc, lib_u64 tick);
lib_status nxvm_hardware_chips_fdc8272_next_due_tick(const nxvm_hardware_chips_fdc8272_device *fdc, lib_u64 *out_tick);
lib_status nxvm_hardware_chips_fdc8272_capture(const nxvm_hardware_chips_fdc8272_device *fdc, nxvm_hardware_chips_fdc8272_observation *out_observation);
#endif
