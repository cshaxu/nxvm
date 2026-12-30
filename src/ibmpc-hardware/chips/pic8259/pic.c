/* Copyright 2012-2014 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/pic8259/pic.h"

/*
 * GetRegTopId: Internal function
 * Returns id of highest priority interrupt
 * Returns 0x08 if reg is null
 */
static lib_u8 ibmpc_hardware_chips_pic8259_GetRegTopId(const ibmpc_hardware_chips_pic8259_device *rpic, lib_u8 reg) {
    lib_u8 id = 0;
    if (reg == 0u) {
        return 0x08;
    }
    reg = (reg << (IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT - (rpic->data.irx))) | (reg>> (rpic->data.irx));
    while ((id < IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT) && !((reg >> id) & 1u)) {
        id++;
    }
    return (id + rpic->data.irx) % IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT;
}
static lib_u8 ibmpc_hardware_chips_pic8259_pending_requests(const ibmpc_hardware_chips_pic8259_device *pic)
{
    return pic->data.irr | pic->data.cascade_irr;
}

lib_status ibmpc_hardware_chips_pic8259_capture_registers(const ibmpc_hardware_chips_pic8259_device *pic,
    ibmpc_hardware_chips_pic8259_register_state *out_state)
{
    if (pic == LIB_NULL || out_state == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_state = (ibmpc_hardware_chips_pic8259_register_state) {
        ibmpc_hardware_chips_pic8259_pending_requests(pic), pic->data.imr, pic->data.isr
    };
    return LIB_STATUS_OK;
}

/*
 * RespondINTR: Internal function
 * Acknowledges the selected request by moving it to ISR.
 */
static void ibmpc_hardware_chips_pic8259_RespondINTR(ibmpc_hardware_chips_pic8259_device *rpic, lib_u8 id,
    lib_u8 cascade_request) {
    IBMPC_HARDWARE_CHIPS_PIC8259_BIT_SET(rpic->data.isr, IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(id)); /* put lib_i32 into ISR */
    if (cascade_request) {
        IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(rpic->data.cascade_irr, IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(id));
    } else if (!IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_LTIM) ||
        !IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->input_levels, IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(id))) {
        IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(rpic->data.irr, IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(id));
    }
    if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_AEOI)) {
        /* Auto EOI Mode */
        IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(rpic->data.isr, IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(id));
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.ocw2, IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_R)) {
            /* Rotate Mode */
            rpic->data.irx = (id + 1) % IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT;
        }
    }
}

static void ibmpc_hardware_chips_pic8259_begin_initialization(ibmpc_hardware_chips_pic8259_device *pic,
    lib_u8 icw1)
{
    pic->data.irr = 0u;
    pic->data.imr = 0u;
    pic->data.isr = 0u;
    pic->data.icw1 = icw1;
    pic->data.icw2 = 0u;
    pic->data.icw3 = 0u;
    pic->data.icw4 = 0u;
    pic->data.ocw2 = 0u;
    pic->data.ocw3 = IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RR;
    pic->data.irx = 0u;
    pic->data.cascade_irr = 0u;
    lib_memory_set(pic->data.unmask_remaining_ticks, 0u,
        sizeof(pic->data.unmask_remaining_ticks));
    pic->data.status = IBMPC_HARDWARE_CHIPS_PIC8259_ICW2;
}

static lib_u8 ibmpc_hardware_chips_pic8259_eoi_service(const ibmpc_hardware_chips_pic8259_device *pic)
{
    lib_u8 effective_isr = pic->data.isr;

    if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_SMM)) {
        effective_isr &= ~pic->data.imr;
    }
    return ibmpc_hardware_chips_pic8259_GetRegTopId(pic, effective_isr);
}

static lib_bool ibmpc_hardware_chips_pic8259_is_level(const ibmpc_hardware_chips_pic8259_device *pic)
{
    return pic != LIB_NULL && IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_LTIM);
}

/*
 * io_read_00x0
 * PIC provide POLL, IRR, ISR based on OCW3
 * Reference: 16-32.PDF, Page 192
 * Reference: PC.PDF, Page 950
 */
