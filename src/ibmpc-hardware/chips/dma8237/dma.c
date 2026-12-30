/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/dma8237/dma.h"

void ibmpc_hardware_chips_dma8237_reset(ibmpc_hardware_chips_dma8237_device *rdma) {
    /* Reset does not clear the programmed address, count or mode registers. */
    rdma->data.command = 0u;
    rdma->data.status = 0u;
    rdma->data.mask = IBMPC_HARDWARE_CHIPS_DMA8237_MASK_VALID;
    rdma->data.request = 0u;
    rdma->data.acknowledged = 0u;
    rdma->data.temp = 0u;
    rdma->data.drx = 0u;
    rdma->data.flagMSB = LIB_FALSE;
    rdma->data.flagEOP = LIB_FALSE;
    rdma->data.flagM2MWrite = LIB_FALSE;
    rdma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_IDLE;
    rdma->data.isr = 0u;
}


void ibmpc_hardware_chips_dma8237_grant(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 channel, lib_bool cascade)
{
    IBMPC_HARDWARE_CHIPS_DMA8237_SET_ISR(dma->data.isr, channel);
    IBMPC_HARDWARE_CHIPS_DMA8237_BIT_SET(dma->data.acknowledged, IBMPC_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(channel));
    dma->data.phase = channel == 0u && IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command,
        IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_M2M) ? IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S11 : IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S1;
    if (cascade && IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command, IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_R)) {
        dma->data.drx = (channel + 1u) % IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
    }
}

void ibmpc_hardware_chips_dma8237_release(ibmpc_hardware_chips_dma8237_device *dma)
{
    if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, IBMPC_HARDWARE_CHIPS_DMA8237_ISR_IS)) {
        IBMPC_HARDWARE_CHIPS_DMA8237_BIT_CLEAR(dma->data.acknowledged,
            IBMPC_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(IBMPC_HARDWARE_CHIPS_DMA8237_GET_ISR_ISR(dma->data.isr)));
    }
    dma->data.flagM2MWrite = LIB_FALSE;
    dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_IDLE;
    dma->data.isr = 0u;
}


static void ibmpc_hardware_chips_dma8237_read_address(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 *io_value, lib_u8 channel)
{
    *io_value = !dma->data.flagMSB ?
        IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U8(dma->data.currAddr[channel]) :
        IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U8(dma->data.currAddr[channel] >> 8);
    dma->data.flagMSB = !dma->data.flagMSB;
}

static void ibmpc_hardware_chips_dma8237_read_count(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 *io_value, lib_u8 channel)
{
    *io_value = !dma->data.flagMSB ?
        IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U8(dma->data.currCount[channel]) :
        IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U8(dma->data.currCount[channel] >> 8);
    dma->data.flagMSB = !dma->data.flagMSB;
}

static void ibmpc_hardware_chips_dma8237_write_address(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 value, lib_u8 channel)
{
    if (!dma->data.flagMSB) {
        dma->data.baseAddr[channel] = IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U16(value);
    } else {
        dma->data.baseAddr[channel] |= IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U16(value << 8);
    }
    dma->data.currAddr[channel] = dma->data.baseAddr[channel];
    dma->data.flagMSB = !dma->data.flagMSB;
}

static void ibmpc_hardware_chips_dma8237_write_count(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 value, lib_u8 channel)
{
    if (!dma->data.flagMSB) {
        dma->data.baseCount[channel] = IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U16(value);
    } else {
        dma->data.baseCount[channel] |= IBMPC_HARDWARE_CHIPS_DMA8237_MASK_U16(value << 8);
    }
    dma->data.currCount[channel] = dma->data.baseCount[channel];
    dma->data.flagMSB = !dma->data.flagMSB;
}

static void ibmpc_hardware_chips_dma8237_write_request(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 value)
{
    IBMPC_HARDWARE_CHIPS_DMA8237_BIT_MAKE(dma->data.request,
        IBMPC_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(IBMPC_HARDWARE_CHIPS_DMA8237_GET_REQSC_CS(value)),
        IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(value, IBMPC_HARDWARE_CHIPS_DMA8237_REQSC_SR));
}

