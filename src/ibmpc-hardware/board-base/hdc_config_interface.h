#ifndef IBMPC_HARDWARE_BOARD_BASE_HDC_CONFIG_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_HDC_CONFIG_INTERFACE_H
#include "ibmpc-hardware/board-base/media_interface.h"

#define IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT 41820u
#define IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR 512u
#define IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_CYLINDERS 615u
#define IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_HEADS 4u
#define IBMPC_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK 17u

typedef enum ibmpc_hardware_board_base_hdc_protocol {
    IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_INVALID = 0,
    IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
    IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_IBM_WD1003_ST506,
    IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT
} ibmpc_hardware_board_base_hdc_protocol;

/* One immutable protocol tag selects exactly one bus shape.  Task-file
 * personalities share their registers; Xebec does not inherit them. */
typedef struct ibmpc_hardware_board_base_hdc_task_file_config {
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
} ibmpc_hardware_board_base_hdc_task_file_config;

/* Primary task-file addresses only. Each board selects its own protocol,
 * timing and power-on register values. */
#define IBMPC_HARDWARE_BOARD_BASE_HDC_PRIMARY_PORTS \
    .data_port = 0x01f0u, .error_features_port = 0x01f1u, \
    .sector_count_port = 0x01f2u, .sector_number_port = 0x01f3u, \
    .cylinder_low_port = 0x01f4u, .cylinder_high_port = 0x01f5u, \
    .drive_head_port = 0x01f6u, .status_command_port = 0x01f7u, \
    .alternate_status_device_control_port = 0x03f6u

static inline lib_bool ibmpc_hardware_board_base_hdc_has_primary_ports(
    const ibmpc_hardware_board_base_hdc_task_file_config *ports)
{
    const ibmpc_hardware_board_base_hdc_task_file_config primary = {IBMPC_HARDWARE_BOARD_BASE_HDC_PRIMARY_PORTS};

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
typedef enum ibmpc_hardware_board_base_xebec_drive_type {
    IBMPC_HARDWARE_BOARD_BASE_XEBEC_DRIVE_TYPE_INVALID = 0,
    IBMPC_HARDWARE_BOARD_BASE_XEBEC_DRIVE_TYPE_2
} ibmpc_hardware_board_base_xebec_drive_type;

typedef struct ibmpc_hardware_board_base_hdc_xebec_config {
    lib_u16 data_port;
    lib_u16 hardware_status_reset_port;
    lib_u16 jumpers_select_port;
    lib_u16 dma_irq_mask_port;
    lib_u8 dma_channel;
    ibmpc_hardware_board_base_xebec_drive_type drive_type;
    ibmpc_hardware_board_base_media_geometry expected_media_geometry;
} ibmpc_hardware_board_base_hdc_xebec_config;

/* Construction-time Core elapsed-tick deadlines.  Command and task-file
 * next-sector are the only separately scheduled logical transitions; a
 * personality without one selects zero.  Core owns scheduling and never
 * interprets these values as host time. */
typedef struct ibmpc_hardware_board_base_hdc_service_config {
    lib_u32 command_ticks;
    lib_u32 next_sector_ticks;
    lib_bool immediate_polled_read;
} ibmpc_hardware_board_base_hdc_service_config;

typedef struct ibmpc_hardware_board_base_hdc_model {
    const struct ibmpc_hardware_chips_hdc_extension *extension;
    const struct ibmpc_hardware_board_base_dma_channel_provider *dma;
} ibmpc_hardware_board_base_hdc_model;
extern const ibmpc_hardware_board_base_hdc_model ibmpc_hardware_board_base_xebec;
extern const ibmpc_hardware_board_base_hdc_model ibmpc_hardware_board_base_wd1003;

typedef struct ibmpc_hardware_board_base_hdc_config {
    ibmpc_hardware_board_base_hdc_protocol protocol;
    const ibmpc_hardware_board_base_hdc_model *model;
    lib_u8 irq;
    /* Frozen Core elapsed-tick deadlines.  Their Manual-L3 or Other-L2
     * provenance belongs to construction evidence, not Core.  Zero remains an
     * immediate owner deadline without inventing a duration. */
    ibmpc_hardware_board_base_hdc_service_config service;
    union {
        ibmpc_hardware_board_base_hdc_task_file_config task_file;
        ibmpc_hardware_board_base_hdc_xebec_config xebec;
    } bus;
} ibmpc_hardware_board_base_hdc_config;

#endif
