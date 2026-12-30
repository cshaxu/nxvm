/* Copyright 2012-2014 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_PIC8259_PIC_H
#define IBMPC_HARDWARE_CHIPS_PIC8259_PIC_H
#include "ibmpc-hardware/chips/pic8259/pic8259_interface.h"

#define IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(state, flag) (!!((state) & (flag)))
#define IBMPC_HARDWARE_CHIPS_PIC8259_BIT_SET(destination, source) ((destination) |= (source))
#define IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(destination, source) ((destination) &= ~(source))

typedef enum {IBMPC_HARDWARE_CHIPS_PIC8259_ICW1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW2, IBMPC_HARDWARE_CHIPS_PIC8259_ICW3, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4, IBMPC_HARDWARE_CHIPS_PIC8259_OCW1} ibmpc_hardware_chips_pic8259_init_status;

#define IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT 8
typedef struct {
    lib_u8 irr;  /* Interrupt Request Register */
    lib_u8 imr;  /* Interrupt Mask Register */
    lib_u8 isr;  /* In Service Register */
    lib_u8 icw1, icw2, icw3, icw4, ocw2, ocw3; /* command words */
    ibmpc_hardware_chips_pic8259_init_status status; /* initialization status */
    lib_u8 irx; /* id of current top potential ir */
    lib_u8 cascade_irr; /* paired slave's synthesized request */
    lib_u32 unmask_delivery_ticks[IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT];
    lib_u32 unmask_remaining_ticks[IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT];
} ibmpc_hardware_chips_pic8259_data;


struct ibmpc_hardware_chips_pic8259_device {
    ibmpc_hardware_chips_pic8259_data data;
    lib_u8 input_levels;
    lib_bool cascade_master;
};

/*
 * IRR: IRQ7 | IRQ6 | IRQ5 | IRQ4 | IRQ3 | IRQ2 | IRQ1 | IRQ0
 * IMR: IRQ7 | IRQ6 | IRQ5 | IRQ4 | IRQ3 | IRQ2 | IRQ1 | IRQ0
 * ISR: IRQ7 | IRQ6 | IRQ5 | IRQ4 | IRQ3 | IRQ2 | IRQ1 | IRQ0
 */

/* interrupt request register bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(id) (1 << (id))

/* interrupt mask register bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_IMR_IRQ(id) (1 << (id))

/* in-service request register bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(id) (1 << (id))

/*
 * ICW1: 0  | 0    | 0   | I    | LTIM | x   | SNGL | IC4
 * ICW2: T7 | T6   | T5  | T4   | T3   | x   | x    | x
 * ICW3: S7 | S6   | S5  | S4   | S3   | S2  | S1   | S0   (master)
 * ICW3: x  | x    | x   | x    | x    | ID2 | ID1  | ID0  (slave)
 * ICW4: 0  | 0    | 0   | SFNM | BUF  | M/S | AEOI | uPM
 * OCW1: M7 | M6   | M5  | M4   | M3   | M2  | M1   | M0
 * OCW2: R  | SL   | EOI | 0    | 0    | L2  | L1   | L0
 * OCW3: 0  | ESMM | SMM | 0    | I    | P   | RR   | RIS
 * POLL: I  | x    | x   | x    | x    | W2  | W1   | W0
 */

/* ICW1 bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_IC4  0x01 /* ICW4 is needed */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_SNGL 0x02 /* single(1) 8259 or cascading(0) 8259's */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_LTIM 0x08 /* level(1) or edge(0) triggered mode */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_I    0x10 /* must be 1 for icw1 */

/* ICW2 bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW2_VALID 0xf8 /* A7-A3 of x86 interrupt vector */

/* ICW3 master bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW3_S(id) (1 << (id)) /* lib_i32 req id has slave (1) or not(0) */

/* ICW4 bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_UPM   0x01 /* uPM */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_AEOI  0x02 /* auto end of interrupt */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_MS    0x04 /* master(1) or slave(0) */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_BUF   0x08 /* buffered(1) or not(0) */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_SFNM  0x10 /* special fully nested mode (1) or sequential (0) */
#define IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_VALID 0x1f

/* OCW1 bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW1_IMR(id) (1 << (id)) /* irq id is masked */

/* OCW2 bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_L   0x07 /* interrupt request level to act upon */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_EOI 0x20 /* eoi type */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_SL  0x40 /* specific eoi command */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_R   0x80 /* rotate priority */
#define IBMPC_HARDWARE_CHIPS_PIC8259_GET_OCW2_L(cocw2) ((cocw2) & IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_L)

/* OCW3 bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RIS  0x01 /* read irr(1) or isr(0) on next read */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RR   0x02 /* act(1) on value of bit 0 or no(0) action if bit 0 set */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_P    0x04 /* poll command issued(1) or not(0) */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_I    0x08 /* must be 1 for ocw3 */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_SMM  0x20 /* set(1) or reset(0) special mask */
#define IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_ESMM 0x40 /* act(1) on value of bit 5 or no(0) action if bit 5 set */

/* POLL bits */
#define IBMPC_HARDWARE_CHIPS_PIC8259_POLL_I 0x80 /* must be 1 for poll command */


#endif
