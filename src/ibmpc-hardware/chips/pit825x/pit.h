/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_HARDWARE_CHIPS_PIT825X_PIT_H
#define IBMPC_HARDWARE_CHIPS_PIT825X_PIT_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/chips/pit825x/pit825x_interface.h"

typedef enum {
    IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_READY,
    IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_LSB,
    IBMPC_HARDWARE_CHIPS_PIT825X_STATUS_RW_MSB
} ibmpc_hardware_chips_pit825x_data_status_rw;

typedef struct {
    /* control words[0-2] for counter 0-2, and cw[3] is read-back command */
    lib_u8 cw[4];

    lib_u16 init[3];  /* initial counts */
    lib_u16 latch[3]; /* latch counts */
    lib_u8 status_latch[3]; /* read-back status bytes */

    lib_bool flagReady[3]; /* flag of ready */
    lib_bool flagLatch[3]; /* flag of latch status */
    lib_bool flagStatusLatch[3]; /* flag of pending status read-back */
    lib_bool flagOutput[3]; /* retained counter-model OUT state */
    lib_bool flagActive[3]; /* a loaded waveform is currently counting */
    lib_bool flagPulseLow[3]; /* one elapsed-tick low strobe is pending */
    lib_bool flagLoadPending[3]; /* completed CR write awaits CE load */
    lib_bool flagTrigger[3]; /* rising GATE trigger for modes 1/5 */
    lib_bool flagRestart[3]; /* rising GATE reload for modes 2/3 */

    lib_u32 reload[3]; /* effective binary/BCD reload; zero is never stored */
    lib_u32 remaining[3]; /* effective running count */
    lib_u32 phase[3]; /* remaining high/low phase for mode 3 */

    ibmpc_hardware_chips_pit825x_data_status_rw flagRead[3];  /* flag of low byte read */
    ibmpc_hardware_chips_pit825x_data_status_rw flagWrite[3]; /* flag of low byte write */
} ibmpc_hardware_chips_pit825x_data;

typedef struct {
    lib_bool flagGate[3];  /* current GATE input level */
    ibmpc_hardware_chips_pit825x_output_provider output[3];
    void *output_owner[3];
} ibmpc_hardware_chips_pit825x_connect;

struct ibmpc_hardware_chips_pit825x_device {
    ibmpc_hardware_chips_pit825x_personality personality;
    lib_u32 output_deadline; /* positive countdown, zero idle, UINT32_MAX unknown */
    ibmpc_hardware_chips_pit825x_data data;
    ibmpc_hardware_chips_pit825x_connect connect;
    lib_u64 *deadline_marker;
};

/*
 * Ctrl Word: SC1 | SC0 | RW1   | RW0    | M2   | M1   | M0   | BCD
 * Latch Cmd: SC1 | SC0 | 0     | 0      | x    | x    | x    | x
 * Read-back: I   | I   | COUNT | STATUS | CNT2 | CNT1 | CNT0 | 0
 * Stus Byte: OUT | NC  | RW1   | RW0    | M2   | M1   | M0   | BCD
 */

/* control word bits */
#define IBMPC_HARDWARE_CHIPS_PIT825X_CW_BCD 0x01 /* bcd(1) or binary(0) counter */
#define IBMPC_HARDWARE_CHIPS_PIT825X_CW_M   0x0e /* counter mode bits */
#define IBMPC_HARDWARE_CHIPS_PIT825X_CW_RW  0x30 /* read/write/latch format bits */
#define IBMPC_HARDWARE_CHIPS_PIT825X_CW_SC  0xc0 /* counter select bits or read-back command */
#define IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_SC(cw)  (((cw) & IBMPC_HARDWARE_CHIPS_PIT825X_CW_SC) >> 6)
#define IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_RW(cw)  (((cw) & IBMPC_HARDWARE_CHIPS_PIT825X_CW_RW) >> 4)
#define IBMPC_HARDWARE_CHIPS_PIT825X_GET_CW_M(cw)   (((cw) & IBMPC_HARDWARE_CHIPS_PIT825X_CW_M)  >> 1)

/* latch command bits */
#define IBMPC_HARDWARE_CHIPS_PIT825X_LC_SC 0xc0 /* counter select bits */

/* read-back bits */
#define IBMPC_HARDWARE_CHIPS_PIT825X_RB_CNT(id) (1 << ((id) + 1))
#define IBMPC_HARDWARE_CHIPS_PIT825X_RB_CNTS    0x0e /* select counters indivisually */
#define IBMPC_HARDWARE_CHIPS_PIT825X_RB_STATUS  0x10 /* latch status of selected counters*/
#define IBMPC_HARDWARE_CHIPS_PIT825X_RB_COUNT   0x20 /* latch count of selected counters */

/* status byte bits */
#define IBMPC_HARDWARE_CHIPS_PIT825X_SB_BCD 0x01 /* bcd(1) or binary(0) counter */
#define IBMPC_HARDWARE_CHIPS_PIT825X_SB_M   0x0e /* counter mode bits */
#define IBMPC_HARDWARE_CHIPS_PIT825X_SB_RW  0x30 /* read/write/latch format bits */
#define IBMPC_HARDWARE_CHIPS_PIT825X_SB_NC  0x40 /* null count (1) or count available (0) */
#define IBMPC_HARDWARE_CHIPS_PIT825X_SB_OUT 0x80 /* state of out pin high(1) or low(0) */

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