static void ibmpc_hardware_chips_dma8237_write_mask(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 value)
{
    IBMPC_HARDWARE_CHIPS_DMA8237_BIT_MAKE(dma->data.mask,
        IBMPC_HARDWARE_CHIPS_DMA8237_MASK_DRQ(IBMPC_HARDWARE_CHIPS_DMA8237_GET_MASKSC_CS(value)),
        IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(value, IBMPC_HARDWARE_CHIPS_DMA8237_MASKSC_SM));
}


static lib_u8 ibmpc_hardware_chips_dma8237_GetRegTopId(const ibmpc_hardware_chips_dma8237_device *rdma, lib_u8 reg) {
    lib_u8 id = 0;
    if (reg == 0u) {
        return 0x08;
    }
    reg = (reg << (IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT - (rdma->data.drx))) | (reg >> (rdma->data.drx));
    while ((id < IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT) && !((reg >> id) & 1u)) {
        id++;
    }
    return (id + rdma->data.drx) % IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
}

static lib_bool ibmpc_hardware_chips_dma8237_software_request_is_valid(const ibmpc_hardware_chips_dma8237_device *dma,
    lib_u8 channel)
{
    return IBMPC_HARDWARE_CHIPS_DMA8237_GET_REQUEST_DRQ(dma->data.request, channel) &&
        (IBMPC_HARDWARE_CHIPS_DMA8237_GET_MODE_M(dma->data.mode[channel]) == 0x02u ||
            (channel == 0u && IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command,
                IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_M2M)));
}

static lib_u8 ibmpc_hardware_chips_dma8237_pending_requests(const ibmpc_hardware_chips_dma8237_device *dma)
{
    lib_u8 pending = IBMPC_HARDWARE_CHIPS_DMA8237_GET_STATUS_DRQS(dma->data.status) &
        (lib_u8)~dma->data.mask;
    lib_u8 channel;

    if (dma->data.request == 0u) return pending;
    for (channel = 0u; channel < IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT; ++channel) {
        if (ibmpc_hardware_chips_dma8237_software_request_is_valid(dma, channel)) {
            IBMPC_HARDWARE_CHIPS_DMA8237_BIT_SET(pending, IBMPC_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(channel));
        }
    }
    return pending;
}

static void ibmpc_hardware_chips_dma8237_IncreaseCurrAddr(ibmpc_hardware_chips_dma8237_device *rdma, lib_u8 id) {
    rdma->data.currAddr[id]++;
}
static void ibmpc_hardware_chips_dma8237_DecreaseCurrAddr(ibmpc_hardware_chips_dma8237_device *rdma, lib_u8 id) {
    rdma->data.currAddr[id]--;
}


