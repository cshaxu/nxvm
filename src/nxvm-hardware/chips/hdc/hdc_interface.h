/* Copyright 2012-2026 Neko. */
#ifndef X86_HDC_INTERFACE_H
#define X86_HDC_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct x86_hdc x86_hdc;
#define X86_HDC_STATUS_ERR 0x01u
#define X86_HDC_STATUS_DRQ 0x08u
#define X86_HDC_STATUS_DSC 0x10u
#define X86_HDC_STATUS_DRDY 0x40u
#define X86_HDC_STATUS_BSY 0x80u

#define X86_HDC_ERROR_ABORT 0x04u
#define X86_HDC_ERROR_ID_NOT_FOUND 0x10u
#define X86_HDC_ERROR_DIAGNOSTIC_OK 0x01u

#define X86_HDC_DEVICE_CONTROL_NIEN 0x02u
#define X86_HDC_DEVICE_CONTROL_SRST 0x04u

typedef enum x86_hdc_phase {
    X86_HDC_PHASE_IDLE,
    X86_HDC_PHASE_PENDING_COMMAND,
    X86_HDC_PHASE_DATA_READ,
    X86_HDC_PHASE_DATA_WRITE,
    X86_HDC_PHASE_PENDING_READ_SECTOR,
    X86_HDC_PHASE_PENDING_WRITE_SECTOR,
    X86_HDC_PHASE_ATA_DMA
} x86_hdc_phase;

typedef enum x86_xebec_phase {
    X86_XEBEC_PHASE_IDLE,
    X86_XEBEC_PHASE_DCB,
    X86_XEBEC_PHASE_INITIALIZE,
    X86_XEBEC_PHASE_PENDING_COMMAND,
    X86_XEBEC_PHASE_RESPONSE,
    X86_XEBEC_PHASE_DMA_READ,
    X86_XEBEC_PHASE_DMA_WRITE
} x86_xebec_phase;
typedef enum x86_hdc_protocol {
    X86_HDC_PROTOCOL_ATA_PIO,
    X86_HDC_PROTOCOL_IBM_WD1003_ST506,
    X86_HDC_PROTOCOL_XEBEC_XT
} x86_hdc_protocol;

typedef enum x86_hdc_register {
    X86_HDC_REGISTER_DATA,
    X86_HDC_REGISTER_ERROR_FEATURES,
    X86_HDC_REGISTER_SECTOR_COUNT,
    X86_HDC_REGISTER_SECTOR_NUMBER,
    X86_HDC_REGISTER_CYLINDER_LOW,
    X86_HDC_REGISTER_CYLINDER_HIGH,
    X86_HDC_REGISTER_DRIVE_HEAD,
    X86_HDC_REGISTER_STATUS_COMMAND,
    X86_HDC_REGISTER_CONTROL,
    X86_HDC_REGISTER_XEBEC_RESET,
    X86_HDC_REGISTER_XEBEC_SELECT,
    X86_HDC_REGISTER_XEBEC_MASK
} x86_hdc_register;

typedef struct x86_hdc_geometry {
    lib_u64 logical_sector_count;
    lib_u32 bytes_per_sector;
    lib_u32 cylinders, heads, sectors_per_track;
} x86_hdc_geometry;

typedef struct x86_hdc_medium {
    x86_hdc_geometry geometry;
    lib_bool present, read_only, geometry_known;
} x86_hdc_medium;

typedef enum x86_hdc_record_result {
    X86_HDC_RECORD_OK,
    X86_HDC_RECORD_ABSENT,
    X86_HDC_RECORD_RANGE,
    X86_HDC_RECORD_PROTECTED,
    X86_HDC_RECORD_FAILURE,
    X86_HDC_RECORD_BAD_TRACK
} x86_hdc_record_result;

typedef struct x86_hdc_record {
    lib_u8 data[512];
    lib_u8 ecc[4];
    lib_bool ecc_present;
} x86_hdc_record;

/* Zero-based logical IDs in physical order, not a raw on-disk byte encoding.
 * The installed medium owns successful format metadata across chip reset. */
typedef struct x86_hdc_track {
    lib_u64 first_sector;
    lib_u32 sector_count;
    lib_u8 ids[256];
    lib_bool bad[256];
    lib_u8 fill;
    lib_bool fill_payload;
} x86_hdc_track;

typedef struct x86_hdc_extension x86_hdc_extension;
extern const x86_hdc_extension x86_hdc_xebec;
extern const x86_hdc_extension x86_hdc_wd1003;

