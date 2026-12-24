/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/dma8237/dma.h"

void nxvm_hardware_chips_dma8237_reset(nxvm_hardware_chips_dma8237_device *rdma) {
    /* Reset does not clear the programmed address, count or mode registers. */
    rdma->data.command = 0u;
    rdma->data.status = 0u;
    rdma->data.mask = NXVM_HARDWARE_CHIPS_DMA8237_MASK_VALID;
    rdma->data.request = 0u;
    rdma->data.acknowledged = 0u;
    rdma->data.temp = 0u;
    rdma->data.drx = 0u;
    rdma->data.flagMSB = LIB_FALSE;
    rdma->data.flagEOP = LIB_FALSE;
    rdma->data.flagM2MWrite = LIB_FALSE;
    rdma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_IDLE;
    rdma->data.isr = 0u;
}


void nxvm_hardware_chips_dma8237_grant(nxvm_hardware_chips_dma8237_device *dma, lib_u8 channel, lib_bool cascade)
{
    NXVM_HARDWARE_CHIPS_DMA8237_SET_ISR(dma->data.isr, channel);
    NXVM_HARDWARE_CHIPS_DMA8237_BIT_SET(dma->data.acknowledged, NXVM_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(channel));
    dma->data.phase = channel == 0u && NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command,
        NXVM_HARDWARE_CHIPS_DMA8237_COMMAND_M2M) ? NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S11 : NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S1;
    if (cascade && NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command, NXVM_HARDWARE_CHIPS_DMA8237_COMMAND_R)) {
        dma->data.drx = (channel + 1u) % NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
    }
}

void nxvm_hardware_chips_dma8237_release(nxvm_hardware_chips_dma8237_device *dma)
{
    if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, NXVM_HARDWARE_CHIPS_DMA8237_ISR_IS)) {
        NXVM_HARDWARE_CHIPS_DMA8237_BIT_CLEAR(dma->data.acknowledged,
            NXVM_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(NXVM_HARDWARE_CHIPS_DMA8237_GET_ISR_ISR(dma->data.isr)));
    }
    dma->data.flagM2MWrite = LIB_FALSE;
    dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_IDLE;
    dma->data.isr = 0u;
}


static void nxvm_hardware_chips_dma8237_read_address(nxvm_hardware_chips_dma8237_device *dma, lib_u8 *io_value, lib_u8 channel)
{
    *io_value = !dma->data.flagMSB ?
        NXVM_HARDWARE_CHIPS_DMA8237_MASK_U8(dma->data.currAddr[channel]) :
        NXVM_HARDWARE_CHIPS_DMA8237_MASK_U8(dma->data.currAddr[channel] >> 8);
    dma->data.flagMSB = !dma->data.flagMSB;
}

static void nxvm_hardware_chips_dma8237_read_count(nxvm_hardware_chips_dma8237_device *dma, lib_u8 *io_value, lib_u8 channel)
{
    *io_value = !dma->data.flagMSB ?
        NXVM_HARDWARE_CHIPS_DMA8237_MASK_U8(dma->data.currCount[channel]) :
        NXVM_HARDWARE_CHIPS_DMA8237_MASK_U8(dma->data.currCount[channel] >> 8);
    dma->data.flagMSB = !dma->data.flagMSB;
}

static void nxvm_hardware_chips_dma8237_write_address(nxvm_hardware_chips_dma8237_device *dma, lib_u8 value, lib_u8 channel)
{
    if (!dma->data.flagMSB) {
        dma->data.baseAddr[channel] = NXVM_HARDWARE_CHIPS_DMA8237_MASK_U16(value);
    } else {
        dma->data.baseAddr[channel] |= NXVM_HARDWARE_CHIPS_DMA8237_MASK_U16(value << 8);
    }
    dma->data.currAddr[channel] = dma->data.baseAddr[channel];
    dma->data.flagMSB = !dma->data.flagMSB;
}

static void nxvm_hardware_chips_dma8237_write_count(nxvm_hardware_chips_dma8237_device *dma, lib_u8 value, lib_u8 channel)
{
    if (!dma->data.flagMSB) {
        dma->data.baseCount[channel] = NXVM_HARDWARE_CHIPS_DMA8237_MASK_U16(value);
    } else {
        dma->data.baseCount[channel] |= NXVM_HARDWARE_CHIPS_DMA8237_MASK_U16(value << 8);
    }
    dma->data.currCount[channel] = dma->data.baseCount[channel];
    dma->data.flagMSB = !dma->data.flagMSB;
}

