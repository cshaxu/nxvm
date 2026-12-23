#ifndef X86_NXVM_BOARD_HDC_CONFIG_INTERFACE_H
#define X86_NXVM_BOARD_HDC_CONFIG_INTERFACE_H
#include "x86-nxvm/board-base/media_interface.h"

#define X86_NXVM_BOARD_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT 41820u
#define X86_NXVM_BOARD_XEBEC_TYPE_2_BYTES_PER_SECTOR 512u
#define X86_NXVM_BOARD_XEBEC_TYPE_2_CYLINDERS 615u
#define X86_NXVM_BOARD_XEBEC_TYPE_2_HEADS 4u
#define X86_NXVM_BOARD_XEBEC_TYPE_2_SECTORS_PER_TRACK 17u

typedef enum x86_nxvm_board_hdc_protocol {
    X86_NXVM_BOARD_HDC_PROTOCOL_INVALID = 0,
    X86_NXVM_BOARD_HDC_PROTOCOL_ATA_PIO,
    X86_NXVM_BOARD_HDC_PROTOCOL_IBM_WD1003_ST506,
    X86_NXVM_BOARD_HDC_PROTOCOL_XEBEC_XT
} x86_nxvm_board_hdc_protocol;

/* One immutable protocol tag selects exactly one bus shape.  Task-file
 * personalities share their registers; Xebec does not inherit them. */
typedef struct x86_nxvm_board_hdc_task_file_config {
    lib_u16 data_port;
    lib_u16 error_features_port;
    lib_u16 sector_count_port;
    lib_u16 sector_number_port;
    lib_u16 cylinder_low_port;
    lib_u16 cylinder_high_port;
    lib_u16 drive_head_port;
    lib_u16 status_command_port;
    lib_u16 alternate_status_device_control_port;
    lib_u8 lba28_supported;
    /* Required only by IBM WD1003: selected Core axis rate for its manual
     * step-rate selector, never a host clock or HDC-owned time axis. */
    lib_u32 clock_ticks_per_second;
    lib_u8 ata_power_on_cylinder_low, ata_power_on_cylinder_high;
    lib_bool ata_dma;
    /* Opt in only for synchronous media with no volatile device write cache. */
    lib_bool lba48_supported;
} x86_nxvm_board_hdc_task_file_config;

/* Primary task-file addresses only. Each board selects its own protocol,
 * timing and power-on register values. */
#define X86_NXVM_BOARD_HDC_PRIMARY_PORTS \
    .data_port = 0x01f0u, .error_features_port = 0x01f1u, \
    .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u, \
    .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u, \
    .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u, \
    .alternate_status_device_control_port = 0x03f6u

static inline lib_bool x86_nxvm_board_hdc_has_primary_ports(
    const x86_nxvm_board_hdc_task_file_config *ports)
{
    const x86_nxvm_board_hdc_task_file_config primary = {X86_NXVM_BOARD_HDC_PRIMARY_PORTS};

    return ports->data_port == primary.data_port &&
        ports->error_features_port == primary.error_features_port &&
        ports->sector_count_port == primary.sector_count_port &&
        ports->sector_number_port == primary.sector_number_port &&
        ports->cylinder_low_port == primary.cylinder_low_port &&
        ports->cylinder_high_port == primary.cylinder_high_port &&
        ports->drive_head_port == primary.drive_head_port &&
        ports->status_command_port == primary.status_command_port &&
        ports->alternate_status_device_control_port == primary.alternate_status_device_control_port;
}

/* This is an immutable adapter/drive pairing selected by a profile at
 * construction. It is not a runtime media choice; the media provider remains
 * the sole owner of inserted bytes and current media state. */
typedef enum x86_nxvm_board_xebec_drive_type {
    X86_NXVM_BOARD_XEBEC_DRIVE_TYPE_INVALID = 0,
    X86_NXVM_BOARD_XEBEC_DRIVE_TYPE_2
} x86_nxvm_board_xebec_drive_type;

typedef struct x86_nxvm_board_hdc_xebec_config {
    lib_u16 data_port;
    lib_u16 hardware_status_reset_port;
    lib_u16 jumpers_select_port;
    lib_u16 dma_irq_mask_port;
    lib_u8 dma_channel;
    x86_nxvm_board_xebec_drive_type drive_type;
    x86_nxvm_board_media_geometry expected_media_geometry;
} x86_nxvm_board_hdc_xebec_config;

/* Construction-time Core elapsed-tick deadlines.  Command and task-file
 * next-sector are the only separately scheduled logical transitions; a
 * personality without one selects zero.  Core owns scheduling and never
 * interprets these values as host time. */
typedef struct x86_nxvm_board_hdc_service_config {
    lib_u32 command_ticks;
    lib_u32 next_sector_ticks;
    lib_bool immediate_polled_read;
} x86_nxvm_board_hdc_service_config;

typedef struct x86_nxvm_board_hdc_model {
    const struct x86_hdc_extension *extension;
    const struct x86_nxvm_board_dma_channel_provider *dma;
} x86_nxvm_board_hdc_model;
extern const x86_nxvm_board_hdc_model x86_nxvm_board_xebec;
extern const x86_nxvm_board_hdc_model x86_nxvm_board_wd1003;

typedef struct x86_nxvm_board_hdc_config {
    x86_nxvm_board_hdc_protocol protocol;
    const x86_nxvm_board_hdc_model *model;
    lib_u8 irq;
    /* Frozen Core elapsed-tick deadlines.  Their Manual-L3 or Other-L2
     * provenance belongs to construction evidence, not Core.  Zero remains an
     * immediate owner deadline without inventing a duration. */
    x86_nxvm_board_hdc_service_config service;
    union {
        x86_nxvm_board_hdc_task_file_config task_file;
        x86_nxvm_board_hdc_xebec_config xebec;
    } bus;
} x86_nxvm_board_hdc_config;

#endif