lib_status ibmpc_hardware_chips_dma8237_create(ibmpc_hardware_chips_dma8237_device **out_dma)
{
    ibmpc_hardware_chips_dma8237_device *dma;
    if (out_dma == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_dma = LIB_NULL;
    dma = lib_allocate_zero(1u, sizeof(*dma));
    if (dma == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    ibmpc_hardware_chips_dma8237_reset(dma);
    *out_dma = dma;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_dma8237_destroy(ibmpc_hardware_chips_dma8237_device *dma)
{
    lib_release(dma);
}

void ibmpc_hardware_chips_dma8237_read_register(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 selector, lib_u8 *io_value)
{
    if (selector < 8u) {
        if ((selector & 1u) == 0u) ibmpc_hardware_chips_dma8237_read_address(dma, io_value, selector >> 1);
        else ibmpc_hardware_chips_dma8237_read_count(dma, io_value, selector >> 1);
    } else if (selector == 8u) {
        *io_value = dma->data.status | (lib_u8)(dma->data.request << 4u);
        IBMPC_HARDWARE_CHIPS_DMA8237_BIT_CLEAR(dma->data.status, IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_TCS);
    } else if (selector == 13u) {
        *io_value = dma->data.temp;
    }
}

void ibmpc_hardware_chips_dma8237_write_register(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 selector, lib_u8 value)
{
    if (selector < 8u) {
        if ((selector & 1u) == 0u) ibmpc_hardware_chips_dma8237_write_address(dma, value, selector >> 1);
        else ibmpc_hardware_chips_dma8237_write_count(dma, value, selector >> 1);
        return;
    }
    switch (selector) {
    case 8u: dma->data.command = value; break;
    case 9u: ibmpc_hardware_chips_dma8237_write_request(dma, value); break;
    case 10u: ibmpc_hardware_chips_dma8237_write_mask(dma, value); break;
    case 11u: dma->data.mode[IBMPC_HARDWARE_CHIPS_DMA8237_GET_MODE_CS(value)] = value; break;
    case 12u: dma->data.flagMSB = LIB_FALSE; break;
    case 13u: ibmpc_hardware_chips_dma8237_reset(dma); break;
    case 14u: dma->data.mask = 0u; break;
    case 15u: dma->data.mask = value & IBMPC_HARDWARE_CHIPS_DMA8237_MASKAC_VALID; break;
    default: break;
    }
}

void ibmpc_hardware_chips_dma8237_set_request(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 channel, lib_bool asserted)
{
    if (channel < IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT) {
        IBMPC_HARDWARE_CHIPS_DMA8237_BIT_MAKE(dma->data.status, IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_DRQ(channel), asserted);
    }
}

void ibmpc_hardware_chips_dma8237_terminate(ibmpc_hardware_chips_dma8237_device *dma)
{
    dma->data.flagEOP = LIB_TRUE;
}

ibmpc_hardware_chips_dma8237_signals ibmpc_hardware_chips_dma8237_get_signals(const ibmpc_hardware_chips_dma8237_device *dma)
{
    ibmpc_hardware_chips_dma8237_signals signals;
    signals.enabled = !IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command, IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_CTRL);
    signals.requests = ibmpc_hardware_chips_dma8237_pending_requests(dma);
    signals.active_channel = IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, IBMPC_HARDWARE_CHIPS_DMA8237_ISR_IS) ?
        IBMPC_HARDWARE_CHIPS_DMA8237_GET_ISR_ISR(dma->data.isr) : IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
    return signals;
}

lib_u8 ibmpc_hardware_chips_dma8237_select(const ibmpc_hardware_chips_dma8237_device *dma, lib_u8 requests)
{
    requests &= IBMPC_HARDWARE_CHIPS_DMA8237_MASK_VALID;
    return requests ? ibmpc_hardware_chips_dma8237_GetRegTopId(dma, requests) : IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
}
static lib_bool ibmpc_hardware_chips_dma8237_Transmission(ibmpc_hardware_chips_dma8237_device *dma, const ibmpc_hardware_chips_dma8237_bus *bus,
    lib_u8 channel)
{
    lib_u8 kind = IBMPC_HARDWARE_CHIPS_DMA8237_GET_MODE_TT(dma->data.mode[channel]);
    lib_u8 byte = 0u;

    if (kind == 3u || bus->cycle(bus->context, (ibmpc_hardware_chips_dma8237_cycle)kind, channel,
            dma->data.currAddr[channel], &byte) != LIB_STATUS_OK) {
        return LIB_FALSE;
    }
    dma->data.currCount[channel]--;
    if (dma->data.currCount[channel] == 0xffffu) dma->data.flagEOP = LIB_TRUE;
    if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.mode[channel], IBMPC_HARDWARE_CHIPS_DMA8237_MODE_AIDS)) {
        ibmpc_hardware_chips_dma8237_DecreaseCurrAddr(dma, channel);
    } else {
        ibmpc_hardware_chips_dma8237_IncreaseCurrAddr(dma, channel);
    }
    return LIB_TRUE;
}