static void nxvm_hardware_chips_dma8237_write_request(nxvm_hardware_chips_dma8237_device *dma, lib_u8 value)
{
    NXVM_HARDWARE_CHIPS_DMA8237_BIT_MAKE(dma->data.request,
        NXVM_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(NXVM_HARDWARE_CHIPS_DMA8237_GET_REQSC_CS(value)),
        NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(value, NXVM_HARDWARE_CHIPS_DMA8237_REQSC_SR));
}

static void nxvm_hardware_chips_dma8237_write_mask(nxvm_hardware_chips_dma8237_device *dma, lib_u8 value)
{
    NXVM_HARDWARE_CHIPS_DMA8237_BIT_MAKE(dma->data.mask,
        NXVM_HARDWARE_CHIPS_DMA8237_MASK_DRQ(NXVM_HARDWARE_CHIPS_DMA8237_GET_MASKSC_CS(value)),
        NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(value, NXVM_HARDWARE_CHIPS_DMA8237_MASKSC_SM));
}


static lib_u8 nxvm_hardware_chips_dma8237_GetRegTopId(const nxvm_hardware_chips_dma8237_device *rdma, lib_u8 reg) {
    lib_u8 id = 0;
    if (reg == 0u) {
        return 0x08;
    }
    reg = (reg << (NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT - (rdma->data.drx))) | (reg >> (rdma->data.drx));
    while ((id < NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT) && !((reg >> id) & 1u)) {
        id++;
    }
    return (id + rdma->data.drx) % NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
}

static lib_bool nxvm_hardware_chips_dma8237_software_request_is_valid(const nxvm_hardware_chips_dma8237_device *dma,
    lib_u8 channel)
{
    return NXVM_HARDWARE_CHIPS_DMA8237_GET_REQUEST_DRQ(dma->data.request, channel) &&
        (NXVM_HARDWARE_CHIPS_DMA8237_GET_MODE_M(dma->data.mode[channel]) == 0x02u ||
            (channel == 0u && NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command,
                NXVM_HARDWARE_CHIPS_DMA8237_COMMAND_M2M)));
}

static lib_u8 nxvm_hardware_chips_dma8237_pending_requests(const nxvm_hardware_chips_dma8237_device *dma)
{
    lib_u8 pending = NXVM_HARDWARE_CHIPS_DMA8237_GET_STATUS_DRQS(dma->data.status) &
        (lib_u8)~dma->data.mask;
    lib_u8 channel;

    if (dma->data.request == 0u) return pending;
    for (channel = 0u; channel < NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT; ++channel) {
        if (nxvm_hardware_chips_dma8237_software_request_is_valid(dma, channel)) {
            NXVM_HARDWARE_CHIPS_DMA8237_BIT_SET(pending, NXVM_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(channel));
        }
    }
    return pending;
}

static void nxvm_hardware_chips_dma8237_IncreaseCurrAddr(nxvm_hardware_chips_dma8237_device *rdma, lib_u8 id) {
    rdma->data.currAddr[id]++;
}
static void nxvm_hardware_chips_dma8237_DecreaseCurrAddr(nxvm_hardware_chips_dma8237_device *rdma, lib_u8 id) {
    rdma->data.currAddr[id]--;
}


