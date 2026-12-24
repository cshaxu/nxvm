/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_FDC8272_FDC_H
#define NXVM_HARDWARE_CHIPS_FDC8272_FDC_H
#include "nxvm-hardware/chips/fdc8272/fdc8272_interface.h"

typedef enum nxvm_hardware_chips_fdc8272_phase {
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_COMMAND = 0,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMMAND,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_READ,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_WRITE_TAIL,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_SCAN,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_EXECUTION_FORMAT,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_PENDING_COMPLETE,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_RESULT,
    NXVM_HARDWARE_CHIPS_FDC8272_PHASE_HEAD_LOAD
} nxvm_hardware_chips_fdc8272_phase;

typedef struct {

    lib_u8 perpendicular;
    lib_bool locked;
    lib_u8 hut; /* head unload duration */
    lib_u8 hlt; /* head load duration */
    lib_u8 srt; /* step rate duration */
    lib_u8 flagNDMA; /* 0 = dma mode; 1 = non-dma mode */
    lib_u8 flagINTR; /* 0 = no intr; 1 = has intr */

    nxvm_hardware_chips_fdc8272_phase phase;
    lib_u8 command_length;
    lib_u8 command_index;
    lib_u8 result_length;
    lib_u8 result_index;
    lib_u8 cmd[9];
    lib_u8 ret[7];
    lib_u8 st0, st1, st2, st3; /* state registers */
    lib_u8 pending_st0;
    lib_u8 pending_st1;
    lib_u8 pending_st2;
    lib_u8 transfer_expect_deleted;
    lib_u8 transfer_write_deleted;
    lib_u8 scan_mode;
    lib_u8 scan_sector_satisfies;
    lib_u16 cylinder;
    lib_u8 pcn[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u16 seek_target[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u64 seek_due_tick[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 seek_pending_mask;
    lib_bool seek_recalibrate[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 seek_head[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 seek_steps[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 seek_result_st0[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 seek_result_cylinder[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 seek_result_count;
    lib_u16 head;
    lib_u16 sector;
    lib_u16 eot;
    lib_u16 byte_offset;
    lib_u32 transfer_remaining;
    lib_u16 format_headers_remaining;
    lib_u8 format_id[4];
    lib_u8 format_id_index;
    lib_u8 selected_drive;
    /* Reset queues the controller's pending Sense-Interrupt drive reports. */
    lib_u8 reset_sense_mask;
    lib_u64 reset_due_tick;
    lib_u8 reset_pending;
    lib_u8 observed_ready[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 ready_sense_mask;
    lib_u8 ready_poll_enabled;
    lib_u8 head_loaded_mask;
    lib_u8 head_unload_mask;
    lib_u64 head_load_due_tick;
    lib_u64 head_unload_due_tick[NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT];
    lib_u8 dma_byte_gate_pending;
    lib_u8 ndma_byte_gate_pending;
    lib_bool service_pending;
    lib_u64 service_due_tick;
    lib_u64 elapsed_ticks;
    lib_u64 next_dma_byte_tick;
    lib_u64 next_ndma_byte_tick;
} nxvm_hardware_chips_fdc8272_data;


struct nxvm_hardware_chips_fdc8272_device {
    nxvm_hardware_chips_fdc8272_model model;
    nxvm_hardware_chips_fdc8272_data data;
    nxvm_hardware_chips_fdc8272_connection connect;
    nxvm_hardware_chips_fdc8272_timing timing;
    lib_bool reset_released;
    lib_bool irq;
    lib_bool drq;
};

/* main status register bits */
#define NXVM_HARDWARE_CHIPS_FDC8272_MSR_CB  0x10 /* a read or write command is in process */
#define NXVM_HARDWARE_CHIPS_FDC8272_MSR_NDM 0x20 /* non-dma mode in process */
#define NXVM_HARDWARE_CHIPS_FDC8272_MSR_DIO 0x40 /* data read-by(1) or write-to(0) processor */
#define NXVM_HARDWARE_CHIPS_FDC8272_MSR_RQM 0x80 /* request for master */
#define NXVM_HARDWARE_CHIPS_FDC8272_MSR_READYREAD    (NXVM_HARDWARE_CHIPS_FDC8272_MSR_RQM | NXVM_HARDWARE_CHIPS_FDC8272_MSR_DIO)
#define NXVM_HARDWARE_CHIPS_FDC8272_MSR_READYWRITE   (NXVM_HARDWARE_CHIPS_FDC8272_MSR_RQM)
#define NXVM_HARDWARE_CHIPS_FDC8272_MSR_PROCESSREAD  (NXVM_HARDWARE_CHIPS_FDC8272_MSR_READYREAD  | NXVM_HARDWARE_CHIPS_FDC8272_MSR_CB)
#define NXVM_HARDWARE_CHIPS_FDC8272_MSR_PROCESSWRITE (NXVM_HARDWARE_CHIPS_FDC8272_MSR_READYWRITE | NXVM_HARDWARE_CHIPS_FDC8272_MSR_CB)

/* status register 0 bits */
#define NXVM_HARDWARE_CHIPS_FDC8272_ST0_DS       0x03 /* drive select */
#define NXVM_HARDWARE_CHIPS_FDC8272_ST0_SEEK_END 0x20
#define NXVM_HARDWARE_CHIPS_FDC8272_ST0_EQUIPMENT_CHECK 0x10
#define NXVM_HARDWARE_CHIPS_FDC8272_ST0_NORMAL 0x00
#define NXVM_HARDWARE_CHIPS_FDC8272_ST0_ABNORMAL 0x40
#define NXVM_HARDWARE_CHIPS_FDC8272_ST0_READY_CHANGE 0xc0
#define NXVM_HARDWARE_CHIPS_FDC8272_ST0_NOT_READY 0x08

/* status register 2 bits */
#define NXVM_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MATCH    0x08
#define NXVM_HARDWARE_CHIPS_FDC8272_ST2_SCAN_MISMATCH 0x04
#define NXVM_HARDWARE_CHIPS_FDC8272_ST2_CONTROL_MARK  0x40

/* status register 3 bit */
#define NXVM_HARDWARE_CHIPS_FDC8272_ST3_DS 0x03 /* drive select */

/* fdc command specify bytes */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY1_HUT 0x0f /* head unload duration */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY1_SRT 0xf0 /* step rate duration */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY2_HLT 0xfe /* head load duration */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY2_ND  0x01 /* non-dma */
#define NXVM_HARDWARE_CHIPS_FDC8272_GET_CMD_SPECIFY1_HUT(cb) ((cb) & NXVM_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY1_HUT)
#define NXVM_HARDWARE_CHIPS_FDC8272_GET_CMD_SPECIFY1_SRT(cb) (((cb) & NXVM_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY1_SRT) >> 4)
#define NXVM_HARDWARE_CHIPS_FDC8272_GET_CMD_SPECIFY2_HLT(cb) (((cb) & NXVM_HARDWARE_CHIPS_FDC8272_CMD_SPECIFY2_HLT) >> 1)

/* fdc command sense-drive-status bytes */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_SENSEDRIVESTATUS1_HD 0x04 /* head select 1 or 0 */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_SENSEDRIVESTATUS1_US 0x03 /* us? */

/* fdc command seek bytes */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_SEEK1_HD 0x04 /* head select 1 or 0 */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_SEEK1_US 0x03 /* us? */

/* fdc command read-id bytes */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_READID0_MF 0x40 /* mf? */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_READID1_HD 0x04 /* head select 1 or 0 */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_READID1_US 0x03 /* us? */

/* fdc command format-track bytes */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_FORMATTRACK0_MF 0x40 /* mf? */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_FORMATTRACK1_HD 0x04 /* head select 1 or 0 */
#define NXVM_HARDWARE_CHIPS_FDC8272_CMD_FORMATTRACK1_US 0x03 /* us? */


#endif
