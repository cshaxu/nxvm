/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_HDC_HDC_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_HDC_HDC_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct nxvm_hardware_chips_hdc_device nxvm_hardware_chips_hdc_device;
#define NXVM_HARDWARE_CHIPS_HDC_STATUS_ERR 0x01u
#define NXVM_HARDWARE_CHIPS_HDC_STATUS_DRQ 0x08u
#define NXVM_HARDWARE_CHIPS_HDC_STATUS_DSC 0x10u
#define NXVM_HARDWARE_CHIPS_HDC_STATUS_DRDY 0x40u
#define NXVM_HARDWARE_CHIPS_HDC_STATUS_BSY 0x80u

#define NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT 0x04u
#define NXVM_HARDWARE_CHIPS_HDC_ERROR_ID_NOT_FOUND 0x10u
#define NXVM_HARDWARE_CHIPS_HDC_ERROR_DIAGNOSTIC_OK 0x01u

#define NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_NIEN 0x02u
#define NXVM_HARDWARE_CHIPS_HDC_DEVICE_CONTROL_SRST 0x04u

typedef enum nxvm_hardware_chips_hdc_phase {
    NXVM_HARDWARE_CHIPS_HDC_PHASE_IDLE,
    NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_COMMAND,
    NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_READ,
    NXVM_HARDWARE_CHIPS_HDC_PHASE_DATA_WRITE,
    NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_READ_SECTOR,
    NXVM_HARDWARE_CHIPS_HDC_PHASE_PENDING_WRITE_SECTOR,
    NXVM_HARDWARE_CHIPS_HDC_PHASE_ATA_DMA
} nxvm_hardware_chips_hdc_phase;

typedef enum nxvm_hardware_chips_hdc_xebec_phase {
    NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_IDLE,
    NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DCB,
    NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_INITIALIZE,
    NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_PENDING_COMMAND,
    NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_RESPONSE,
    NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_READ,
    NXVM_HARDWARE_CHIPS_HDC_XEBEC_PHASE_DMA_WRITE
} nxvm_hardware_chips_hdc_xebec_phase;
typedef enum nxvm_hardware_chips_hdc_protocol {
    NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_ATA_PIO,
    NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_IBM_WD1003_ST506,
    NXVM_HARDWARE_CHIPS_HDC_PROTOCOL_XEBEC_XT
} nxvm_hardware_chips_hdc_protocol;

typedef enum nxvm_hardware_chips_hdc_register {
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_DATA,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_ERROR_FEATURES,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_COUNT,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_SECTOR_NUMBER,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_LOW,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_CYLINDER_HIGH,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_DRIVE_HEAD,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_STATUS_COMMAND,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_CONTROL,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_RESET,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_SELECT,
    NXVM_HARDWARE_CHIPS_HDC_REGISTER_XEBEC_MASK
} nxvm_hardware_chips_hdc_register;

typedef struct nxvm_hardware_chips_hdc_geometry {
    lib_u64 logical_sector_count;
    lib_u32 bytes_per_sector;
    lib_u32 cylinders, heads, sectors_per_track;
} nxvm_hardware_chips_hdc_geometry;

typedef struct nxvm_hardware_chips_hdc_medium {
    nxvm_hardware_chips_hdc_geometry geometry;
    lib_bool present, read_only, geometry_known, non_rotating;
} nxvm_hardware_chips_hdc_medium;

typedef enum nxvm_hardware_chips_hdc_record_result {
    NXVM_HARDWARE_CHIPS_HDC_RECORD_OK,
    NXVM_HARDWARE_CHIPS_HDC_RECORD_ABSENT,
    NXVM_HARDWARE_CHIPS_HDC_RECORD_RANGE,
    NXVM_HARDWARE_CHIPS_HDC_RECORD_PROTECTED,
    NXVM_HARDWARE_CHIPS_HDC_RECORD_FAILURE,
    NXVM_HARDWARE_CHIPS_HDC_RECORD_BAD_TRACK
} nxvm_hardware_chips_hdc_record_result;

typedef struct nxvm_hardware_chips_hdc_record {
    lib_u8 data[512];
    lib_u8 ecc[4];
    lib_bool ecc_present;
} nxvm_hardware_chips_hdc_record;

/* Zero-based logical IDs in physical order, not a raw on-disk byte encoding.
 * The installed medium owns successful format metadata across chip reset. */
typedef struct nxvm_hardware_chips_hdc_track {
    lib_u64 first_sector;
    lib_u32 sector_count;
    lib_u8 ids[256];
    lib_bool bad[256];
    lib_u8 fill;
    lib_bool fill_payload;
} nxvm_hardware_chips_hdc_track;

typedef struct nxvm_hardware_chips_hdc_extension nxvm_hardware_chips_hdc_extension;
extern const nxvm_hardware_chips_hdc_extension nxvm_hardware_chips_hdc_xebec;
extern const nxvm_hardware_chips_hdc_extension nxvm_hardware_chips_hdc_wd1003;