lib_status nxvm_hardware_chips_dma8237_create(nxvm_hardware_chips_dma8237_device **out_dma)
{
    nxvm_hardware_chips_dma8237_device *dma;
    if (out_dma == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_dma = LIB_NULL;
    dma = lib_allocate_zero(1u, sizeof(*dma));
    if (dma == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    nxvm_hardware_chips_dma8237_reset(dma);
    *out_dma = dma;
    return LIB_STATUS_OK;
}

void nxvm_hardware_chips_dma8237_destroy(nxvm_hardware_chips_dma8237_device *dma)
{
    lib_release(dma);
}

void nxvm_hardware_chips_dma8237_read_register(nxvm_hardware_chips_dma8237_device *dma, lib_u8 selector, lib_u8 *io_value)
{
    if (selector < 8u) {
        if ((selector & 1u) == 0u) nxvm_hardware_chips_dma8237_read_address(dma, io_value, selector >> 1);
        else nxvm_hardware_chips_dma8237_read_count(dma, io_value, selector >> 1);
    } else if (selector == 8u) {
        *io_value = dma->data.status | (lib_u8)(dma->data.request << 4u);
        NXVM_HARDWARE_CHIPS_DMA8237_BIT_CLEAR(dma->data.status, NXVM_HARDWARE_CHIPS_DMA8237_STATUS_TCS);
    } else if (selector == 13u) {
        *io_value = dma->data.temp;
    }
}

void nxvm_hardware_chips_dma8237_write_register(nxvm_hardware_chips_dma8237_device *dma, lib_u8 selector, lib_u8 value)
{
    if (selector < 8u) {
        if ((selector & 1u) == 0u) nxvm_hardware_chips_dma8237_write_address(dma, value, selector >> 1);
        else nxvm_hardware_chips_dma8237_write_count(dma, value, selector >> 1);
        return;
    }
    switch (selector) {
    case 8u: dma->data.command = value; break;
    case 9u: nxvm_hardware_chips_dma8237_write_request(dma, value); break;
    case 10u: nxvm_hardware_chips_dma8237_write_mask(dma, value); break;
    case 11u: dma->data.mode[NXVM_HARDWARE_CHIPS_DMA8237_GET_MODE_CS(value)] = value; break;
    case 12u: dma->data.flagMSB = LIB_FALSE; break;
    case 13u: nxvm_hardware_chips_dma8237_reset(dma); break;
    case 14u: dma->data.mask = 0u; break;
    case 15u: dma->data.mask = value & NXVM_HARDWARE_CHIPS_DMA8237_MASKAC_VALID; break;
    default: break;
    }
}

void nxvm_hardware_chips_dma8237_set_request(nxvm_hardware_chips_dma8237_device *dma, lib_u8 channel, lib_bool asserted)
{
    if (channel < NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT) {
        NXVM_HARDWARE_CHIPS_DMA8237_BIT_MAKE(dma->data.status, NXVM_HARDWARE_CHIPS_DMA8237_STATUS_DRQ(channel), asserted);
    }
}

void nxvm_hardware_chips_dma8237_terminate(nxvm_hardware_chips_dma8237_device *dma)
{
    dma->data.flagEOP = LIB_TRUE;
}

nxvm_hardware_chips_dma8237_signals nxvm_hardware_chips_dma8237_get_signals(const nxvm_hardware_chips_dma8237_device *dma)
{
    nxvm_hardware_chips_dma8237_signals signals;
    signals.enabled = !NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command, NXVM_HARDWARE_CHIPS_DMA8237_COMMAND_CTRL);
    signals.requests = nxvm_hardware_chips_dma8237_pending_requests(dma);
    signals.active_channel = NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, NXVM_HARDWARE_CHIPS_DMA8237_ISR_IS) ?
        NXVM_HARDWARE_CHIPS_DMA8237_GET_ISR_ISR(dma->data.isr) : NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
    return signals;
}

lib_u8 nxvm_hardware_chips_dma8237_select(const nxvm_hardware_chips_dma8237_device *dma, lib_u8 requests)
{
    requests &= NXVM_HARDWARE_CHIPS_DMA8237_MASK_VALID;
    return requests ? nxvm_hardware_chips_dma8237_GetRegTopId(dma, requests) : NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
}
static lib_bool nxvm_hardware_chips_dma8237_Transmission(nxvm_hardware_chips_dma8237_device *dma, const nxvm_hardware_chips_dma8237_bus *bus,
    lib_u8 channel)
{
    lib_u8 kind = NXVM_HARDWARE_CHIPS_DMA8237_GET_MODE_TT(dma->data.mode[channel]);
    lib_u8 byte = 0u;

    if (kind == 3u || bus->cycle(bus->context, (nxvm_hardware_chips_dma8237_cycle)kind, channel,
            dma->data.currAddr[channel], &byte) != LIB_STATUS_OK) {
        return LIB_FALSE;
    }
    dma->data.currCount[channel]--;
    if (dma->data.currCount[channel] == 0xffffu) dma->data.flagEOP = LIB_TRUE;
    if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.mode[channel], NXVM_HARDWARE_CHIPS_DMA8237_MODE_AIDS)) {
        nxvm_hardware_chips_dma8237_DecreaseCurrAddr(dma, channel);
    } else {
        nxvm_hardware_chips_dma8237_IncreaseCurrAddr(dma, channel);
    }
    return LIB_TRUE;
}