static void ibmpc_hardware_chips_dma8237_complete_transfer(ibmpc_hardware_chips_dma8237_device *dma, const ibmpc_hardware_chips_dma8237_bus *bus,
    lib_u8 channel, lib_bool memory_to_memory)
{
    lib_u8 first = memory_to_memory ? 0u : channel;
    lib_u8 last = memory_to_memory ? 1u : channel;
    lib_u8 index;

    ibmpc_hardware_chips_dma8237_release(dma);
    for (index = first; index <= last; ++index) {
        IBMPC_HARDWARE_CHIPS_DMA8237_BIT_CLEAR(dma->data.request, IBMPC_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(index));
        if (bus->terminal != LIB_NULL) {
            bus->terminal(bus->context, index);
        }
        if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.mode[index], IBMPC_HARDWARE_CHIPS_DMA8237_MODE_AI)) {
            dma->data.currAddr[index] = dma->data.baseAddr[index];
            dma->data.currCount[index] = dma->data.baseCount[index];
        } else {
            IBMPC_HARDWARE_CHIPS_DMA8237_BIT_SET(dma->data.mask, IBMPC_HARDWARE_CHIPS_DMA8237_MASK_DRQ(index));
        }
    }
    IBMPC_HARDWARE_CHIPS_DMA8237_BIT_SET(dma->data.status,
        IBMPC_HARDWARE_CHIPS_DMA8237_STATUS_TC(memory_to_memory ? 1u : channel));
}

static void ibmpc_hardware_chips_dma8237_Execute(ibmpc_hardware_chips_dma8237_device *rdma, const ibmpc_hardware_chips_dma8237_bus *bus, lib_u8 id) {
    lib_bool flagM2M = ((id == 0) &&
                      IBMPC_HARDWARE_CHIPS_DMA8237_GET_REQUEST_DRQ(rdma->data.request, 0) &&
                      IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.command, IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_M2M));
    lib_bool request_asserted = IBMPC_HARDWARE_CHIPS_DMA8237_GET_STATUS_DRQ(rdma->data.status, id);
    if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.command, IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_R)) {
        rdma->data.drx = (id + 1) % IBMPC_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
    }
    if (flagM2M) {
        /* Memory-to-memory is two logical services: channel 0 reads the
         * temporary register first, then channel 1 writes it. */
        if (!rdma->data.flagEOP) {
            lib_u8 byte = rdma->data.temp;

            if (!rdma->data.flagM2MWrite) {
                if (bus->cycle(bus->context, IBMPC_HARDWARE_CHIPS_DMA8237_MEMORY_READ, 0u,
                        rdma->data.currAddr[0u], &byte) != LIB_STATUS_OK) {
                    ibmpc_hardware_chips_dma8237_release(rdma);
                    return;
                }
                rdma->data.temp = byte;
                rdma->data.flagM2MWrite = LIB_TRUE;
                return;
            }
            if (bus->cycle(bus->context, IBMPC_HARDWARE_CHIPS_DMA8237_MEMORY_WRITE, 1u,
                    rdma->data.currAddr[1u], &byte) != LIB_STATUS_OK) {
                ibmpc_hardware_chips_dma8237_release(rdma);
                return;
            }
            rdma->data.flagM2MWrite = LIB_FALSE;
            rdma->data.currCount[1]--;
            if (rdma->data.currCount[1] == 0xffffu) rdma->data.flagEOP = LIB_TRUE;
            if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.mode[1u], IBMPC_HARDWARE_CHIPS_DMA8237_MODE_AIDS)) {
                ibmpc_hardware_chips_dma8237_DecreaseCurrAddr(rdma, 1u);
            } else {
                ibmpc_hardware_chips_dma8237_IncreaseCurrAddr(rdma, 1u);
            }
            if (!IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.command, IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_C0AD)) {
                if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.mode[0u], IBMPC_HARDWARE_CHIPS_DMA8237_MODE_AIDS)) {
                    ibmpc_hardware_chips_dma8237_DecreaseCurrAddr(rdma, 0u);
                } else {
                    ibmpc_hardware_chips_dma8237_IncreaseCurrAddr(rdma, 0u);
                }
            }
        }
    } else {
        /* select mode and command */
        switch (IBMPC_HARDWARE_CHIPS_DMA8237_GET_MODE_M(rdma->data.mode[id])) {
        case 0x00:
            /* demand */
            if (request_asserted && !rdma->data.flagEOP) {
                if (!ibmpc_hardware_chips_dma8237_Transmission(rdma, bus, id)) {
                    ibmpc_hardware_chips_dma8237_release(rdma);
                    return;
                }
            }
            if (!rdma->data.flagEOP && !request_asserted) ibmpc_hardware_chips_dma8237_release(rdma);
            break;
        case 0x01:
            /* single */
            if (!rdma->data.flagEOP && !ibmpc_hardware_chips_dma8237_Transmission(rdma, bus, id)) {
                ibmpc_hardware_chips_dma8237_release(rdma);
                return;
            }
            if (!rdma->data.flagEOP) ibmpc_hardware_chips_dma8237_release(rdma);
            break;
        case 0x02:
            /* block */
            if (!rdma->data.flagEOP) {
                if (!ibmpc_hardware_chips_dma8237_Transmission(rdma, bus, id)) {
                    ibmpc_hardware_chips_dma8237_release(rdma);
                    return;
                }
            }
            break;
        case 0x03:
            /* Cascade releases without a local transfer. The board services
             * the downstream controller while retaining the cascade grant. */
            ibmpc_hardware_chips_dma8237_release(rdma);
            return;
        default:
            break;
        }
    }
    if (rdma->data.flagEOP) {
        ibmpc_hardware_chips_dma8237_complete_transfer(rdma, bus, id, flagM2M);
    }
    rdma->data.flagEOP = LIB_FALSE;
}