typedef struct x86_hdc_config {
    x86_hdc_protocol protocol;
    const x86_hdc_extension *extension;
    lib_bool lba28_supported;
    lib_u32 command_ticks, next_sector_ticks;
    lib_u32 step_ticks[16];
    x86_hdc_geometry xebec_geometry;
    /* Initial ATA cylinder latch values on hardware reset. SRST uses zero. */
    lib_u8 ata_power_on_cylinder_low, ata_power_on_cylinder_high;
    lib_bool ata_dma;
    /* Opt in only for synchronous media with no volatile device write cache. */
    lib_bool lba48_supported;
    /* Due-now ATA sector reads while interrupt delivery is disabled. */
    lib_bool immediate_polled_read;
} x86_hdc_config;

/* Unit is the controller's drive selection, not a registry or file identity.
 * Read/write transfer one copied record; unavailable ECC stays explicit.
 * Only successful reads publish record bytes. Failed queries leave no
 * usable geometry. All callbacks are synchronous, non-reentrant and borrowed
 * until destroy completes; one execution owner calls this component.
 * IRQ/DRQ are level outputs, including withdrawal on reset/destruction.
 * Missing query means unavailable media; missing read/write fails that
 * transfer. A missing signal callback leaves that output unconnected. */
typedef struct x86_hdc_connection {
    x86_hdc_record_result (*query)(void *context, lib_u8 unit, x86_hdc_medium *out_medium);
    x86_hdc_record_result (*read)(void *context, lib_u8 unit, lib_u64 sector, x86_hdc_record *record);
    x86_hdc_record_result (*write)(void *context, lib_u8 unit, lib_u64 sector, const x86_hdc_record *record);
    void (*irq)(void *context, lib_bool asserted);
    void (*drq)(void *context, lib_bool asserted);
    void *context;
    x86_hdc_record_result (*format_track)(void *context, lib_u8 unit,
        const x86_hdc_track *track);
} x86_hdc_connection;

/* Copied diagnostics, not a mutable command or scheduling interface. */
typedef struct x86_hdc_observation {
    lib_u64 elapsed_ticks, next_service_tick;
    lib_u32 command_count, step_rate_ticks;
    lib_u16 data_index, step_pulse_limit;
    lib_u32 sectors_remaining;
    lib_u8 phase, status, error, last_command;
    lib_u8 sector_count, sector_number, cylinder_low, cylinder_high, drive_head;
    lib_u8 fixed_disk_register, step_rate_selector;
    lib_u8 xebec_phase, xebec_dcb_count, xebec_mask, xebec_initialize[8];
    lib_bool irq_pending;
} x86_hdc_observation;

lib_status x86_hdc_create(const x86_hdc_config *config,
    const x86_hdc_connection *connection, x86_hdc **out_hdc);
void x86_hdc_destroy(x86_hdc *hdc);
/* Cold reset starts a new time epoch at zero; guest reset-register writes
 * reset controller state without rewinding the caller's current epoch. */
void x86_hdc_reset(x86_hdc *hdc);
lib_status x86_hdc_read(x86_hdc *hdc, x86_hdc_register reg, lib_u32 *out_value);
lib_status x86_hdc_write(x86_hdc *hdc, x86_hdc_register reg, lib_u32 value);
/* Executor-only after leaving the CPU. An enabled controller with a
 * pending READ/WRITE DMA borrows the supplied staging area synchronously.
 * The transfer callback publishes to memory after reads or gathers before
 * writes. Never re-enter the controller or retain staging. No request
 * returns OK with serviced false. A claimed request always ends with
 * ATA status and one interrupt request, including a failed bus transfer. */
lib_status x86_hdc_service_ata_dma(x86_hdc *hdc, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced);
/* An unavailable DMA read preserves the caller's byte. */
void x86_hdc_dma_read(x86_hdc *hdc, lib_u8 *io_byte);
void x86_hdc_dma_write(x86_hdc *hdc, lib_u8 byte);
void x86_hdc_terminal_count(x86_hdc *hdc);
/* Caller-owned monotonic guest time within the current cold-reset epoch.
 * Equal timestamps may service due-now work, never replay a completed step. */
void x86_hdc_advance_at(x86_hdc *hdc, lib_u64 now);
/* OK includes tick zero; INVALID_STATE means there is no pending event. */
lib_status x86_hdc_next_due_tick(const x86_hdc *hdc, lib_u64 *out_tick);
lib_bool x86_hdc_irq_pending(const x86_hdc *hdc);
lib_status x86_hdc_capture(const x86_hdc *hdc, x86_hdc_observation *out_observation);
#endif