static void nxvm_hardware_chips_dma8237_complete_transfer(nxvm_hardware_chips_dma8237_device *dma, const nxvm_hardware_chips_dma8237_bus *bus,
    lib_u8 channel, lib_bool memory_to_memory)
{
    lib_u8 first = memory_to_memory ? 0u : channel;
    lib_u8 last = memory_to_memory ? 1u : channel;
    lib_u8 index;

    nxvm_hardware_chips_dma8237_release(dma);
    for (index = first; index <= last; ++index) {
        NXVM_HARDWARE_CHIPS_DMA8237_BIT_CLEAR(dma->data.request, NXVM_HARDWARE_CHIPS_DMA8237_REQUEST_DRQ(index));
        if (bus->terminal != LIB_NULL) {
            bus->terminal(bus->context, index);
        }
        if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.mode[index], NXVM_HARDWARE_CHIPS_DMA8237_MODE_AI)) {
            dma->data.currAddr[index] = dma->data.baseAddr[index];
            dma->data.currCount[index] = dma->data.baseCount[index];
        } else {
            NXVM_HARDWARE_CHIPS_DMA8237_BIT_SET(dma->data.mask, NXVM_HARDWARE_CHIPS_DMA8237_MASK_DRQ(index));
        }
    }
    NXVM_HARDWARE_CHIPS_DMA8237_BIT_SET(dma->data.status,
        NXVM_HARDWARE_CHIPS_DMA8237_STATUS_TC(memory_to_memory ? 1u : channel));
}

static void nxvm_hardware_chips_dma8237_Execute(nxvm_hardware_chips_dma8237_device *rdma, const nxvm_hardware_chips_dma8237_bus *bus, lib_u8 id) {
    lib_bool flagM2M = ((id == 0) &&
                      NXVM_HARDWARE_CHIPS_DMA8237_GET_REQUEST_DRQ(rdma->data.request, 0) &&
                      NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.command, NXVM_HARDWARE_CHIPS_DMA8237_COMMAND_M2M));
    lib_bool request_asserted = NXVM_HARDWARE_CHIPS_DMA8237_GET_STATUS_DRQ(rdma->data.status, id);
    if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.command, NXVM_HARDWARE_CHIPS_DMA8237_COMMAND_R)) {
        rdma->data.drx = (id + 1) % NXVM_HARDWARE_CHIPS_DMA8237_CHANNEL_COUNT;
    }
    if (flagM2M) {
        /* Memory-to-memory is two logical services: channel 0 reads the
         * temporary register first, then channel 1 writes it. */
        if (!rdma->data.flagEOP) {
            lib_u8 byte = rdma->data.temp;

            if (!rdma->data.flagM2MWrite) {
                if (bus->cycle(bus->context, NXVM_HARDWARE_CHIPS_DMA8237_MEMORY_READ, 0u,
                        rdma->data.currAddr[0u], &byte) != LIB_STATUS_OK) {
                    nxvm_hardware_chips_dma8237_release(rdma);
                    return;
                }
                rdma->data.temp = byte;
                rdma->data.flagM2MWrite = LIB_TRUE;
                return;
            }
            if (bus->cycle(bus->context, NXVM_HARDWARE_CHIPS_DMA8237_MEMORY_WRITE, 1u,
                    rdma->data.currAddr[1u], &byte) != LIB_STATUS_OK) {
                nxvm_hardware_chips_dma8237_release(rdma);
                return;
            }
            rdma->data.flagM2MWrite = LIB_FALSE;
            rdma->data.currCount[1]--;
            if (rdma->data.currCount[1] == 0xffffu) rdma->data.flagEOP = LIB_TRUE;
            if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.mode[1u], NXVM_HARDWARE_CHIPS_DMA8237_MODE_AIDS)) {
                nxvm_hardware_chips_dma8237_DecreaseCurrAddr(rdma, 1u);
            } else {
                nxvm_hardware_chips_dma8237_IncreaseCurrAddr(rdma, 1u);
            }
            if (!NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.command, NXVM_HARDWARE_CHIPS_DMA8237_COMMAND_C0AD)) {
                if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(rdma->data.mode[0u], NXVM_HARDWARE_CHIPS_DMA8237_MODE_AIDS)) {
                    nxvm_hardware_chips_dma8237_DecreaseCurrAddr(rdma, 0u);
                } else {
                    nxvm_hardware_chips_dma8237_IncreaseCurrAddr(rdma, 0u);
                }
            }
        }
    } else {
        /* select mode and command */
        switch (NXVM_HARDWARE_CHIPS_DMA8237_GET_MODE_M(rdma->data.mode[id])) {
        case 0x00:
            /* demand */
            if (request_asserted && !rdma->data.flagEOP) {
                if (!nxvm_hardware_chips_dma8237_Transmission(rdma, bus, id)) {
                    nxvm_hardware_chips_dma8237_release(rdma);
                    return;
                }
            }
            if (!rdma->data.flagEOP && !request_asserted) nxvm_hardware_chips_dma8237_release(rdma);
            break;
        case 0x01:
            /* single */
            if (!rdma->data.flagEOP && !nxvm_hardware_chips_dma8237_Transmission(rdma, bus, id)) {
                nxvm_hardware_chips_dma8237_release(rdma);
                return;
            }
            if (!rdma->data.flagEOP) nxvm_hardware_chips_dma8237_release(rdma);
            break;
        case 0x02:
            /* block */
            if (!rdma->data.flagEOP) {
                if (!nxvm_hardware_chips_dma8237_Transmission(rdma, bus, id)) {
                    nxvm_hardware_chips_dma8237_release(rdma);
                    return;
                }
            }
            break;
        case 0x03:
            /* Cascade releases without a local transfer. The board services
             * the downstream controller while retaining the cascade grant. */
            nxvm_hardware_chips_dma8237_release(rdma);
            return;
        default:
            break;
        }
    }
    if (rdma->data.flagEOP) {
        nxvm_hardware_chips_dma8237_complete_transfer(rdma, bus, id, flagM2M);
    }
    rdma->data.flagEOP = LIB_FALSE;
}