static lib_bool ibmpc_hardware_chips_dma8237_address_high_changed(lib_u16 before,
    lib_u16 after)
{
    return (before & 0xff00u) != (after & 0xff00u);
}

void ibmpc_hardware_chips_dma8237_advance(ibmpc_hardware_chips_dma8237_device *dma, const ibmpc_hardware_chips_dma8237_bus *bus)
{
    lib_u8 channel;
    lib_u16 source_before;
    lib_u16 channel_before;

    if (!IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, IBMPC_HARDWARE_CHIPS_DMA8237_ISR_IS)) return;
    channel = IBMPC_HARDWARE_CHIPS_DMA8237_GET_ISR_ISR(dma->data.isr);
    switch (dma->data.phase) {
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S1:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S2;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S2:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command, IBMPC_HARDWARE_CHIPS_DMA8237_COMMAND_TM) ?
            IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S4 : IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S3;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S3:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S4;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S4:
        channel_before = dma->data.currAddr[channel];
        ibmpc_hardware_chips_dma8237_Execute(dma, bus, channel);
        if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, IBMPC_HARDWARE_CHIPS_DMA8237_ISR_IS)) {
            dma->data.phase = ibmpc_hardware_chips_dma8237_address_high_changed(channel_before,
                dma->data.currAddr[channel]) ? IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S1 : IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S2;
        }
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S11:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S12;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S12:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S13;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S13:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S14;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S14:
        ibmpc_hardware_chips_dma8237_Execute(dma, bus, channel);
        if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, IBMPC_HARDWARE_CHIPS_DMA8237_ISR_IS) && dma->data.flagM2MWrite) {
            dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S21;
        }
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S21:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S22;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S22:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S23;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S23:
        dma->data.phase = IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S24;
        break;
    case IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S24:
        source_before = dma->data.currAddr[0u];
        ibmpc_hardware_chips_dma8237_Execute(dma, bus, channel);
        if (IBMPC_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, IBMPC_HARDWARE_CHIPS_DMA8237_ISR_IS)) {
            dma->data.phase = ibmpc_hardware_chips_dma8237_address_high_changed(source_before,
                dma->data.currAddr[0u]) ? IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S11 : IBMPC_HARDWARE_CHIPS_DMA8237_PHASE_S12;
        }
        break;
    default:
        ibmpc_hardware_chips_dma8237_release(dma);
        break;
    }
}
