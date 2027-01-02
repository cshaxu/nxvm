#ifndef IBMPC_HARDWARE_CHIPS_HDC_HDC_H
#define IBMPC_HARDWARE_CHIPS_HDC_HDC_H
#include "ibmpc-hardware/chips/hdc/hdc_interface.h"


typedef struct ibmpc_hardware_chips_hdc_xebec_data {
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
    ibmpc_hardware_chips_hdc_xebec_phase phase;
} ibmpc_hardware_chips_hdc_xebec_data;

typedef struct ibmpc_hardware_chips_hdc_data {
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
    ibmpc_hardware_chips_hdc_phase phase;
    lib_u16 data_index;
    ibmpc_hardware_chips_hdc_record record;
} ibmpc_hardware_chips_hdc_data;

struct ibmpc_hardware_chips_hdc_device {
    ibmpc_hardware_chips_hdc_data data;
    ibmpc_hardware_chips_hdc_xebec_data xebec;
    ibmpc_hardware_chips_hdc_config config;
    ibmpc_hardware_chips_hdc_connection connect;
};
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_READ_DMA 0xc8u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_FORMAT_TRACK 0x50u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_EXECUTE_DIAGNOSTICS 0x90u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_MASK 0xf0u
#define IBMPC_HARDWARE_CHIPS_HDC_COMMAND_RECALIBRATE_VALUE 0x10u
#define IBMPC_HARDWARE_CHIPS_HDC_XEBEC_MASK_IRQ_ENABLE 0x02u
#define IBMPC_HARDWARE_CHIPS_HDC_ECC_CORRECTED 0x04u
#define IBMPC_HARDWARE_CHIPS_HDC_ECC_UNCORRECTABLE 0x40u

struct ibmpc_hardware_chips_hdc_extension {
    ibmpc_hardware_chips_hdc_protocol protocol;
    void (*command)(ibmpc_hardware_chips_hdc_device *, lib_u8);
    void (*reset)(ibmpc_hardware_chips_hdc_device *);
    void (*service)(ibmpc_hardware_chips_hdc_device *);
    lib_status (*read)(ibmpc_hardware_chips_hdc_device *, ibmpc_hardware_chips_hdc_register, lib_u32 *);
    lib_status (*write)(ibmpc_hardware_chips_hdc_device *, ibmpc_hardware_chips_hdc_register, lib_u32);
};

lib_u32 ibmpc_hardware_chips_hdc_ecc_polynomial(const ibmpc_hardware_chips_hdc_device *hdc);
void ibmpc_hardware_chips_hdc_ecc_encode(ibmpc_hardware_chips_hdc_record *record, lib_u32 polynomial);
lib_bool ibmpc_hardware_chips_hdc_ecc_check(ibmpc_hardware_chips_hdc_record *record, lib_u32 polynomial,
    lib_u8 limit, lib_u8 *out_burst);
void ibmpc_hardware_chips_hdc_clear_irq(ibmpc_hardware_chips_hdc_device *hdc);
void ibmpc_hardware_chips_hdc_raise_irq(ibmpc_hardware_chips_hdc_device *hdc);
void ibmpc_hardware_chips_hdc_sync_irq(ibmpc_hardware_chips_hdc_device *hdc);
lib_u16 ibmpc_hardware_chips_hdc_transfer_size(const ibmpc_hardware_chips_hdc_device *hdc);
void ibmpc_hardware_chips_hdc_schedule_service(ibmpc_hardware_chips_hdc_device *hdc,
    lib_u32 service_ticks);
void ibmpc_hardware_chips_hdc_begin_format(ibmpc_hardware_chips_hdc_device *hdc);
void ibmpc_hardware_chips_hdc_complete(ibmpc_hardware_chips_hdc_device *hdc, lib_bool interrupt);
void ibmpc_hardware_chips_hdc_fail(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 error);
lib_i32 ibmpc_hardware_chips_hdc_load_sector(ibmpc_hardware_chips_hdc_device *hdc);
lib_i32 ibmpc_hardware_chips_hdc_store_sector(ibmpc_hardware_chips_hdc_device *hdc);
lib_status ibmpc_hardware_chips_hdc_dma_prefix(ibmpc_hardware_chips_hdc_device *hdc, lib_u8 **data, lib_bool read);
lib_i32 ibmpc_hardware_chips_hdc_advance_sector(ibmpc_hardware_chips_hdc_device *hdc);
void ibmpc_hardware_chips_hdc_complete_data_sectors(ibmpc_hardware_chips_hdc_device *hdc, lib_u32 count);
#endif