static lib_bool nxvm_hardware_chips_dma8237_address_high_changed(lib_u16 before,
    lib_u16 after)
{
    return (before & 0xff00u) != (after & 0xff00u);
}

void nxvm_hardware_chips_dma8237_advance(nxvm_hardware_chips_dma8237_device *dma, const nxvm_hardware_chips_dma8237_bus *bus)
{
    lib_u8 channel;
    lib_u16 source_before;
    lib_u16 channel_before;

    if (!NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, NXVM_HARDWARE_CHIPS_DMA8237_ISR_IS)) return;
    channel = NXVM_HARDWARE_CHIPS_DMA8237_GET_ISR_ISR(dma->data.isr);
    switch (dma->data.phase) {
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S1:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S2;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S2:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.command, NXVM_HARDWARE_CHIPS_DMA8237_COMMAND_TM) ?
            NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S4 : NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S3;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S3:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S4;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S4:
        channel_before = dma->data.currAddr[channel];
        nxvm_hardware_chips_dma8237_Execute(dma, bus, channel);
        if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, NXVM_HARDWARE_CHIPS_DMA8237_ISR_IS)) {
            dma->data.phase = nxvm_hardware_chips_dma8237_address_high_changed(channel_before,
                dma->data.currAddr[channel]) ? NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S1 : NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S2;
        }
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S11:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S12;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S12:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S13;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S13:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S14;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S14:
        nxvm_hardware_chips_dma8237_Execute(dma, bus, channel);
        if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, NXVM_HARDWARE_CHIPS_DMA8237_ISR_IS) && dma->data.flagM2MWrite) {
            dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S21;
        }
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S21:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S22;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S22:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S23;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S23:
        dma->data.phase = NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S24;
        break;
    case NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S24:
        source_before = dma->data.currAddr[0u];
        nxvm_hardware_chips_dma8237_Execute(dma, bus, channel);
        if (NXVM_HARDWARE_CHIPS_DMA8237_BIT_IS_SET(dma->data.isr, NXVM_HARDWARE_CHIPS_DMA8237_ISR_IS)) {
            dma->data.phase = nxvm_hardware_chips_dma8237_address_high_changed(source_before,
                dma->data.currAddr[0u]) ? NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S11 : NXVM_HARDWARE_CHIPS_DMA8237_PHASE_S12;
        }
        break;
    default:
        nxvm_hardware_chips_dma8237_release(dma);
        break;
    }
}