static void ibmpc_hardware_chips_pic8259_io_read_00x0(ibmpc_hardware_chips_pic8259_device *rpic, lib_u8 *io_value) {
    ibmpc_hardware_chips_pic8259_request request;

    if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_P)) {
        /* P=1 (Poll Command) */
        if (ibmpc_hardware_chips_pic8259_select(rpic, &request) != LIB_STATUS_OK) {
            /* set all bits to 0 if there's no interrupt in queue */
            *io_value = 0u;
        } else {
            /* A poll read acknowledges the selected controller request. */
            *io_value = IBMPC_HARDWARE_CHIPS_PIC8259_POLL_I | request.line;
            ibmpc_hardware_chips_pic8259_RespondINTR(rpic, request.line, request.cascade);
        }
        IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(rpic->data.ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_P);
    } else {
        switch (rpic->data.ocw3 & (IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RR | IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RIS)) {
        case 0x02:
            /* RR=1, RIS=0, Read IRR */
            *io_value = ibmpc_hardware_chips_pic8259_pending_requests(rpic);
            break;
        case 0x03:
            /* RR=1, RIS=1, Read ISR */
            *io_value = rpic->data.isr;
            break;
        default:
            /* RR=0, No Operation */
            break;
        }
    }
}
/*
 * io_write_00x0
 * PIC get ICW1, OCW2, OCW3
 * Reference: 16-32.PDF, Page 184
 * Reference: PC.PDF, Page 950
 */
static void ibmpc_hardware_chips_pic8259_io_write_00x0(ibmpc_hardware_chips_pic8259_device *rpic, lib_u8 *io_value) {
    lib_u8 id;
    if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(*io_value, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_I)) {
        /* ICW1 (D4=1) */
        ibmpc_hardware_chips_pic8259_begin_initialization(rpic, *io_value);
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_IC4)) {
            /* D0=1, IC4=1 */
        } else {
            /* D0=0, IC4=0 */
            rpic->data.icw4 = 0u;
        }
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_SNGL)) {
            /* D1=1, SNGL=1, ICW3=0 */
        } else {
            /* D1=0, SNGL=0, ICW3=1 */
        }
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_LTIM)) {
            /* D3=1, LTIM=1, Level Triggered Mode */
        } else {
            /* D3=0, LTIM=0, Edge  Triggered Mode */
        }
    } else {
        /* OCWs (D4=0) */
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(*io_value, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_I)) {
            /* OCW3 (D3=1) */
            lib_u8 old_ocw3 = rpic->data.ocw3;
            lib_u8 ocw3 = *io_value;

            if (!IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RR)) {
                ocw3 = (ocw3 & ~(IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RR | IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RIS)) |
                    (old_ocw3 & (IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RR | IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RIS));
            }
            if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(*io_value, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_ESMM)) {
                /* ESMM=1: Enable Special Mask Mode */
                rpic->data.ocw3 = ocw3;
                if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_SMM)) {
                    /* SMM=1: Set Special Mask Mode */
                } else {
                    /* SMM=0: Clear Sepcial Mask Mode */
                }
            } else {
                /* ESMM=0: Keep SMM */
                rpic->data.ocw3 = (old_ocw3 & IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_SMM) |
                    (ocw3 & ~IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_SMM);
            }
        } else {
            /* OCW2 (D3=0) */
            switch (*io_value & (IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_EOI | IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_SL | IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_R)) {
            /* D7=R, D6=SL, D5=EOI(End Of Interrupt) */
            case 0x80:
                /* 100: Set (Rotate Priorities in Auto EOI Mode) */
                if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_AEOI)) {
                    rpic->data.ocw2 = *io_value;
                }
                break;
            case 0x00:
                /* 000: Clear (Rotate Priorities in Auto EOI Mode) */
                if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_AEOI)) {
                    rpic->data.ocw2 = *io_value;
                }
                /* Bug in easyVM (0x00 ?= 0x20) */
                break;
            case 0x20:
                /* 001: Non-specific EOI Command */
                /* Set bit of highest priority interrupt in ISR to 0,
                 IR0 > IR1 > IR2(IR8 > ... > IR15) > IR3 > ... > IR7 */
                id = ibmpc_hardware_chips_pic8259_eoi_service(rpic);
                if (id != IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT) {
                    IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(rpic->data.isr, IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(id));
                }
                break;
            case 0x60:
                /* 011: Specific EOI Command */
                if (rpic->data.isr) {
                    /* Get L2,L1,L0 */
                    id = *io_value & IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_L;
                    IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(rpic->data.isr, IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(id));
                }
                /* Bug in easyVM: "isr &= (1 << i)" */
                break;
            case 0xa0:
                /* 101: Rotate Priorities on Non-specific EOI */
                id = ibmpc_hardware_chips_pic8259_eoi_service(rpic);
                if (id != IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT) {
                    IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(rpic->data.isr, IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(id));
                    rpic->data.irx = (id + 1) % IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT;
                }
                break;
            case 0xe0:
                /* 111: Rotate Priority on Specific EOI Command */
                id = *io_value & IBMPC_HARDWARE_CHIPS_PIC8259_OCW2_L;
                IBMPC_HARDWARE_CHIPS_PIC8259_BIT_CLEAR(rpic->data.isr, IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(id));
                rpic->data.irx = (id + 1u) % IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT;
                break;
            case 0xc0:
                /* 110: Set Priority (does not reset current ISR bit) */
                rpic->data.irx = (IBMPC_HARDWARE_CHIPS_PIC8259_GET_OCW2_L(*io_value) + 1) % IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT;
                break;
            case 0x40:
                /* 010: No Operation */
                break;
            default:
                break;
            }
        }
    }
}
/*
 * io_read_00x1
 * PIC provide IMR
 * Reference: 16-32.PDF, Page 184
 */
