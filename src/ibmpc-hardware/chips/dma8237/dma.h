/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_DMA8237_DMA_H
#define IBMPC_HARDWARE_CHIPS_DMA8237_DMA_H
#include "ibmpc-hardware/chips/dma8237/dma8237_interface.h"

#define IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT 4
#define IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(state, flag) (!!((state) & (flag)))
#define IBMPC_HARDWARE_CHIPS_DMA8237_BIT_SET(destination, source) ((destination) |= (source))
#define IBMPC_HARDWARE_CHIPS_DMA8237_BIT_CLEAR(destination, source) ((destination) &= ~(source))
#define IBMPC_HARDWARE_CHIPS_DMA8237_BIT_MAKE(destination, source, enabled) \
    ((enabled) ? IBMPC_HARDWARE_CHIPS_DMA8237_BIT_SET((destination), (source)) : \
        IBMPC_HARDWARE_CHIPS_DMA8237_BIT_CLEAR((destination), (source)))
#define IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U8(value) ((lib_u8)(value))
#define IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U16(value) ((lib_u16)(value))

    typedef struct
    {

        lib_u16 baseAddr[IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT];  /* base address */
        lib_u16 baseCount[IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT]; /* base word count */
        lib_u16 currAddr[IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT];  /* current address */
        lib_u16 currCount[IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT]; /* current word count */
        lib_u8 mode[IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT];       /* mode register */

        lib_u8 command; /* command register */
        lib_u8 status;  /* status register */
        lib_u8 mask;    /* mask register */
        lib_u8 request; /* request register */
        /* Logical DACK state: set only after the controller accepts a
         * request for service, and cleared when that service releases. This
         * is not an electrical pin-level model. */
        lib_u8 acknowledged;
        lib_u8 temp;    /* temporary register */
        lib_u8 drx;     /* dreq id of highest priority */
        lib_bool flagMSB;       /* flip-flop for msb/lsb */
        lib_bool flagEOP;       /* end of process */
        lib_bool flagM2MWrite;  /* channel-0 read completed; channel-1 write next */
        lib_u8 phase;   /* Intel 8237A logical service phase */

        /* id of request in service in D5-D4, flag of in service in D0 */
        lib_u8 isr;
    } ibmpc_hardware_chips_dma8237_data;


struct ibmpc_hardware_chips_dma8237_device {
    ibmpc_hardware_chips_dma8237_data data;
};

/*
 * CMD:    DACK | DREQ | WS   | R    | TM   | CTRL | C0AD | M2M
 * MODE:   M1   | M0   | AIDS | AI   | TT1  | TT0  | CS1  | CS0
 * REQ:    x    | x    | x    | x    | DRQ3 | DRQ2 | DRQ1 | DRQ0
 * MASK:   x    | x    | x    | x    | DRQ3 | DRQ2 | DRQ1 | DRQ0
 * REQSC:  x    | x    | x    | x    | x    | SR   | CS1  | CS0
 * MASKSC: x    | x    | x    | x    | x    | SM   | CS1  | CS0
 * MASKAC: x    | x    | x    | x    | DRQ3 | DRQ2 | DRQ1 | DRQ0
 * STATUS: DRQ3 | DRQ2 | DRQ1 | DRQ0 | TC3  | TC2  | TC1  | TC0
 * ~ISR:   x    | x    | ISR1 | ISR0 | x    | x    | x    | IS
 */

/* command register bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_M2M 0x01    /* memory to memory */
#define IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_C0AD 0x02   /* channel 0 address hold */
#define IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_CTRL 0x04   /* controller disable(1) or enable(0) */
#define IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_TM 0x08     /* compressed(1) or normal(0) timing */
#define IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_R 0x10      /* rotating(1) or fixed(0) priority */
#define IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_WS 0x20     /* extended(1) or late(0) write selection */
#define IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_DREQSA 0x40 /* dreq sense active low(1) or high(0) */
#define IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_DACKSA 0x80 /* dack sense active high(1) or low(0) */

/* mode register bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MODE_CS 0x03   /* channel select */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MODE_TT 0x0c   /* transfer type */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MODE_AI 0x10   /* anto-initialization */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MODE_AIDS 0x20 /* address decrement(1) or increment(0) select */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MODE_M 0xc0    /* mode select */

/* request register bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(id) (1 << (id))

/* mask register bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MASK_VALID 0x0f
#define IBMPC_HARDWARE_CHIPS_DMA8237_MASK_DRQ(id) (1 << (id))

/* request single command bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_REQSC_CS 0x03 /* channel select */
#define IBMPC_HARDWARE_CHIPS_DMA8237_REQSC_SR 0x04 /* set(1) or reset(0) request bit */
#define IBMPC_HARDWARE_CHIPS_DMA8237_REQSC_VALID 0x07

/* mask single command bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MASKSC_CS 0x03 /* channel select */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MASKSC_SM 0x04 /* set(1) or clear(0) mask bit */

/* mask all command bits  */
#define IBMPC_HARDWARE_CHIPS_DMA8237_MASKAC_VALID 0x0f

/* status register bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_TC(id) (1 << (id))
#define IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_DRQ(id) (1 << ((id) + 4))
#define IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_TCS 0x0f
#define IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_DRQS 0xf0

/* in service register bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_ISR_IS 0x01  /* has request in service */
#define IBMPC_HARDWARE_CHIPS_DMA8237_ISR_ISR 0x30 /* id of request (channel) in service */

/* select mode register channel */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_MODE_CS(cmode) ((cmode) & IBMPC_HARDWARE_CHIPS_DMA8237_MODE_CS)
/* verify(0) or write(1) or read(2) or illegal(3) */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_MODE_TT(cmode) (((cmode) & IBMPC_HARDWARE_CHIPS_DMA8237_MODE_TT) >> 2)
/* demand(0) or single(1) or block(2) or cascade(3) mode select */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_MODE_M(cmode) (((cmode) & IBMPC_HARDWARE_CHIPS_DMA8237_MODE_M) >> 6)

/* tells if drq id is in request register */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_REQUEST_DRQ(creq, id) (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET((creq), IBMPC_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(id)))

/* select request register channel */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_REQSC_CS(creqsc) ((creqsc) & IBMPC_HARDWARE_CHIPS_DMA8237_REQSC_CS)

/* select mask register channel */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_MASKSC_CS(cmasksc) ((cmasksc) & IBMPC_HARDWARE_CHIPS_DMA8237_MASKSC_CS)

/* get terminal counter */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_STATUS_TC(cstatus, id) (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET((cstatus), IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_TC(id)))
/* get drq in status register */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_STATUS_DRQ(cstatus, id) (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET((cstatus), IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_DRQ(id)))
/* get all drqs in status register */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_STATUS_DRQS(cstatus) (((cstatus) & IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_DRQS) >> 4)

/* project defined vdma in-service-register bits */
#define IBMPC_HARDWARE_CHIPS_DMA8237_GET_ISR_ISR(cisr) (((cisr) & IBMPC_HARDWARE_CHIPS_DMA8237_ISR_ISR) >> 4)
#define IBMPC_HARDWARE_CHIPS_DMA8237_SET_ISR(cisr, id) ((cisr) = (IBMPC_HARDWARE_CHIPS_DMA8237_ISR_IS | ((id) << 4)))

#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_IDLE 0u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S1 1u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S2 2u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S3 3u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S4 4u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S11 5u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S12 6u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S13 7u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S14 8u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S21 9u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S22 10u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S23 11u
#define IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S24 12u


#endif
