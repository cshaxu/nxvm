#ifndef NXVM_HARDWARE_CHIPS_HDC_HDC_H
#define NXVM_HARDWARE_CHIPS_HDC_HDC_H
#include "nxvm-hardware/chips/hdc/hdc_interface.h"


typedef struct nxvm_hardware_chips_hdc_xebec_data {
    lib_u8 dcb[6];
    lib_u8 dcb_count;
    lib_u8 initialize[8];
    lib_u8 initialize_count;
    lib_u8 ecc_limit;
    lib_u8 corrected_burst;
    lib_u16 cylinders;
    lib_u8 heads;
    lib_u8 response[5];
    lib_u8 response_count;
    lib_u8 response_index;
    lib_u8 last_sense[4];
    lib_u8 mask_pattern;
    lib_u16 byte_index;
    lib_u8 sectors_remaining;
    nxvm_hardware_chips_hdc_xebec_phase phase;
} nxvm_hardware_chips_hdc_xebec_data;

typedef struct nxvm_hardware_chips_hdc_data {
    lib_u8 multiword_dma;
    lib_u8 features;
    lib_u8 error;
    lib_u8 sector_count;
    lib_u8 sector_number;
    lib_u8 cylinder_low;
    lib_u8 cylinder_high;
    lib_u8 drive_head;
    lib_u8 drive_heads[2];
    lib_u8 drive_sectors_per_track[2];
    lib_u8 step_rate_selector;
    lib_u16 step_pulse_limit;
    lib_u32 step_rate_ticks;
    lib_u8 status;
    lib_u8 device_control;
    lib_u8 irq_pending;
    lib_u8 reset_asserted;
    lib_u8 last_command;
    lib_u8 pending_command;
    lib_u8 pending_features;
    lib_u8 pending_sector_count;
    lib_u8 pending_sector_number;
    lib_u8 pending_cylinder_low;
    lib_u8 pending_cylinder_high;
    lib_u8 pending_drive_head;
    lib_u32 sectors_remaining;
    lib_bool extended;
    lib_u8 high_features, high_count, lba_24, lba_32, lba_40;
    lib_u32 command_count;
    lib_u64 elapsed_ticks;
    lib_u64 next_service_tick;
    nxvm_hardware_chips_hdc_phase phase;
    lib_u16 data_index;
    nxvm_hardware_chips_hdc_record record;
} nxvm_hardware_chips_hdc_data;

struct nxvm_hardware_chips_hdc_device {
    nxvm_hardware_chips_hdc_data data;
    nxvm_hardware_chips_hdc_xebec_data xebec;
    nxvm_hardware_chips_hdc_config config;
    nxvm_hardware_chips_hdc_connection connect;
};
#define NXVM_HARDWARE_CHIPS_HDC_COMMAND_READ_DMA 0xc8u
#define NXVM_HARDWARE_CHIPS_HDC_COMMAND_FORMAT_TRACK 0x50u
#define NXVM_HARDWARE_CHIPS_HDC_COMMAND_EXECUTE_DIAGNOSTICS 0x90u
#define NXVM_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_MASK 0xf0u
#define NXVM_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_VALUE 0x10u
#define NXVM_HARDWARE_CHIPS_HDC_XEBEC_MASK_IRQ_ENABLE 0x02u
#define NXVM_HARDWARE_CHIPS_HDC_ECC_CORRECTED 0x04u
#define NXVM_HARDWARE_CHIPS_HDC_ECC_UNCORRECTABLE 0x40u

struct nxvm_hardware_chips_hdc_extension {
    nxvm_hardware_chips_hdc_protocol protocol;
    void (*command)(nxvm_hardware_chips_hdc_device *, lib_u8);
    void (*reset)(nxvm_hardware_chips_hdc_device *);
    void (*service)(nxvm_hardware_chips_hdc_device *);
    lib_status (*read)(nxvm_hardware_chips_hdc_device *, nxvm_hardware_chips_hdc_register, lib_u32 *);
    lib_status (*write)(nxvm_hardware_chips_hdc_device *, nxvm_hardware_chips_hdc_register, lib_u32);
};

lib_u32 nxvm_hardware_chips_hdc_ecc_polynomial(const nxvm_hardware_chips_hdc_device *hdc);
void nxvm_hardware_chips_hdc_ecc_encode(nxvm_hardware_chips_hdc_record *record, lib_u32 polynomial);
lib_bool nxvm_hardware_chips_hdc_ecc_check(nxvm_hardware_chips_hdc_record *record, lib_u32 polynomial,
    lib_u8 limit, lib_u8 *out_burst);
void nxvm_hardware_chips_hdc_clear_irq(nxvm_hardware_chips_hdc_device *hdc);
void nxvm_hardware_chips_hdc_raise_irq(nxvm_hardware_chips_hdc_device *hdc);
void nxvm_hardware_chips_hdc_sync_irq(nxvm_hardware_chips_hdc_device *hdc);
lib_u16 nxvm_hardware_chips_hdc_transfer_size(const nxvm_hardware_chips_hdc_device *hdc);
void nxvm_hardware_chips_hdc_schedule_service(nxvm_hardware_chips_hdc_device *hdc,
    lib_u32 service_ticks);
void nxvm_hardware_chips_hdc_begin_format(nxvm_hardware_chips_hdc_device *hdc);
void nxvm_hardware_chips_hdc_complete(nxvm_hardware_chips_hdc_device *hdc, lib_bool interrupt);
void nxvm_hardware_chips_hdc_fail(nxvm_hardware_chips_hdc_device *hdc, lib_u8 error);
lib_i32 nxvm_hardware_chips_hdc_load_sector(nxvm_hardware_chips_hdc_device *hdc);
lib_i32 nxvm_hardware_chips_hdc_store_sector(nxvm_hardware_chips_hdc_device *hdc);
lib_i32 nxvm_hardware_chips_hdc_advance_sector(nxvm_hardware_chips_hdc_device *hdc);
void nxvm_hardware_chips_hdc_complete_data_sector(nxvm_hardware_chips_hdc_device *hdc);
#endif