static void ibmpc_hardware_chips_pic8259_io_read_00x1(ibmpc_hardware_chips_pic8259_device *rpic, lib_u8 *io_value) {
    *io_value = rpic->data.imr;
}
/*
 * io_write_00x1
 * PIC get ICW2, ICW3, ICW4, OCW1 after ICW1
 */
static void ibmpc_hardware_chips_pic8259_io_write_00x1(ibmpc_hardware_chips_pic8259_device *rpic, lib_u8 *io_value) {
    lib_u8 previous_imr;
    lib_u8 released;
    lib_u8 id;

    switch (rpic->data.status) {
    case IBMPC_HARDWARE_CHIPS_PIC8259_ICW2:
        rpic->data.icw2 = *io_value & IBMPC_HARDWARE_CHIPS_PIC8259_ICW2_VALID;
        if (!IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_SNGL)) {
            /* ICW1.SNGL=0, ICW3=1 */
            rpic->data.status = IBMPC_HARDWARE_CHIPS_PIC8259_ICW3;
        } else if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_IC4)) {
            /* ICW1.SNGL=1, IC4=1 */
            rpic->data.status = IBMPC_HARDWARE_CHIPS_PIC8259_ICW4;
        } else {
            /* ICW1.SNGL=1, IC4=0 */
            rpic->data.status = IBMPC_HARDWARE_CHIPS_PIC8259_OCW1;
        }
        break;
    case IBMPC_HARDWARE_CHIPS_PIC8259_ICW3:
        rpic->data.icw3 = *io_value;
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_IC4)) {
            /* ICW1.IC4=1 */
            rpic->data.status = IBMPC_HARDWARE_CHIPS_PIC8259_ICW4;
        } else {
            rpic->data.status = IBMPC_HARDWARE_CHIPS_PIC8259_OCW1;
        }
        break;
    case IBMPC_HARDWARE_CHIPS_PIC8259_ICW4:
        rpic->data.icw4 = *io_value & IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_VALID;
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_UPM)) {
            /* uPM=1, 16-bit 80x86 */
        } else {
            /* uPM=0, 8-bit 8080/8085 */
        }
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_AEOI)) {
            /* AEOI=1, Automatic End of Interrupt */
        } else {
            /* AEOI=0, Non-automatic End of Interrupt */
        }
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_BUF)) {
            /* BUF=1, Buffer */
            if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_MS)) {
                /* M/S=1, Master 8259A */
            } else {
                /* M/S=0, Slave 8259A */
            }
        } else {
            /* BUF=0, Non-buffer */
        }
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(rpic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_SFNM)) {
            /* SFNM=1, Special Fully Nested Mode */
        } else {
            /* SFNM=0, Non-special Fully Nested Mode */
        }
        rpic->data.status = IBMPC_HARDWARE_CHIPS_PIC8259_OCW1;
        break;
    case IBMPC_HARDWARE_CHIPS_PIC8259_OCW1:
        previous_imr = rpic->data.imr;
        rpic->data.imr = *io_value;
        released = previous_imr & ~rpic->data.imr &
            ibmpc_hardware_chips_pic8259_pending_requests(rpic);
        for (id = 0u; id < IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT; ++id) {
            if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(released, IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(id))) {
                rpic->data.unmask_remaining_ticks[id] =
                    rpic->data.unmask_delivery_ticks[id];
            }
        }
        break;
    default:
        break;
    }
}