typedef struct nxvm_hardware_chips_hdc_config {
    nxvm_hardware_chips_hdc_protocol protocol;
    const nxvm_hardware_chips_hdc_extension *extension;
    lib_bool lba28_supported;
    lib_u32 command_ticks, next_sector_ticks;
    lib_u32 step_ticks[16];
    nxvm_hardware_chips_hdc_geometry xebec_geometry;
    /* Initial ATA cylinder latch values on hardware reset. SRST uses zero. */
    lib_u8 ata_power_on_cylinder_low, ata_power_on_cylinder_high;
    lib_bool ata_dma;
    /* Opt in only for synchronous media with no volatile device write cache. */
    lib_bool lba48_supported;
    /* Due-now ATA sector reads while interrupt delivery is disabled. */
    lib_bool immediate_polled_read;
} nxvm_hardware_chips_hdc_config;

/* Unit is the controller's drive selection, not a registry or file identity.
 * Read/write transfer one copied record; unavailable ECC stays explicit.
 * Only successful reads publish record bytes. Failed queries leave no
 * usable geometry. All callbacks are synchronous, non-reentrant and borrowed
 * until destroy completes; one execution owner calls this component.
 * IRQ/DRQ are level outputs, including withdrawal on reset/destruction.
 * Missing query means unavailable media; missing read/write fails that
 * transfer. A missing signal callback leaves that output unconnected. */
typedef struct nxvm_hardware_chips_hdc_connection {
    nxvm_hardware_chips_hdc_record_result (*query)(void *context, lib_u8 unit, nxvm_hardware_chips_hdc_medium *out_medium);
    nxvm_hardware_chips_hdc_record_result (*read)(void *context, lib_u8 unit, lib_u64 sector, nxvm_hardware_chips_hdc_record *record);
    nxvm_hardware_chips_hdc_record_result (*write)(void *context, lib_u8 unit, lib_u64 sector, const nxvm_hardware_chips_hdc_record *record);
    void (*irq)(void *context, lib_bool asserted);
    void (*drq)(void *context, lib_bool asserted);
    void *context;
    nxvm_hardware_chips_hdc_record_result (*format_track)(void *context, lib_u8 unit,
        const nxvm_hardware_chips_hdc_track *track);
} nxvm_hardware_chips_hdc_connection;

/* Copied diagnostics, not a mutable command or scheduling interface. */
typedef struct nxvm_hardware_chips_hdc_observation {
    lib_u64 elapsed_ticks, next_service_tick;
    lib_u32 command_count, step_rate_ticks;
    lib_u16 data_index, step_pulse_limit;
    lib_u32 sectors_remaining;
    lib_u8 phase, status, error, last_command;
    lib_u8 sector_count, sector_number, cylinder_low, cylinder_high, drive_head;
    lib_u8 fixed_disk_register, step_rate_selector;
    lib_u8 xebec_phase, xebec_dcb_count, xebec_mask, xebec_initialize[8];
    lib_bool irq_pending;
} nxvm_hardware_chips_hdc_observation;

lib_status nxvm_hardware_chips_hdc_create(const nxvm_hardware_chips_hdc_config *config,
    const nxvm_hardware_chips_hdc_connection *connection, nxvm_hardware_chips_hdc_device **out_hdc);
void nxvm_hardware_chips_hdc_destroy(nxvm_hardware_chips_hdc_device *hdc);
/* Cold reset starts a new time epoch at zero; guest reset-register writes
 * reset controller state without rewinding the caller's current epoch. */
void nxvm_hardware_chips_hdc_reset(nxvm_hardware_chips_hdc_device *hdc);
lib_status nxvm_hardware_chips_hdc_read(nxvm_hardware_chips_hdc_device *hdc, nxvm_hardware_chips_hdc_register reg, lib_u32 *out_value);
lib_status nxvm_hardware_chips_hdc_write(nxvm_hardware_chips_hdc_device *hdc, nxvm_hardware_chips_hdc_register reg, lib_u32 value);
/* Executor-only after leaving the CPU. An enabled controller with a
 * pending READ/WRITE DMA borrows the supplied staging area synchronously.
 * The transfer callback publishes to memory after reads or gathers before
 * writes. Never re-enter the controller or retain staging. No request
 * returns OK with serviced false. A claimed request always ends with
 * ATA status and one interrupt request, including a failed bus transfer. */
lib_status nxvm_hardware_chips_hdc_service_ata_dma(nxvm_hardware_chips_hdc_device *hdc, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced);
/* An unavailable DMA read preserves the caller's byte. */
void nxvm_hardware_chips_hdc_dma_read(nxvm_hardware_chips_hdc_device *hdc, lib_u8 *io_byte);
void nxvm_hardware_chips_hdc_dma_write(nxvm_hardware_chips_hdc_device *hdc, lib_u8 byte);
void nxvm_hardware_chips_hdc_terminal_count(nxvm_hardware_chips_hdc_device *hdc);
/* Caller-owned monotonic guest time within the current cold-reset epoch.
 * Equal timestamps may service due-now work, never replay a completed step. */
void nxvm_hardware_chips_hdc_advance_at(nxvm_hardware_chips_hdc_device *hdc, lib_u64 now);
/* OK includes tick zero; INVALID_STATE means there is no pending event. */
lib_status nxvm_hardware_chips_hdc_next_due_tick(const nxvm_hardware_chips_hdc_device *hdc, lib_u64 *out_tick);
lib_bool nxvm_hardware_chips_hdc_irq_pending(const nxvm_hardware_chips_hdc_device *hdc);
lib_status nxvm_hardware_chips_hdc_capture(const nxvm_hardware_chips_hdc_device *hdc, nxvm_hardware_chips_hdc_observation *out_observation);
#endif