lib_bool ibmpc_hardware_chips_pic8259_advance(ibmpc_hardware_chips_pic8259_device *pic, lib_u64 elapsed_ticks)
{
    lib_bool released = LIB_FALSE;

    if (pic == LIB_NULL || elapsed_ticks == 0u) return LIB_FALSE;
    if ((pic->data.unmask_remaining_ticks[0] | pic->data.unmask_remaining_ticks[1] |
         pic->data.unmask_remaining_ticks[2] | pic->data.unmask_remaining_ticks[3] |
         pic->data.unmask_remaining_ticks[4] | pic->data.unmask_remaining_ticks[5] |
         pic->data.unmask_remaining_ticks[6] | pic->data.unmask_remaining_ticks[7]) == 0u) return LIB_FALSE;
    const lib_u32 step = elapsed_ticks > LIB_UINT32_MAX ?
        LIB_UINT32_MAX : (lib_u32)elapsed_ticks;
    for (lib_u8 id = 0u; id < IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT; ++id) {
        if (step >= pic->data.unmask_remaining_ticks[id]) {
            released |= pic->data.unmask_remaining_ticks[id] != 0u;
            pic->data.unmask_remaining_ticks[id] = 0u;
        } else {
            pic->data.unmask_remaining_ticks[id] -= step;
        }
    }
    return released;
}

lib_status ibmpc_hardware_chips_pic8259_create(lib_bool cascade_master, ibmpc_hardware_chips_pic8259_device **out_pic)
{
    ibmpc_hardware_chips_pic8259_device *pic;
    if (out_pic == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_pic = LIB_NULL;
    pic = lib_allocate_zero(1u, sizeof(*pic));
    if (pic == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    pic->cascade_master = cascade_master;
    ibmpc_hardware_chips_pic8259_reset(pic);
    *out_pic = pic;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_pic8259_destroy(ibmpc_hardware_chips_pic8259_device *pic)
{
    lib_release(pic);
}

void ibmpc_hardware_chips_pic8259_reset(ibmpc_hardware_chips_pic8259_device *pic)
{
    lib_u32 timing[IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT];
    if (pic == LIB_NULL) return;
    lib_memory_copy(timing, pic->data.unmask_delivery_ticks, sizeof(timing));
    lib_memory_set(&pic->data, 0u, sizeof(pic->data));
    lib_memory_copy(pic->data.unmask_delivery_ticks, timing, sizeof(timing));
    pic->data.status = IBMPC_HARDWARE_CHIPS_PIC8259_ICW1;
    pic->data.ocw3 = IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RR;
    pic->input_levels = 0u;
}

void ibmpc_hardware_chips_pic8259_read_register(ibmpc_hardware_chips_pic8259_device *pic, lib_u8 selector, lib_u8 *io_value)
{
    if (pic == LIB_NULL || io_value == LIB_NULL) return;
    if (selector == 0u) ibmpc_hardware_chips_pic8259_io_read_00x0(pic, io_value);
    else if (selector == 1u) ibmpc_hardware_chips_pic8259_io_read_00x1(pic, io_value);
}

void ibmpc_hardware_chips_pic8259_write_register(ibmpc_hardware_chips_pic8259_device *pic, lib_u8 selector, lib_u8 value)
{
    if (pic == LIB_NULL) return;
    if (selector == 0u) ibmpc_hardware_chips_pic8259_io_write_00x0(pic, &value);
    else if (selector == 1u) ibmpc_hardware_chips_pic8259_io_write_00x1(pic, &value);
}

void ibmpc_hardware_chips_pic8259_set_inputs(ibmpc_hardware_chips_pic8259_device *pic, lib_u8 levels,
    lib_u8 asserted_requests, lib_u8 cascade_lines)
{
    if (pic == LIB_NULL) return;
    /* The request latch follows a falling input until INTA freezes it.
     * This also applies when the edge-triggered input is masked. */
    pic->data.irr &= ~(pic->input_levels & ~levels);
    if (ibmpc_hardware_chips_pic8259_is_level(pic)) {
        pic->data.irr |= levels;
    }
    pic->input_levels = levels;
    pic->data.irr |= asserted_requests;
    pic->data.cascade_irr = !pic->cascade_master ||
        IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_SNGL) ?
        0u : (lib_u8)(cascade_lines & pic->data.icw3);
}

lib_bool ibmpc_hardware_chips_pic8259_cascade_address(const ibmpc_hardware_chips_pic8259_device *pic, lib_u8 *out_address)
{
    if (pic == LIB_NULL || out_address == LIB_NULL ||
        IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_SNGL)) return LIB_FALSE;
    *out_address = pic->data.icw3 & 0x07u;
    return LIB_TRUE;
}

lib_status ibmpc_hardware_chips_pic8259_select(const ibmpc_hardware_chips_pic8259_device *pic, ibmpc_hardware_chips_pic8259_request *out_request)
{
    lib_u8 offset;
    lib_u8 id;
    lib_u8 pending;
    lib_bool cascade;
    if (pic == LIB_NULL || out_request == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (pic->data.status != IBMPC_HARDWARE_CHIPS_PIC8259_OCW1) return LIB_STATUS_INVALID_STATE;
    pending = ibmpc_hardware_chips_pic8259_pending_requests(pic) & ~pic->data.imr;
    if (pending == 0u) return LIB_STATUS_INVALID_STATE;
    const lib_u8 service = ibmpc_hardware_chips_pic8259_eoi_service(pic);
    const lib_u8 service_rank = service == IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT ? IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT :
        (lib_u8)((service + IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT - pic->data.irx) % IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT);
    for (offset = 0u; offset < IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT; ++offset) {
        id = (lib_u8)((pic->data.irx + offset) % IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT);
        if (pic->data.unmask_remaining_ticks[id] != 0u ||
            !IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pending,
                IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(id))) continue;
        cascade = pic->cascade_master &&
            IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.cascade_irr, IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(id));
        /* Special Mask can only move the in-service rank lower. A blocked
         * cascade can share the highest raw ISR line only at equal rank. */
        if (offset >= service_rank &&
            !(cascade && offset == service_rank &&
                IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.icw4, IBMPC_HARDWARE_CHIPS_PIC8259_ICW4_SFNM) &&
                ibmpc_hardware_chips_pic8259_GetRegTopId(pic, pic->data.isr) == id)) continue;
        if (pic->cascade_master && !cascade &&
            !IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.icw1, IBMPC_HARDWARE_CHIPS_PIC8259_ICW1_SNGL) &&
            IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.icw3, IBMPC_HARDWARE_CHIPS_PIC8259_ICW3_S(id))) continue;
        out_request->line = id;
        out_request->vector = (lib_u8)(id | pic->data.icw2);
        out_request->cascade = cascade;
        return LIB_STATUS_OK;
    }
    return LIB_STATUS_INVALID_STATE;
}

ibmpc_hardware_chips_pic8259_request ibmpc_hardware_chips_pic8259_acknowledge(ibmpc_hardware_chips_pic8259_device *pic)
{
    ibmpc_hardware_chips_pic8259_request request = { 7u, 0u, LIB_FALSE };
    if (pic == LIB_NULL) return request;
    if (ibmpc_hardware_chips_pic8259_select(pic, &request) == LIB_STATUS_OK) {
        ibmpc_hardware_chips_pic8259_RespondINTR(pic, request.line, request.cascade);
    } else if (pic->data.status == IBMPC_HARDWARE_CHIPS_PIC8259_OCW1) {
        request.vector = (lib_u8)(pic->data.icw2 | 7u);
    }
    return request;
}

void ibmpc_hardware_chips_pic8259_set_irq_timing(ibmpc_hardware_chips_pic8259_device *pic, const lib_u32 ticks[8])
{
    if (pic == LIB_NULL || ticks == LIB_NULL) return;
    lib_memory_copy(pic->data.unmask_delivery_ticks, ticks,
        sizeof(pic->data.unmask_delivery_ticks));
}

lib_status ibmpc_hardware_chips_pic8259_ticks_until_event(const ibmpc_hardware_chips_pic8259_device *pic, lib_u64 *out_ticks)
{
    lib_u64 ticks = LIB_UINT64_MAX;
    lib_u8 id;
    lib_u8 pending;
    if (pic == LIB_NULL || out_ticks == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    pending = ibmpc_hardware_chips_pic8259_pending_requests(pic) & ~pic->data.imr;
    if (pending == 0u) return LIB_STATUS_INVALID_STATE;
    for (id = 0u; id < IBMPC_HARDWARE_CHIPS_PIC8259_MAX_IRQ_COUNT; ++id) {
        if (IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pending, IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(id)) &&
            pic->data.unmask_remaining_ticks[id] != 0u &&
            pic->data.unmask_remaining_ticks[id] < ticks)
            ticks = pic->data.unmask_remaining_ticks[id];
    }
    if (ticks == LIB_UINT64_MAX) return LIB_STATUS_INVALID_STATE;
    *out_ticks = ticks;
    return LIB_STATUS_OK;
}
