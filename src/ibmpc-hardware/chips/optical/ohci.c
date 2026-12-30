#include "ibmpc-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

/* OHCI operational register indices, in dwords. */
enum {
    IBMPC_HARDWARE_CHIPS_OPTICAL_REVISION, IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL, IBMPC_HARDWARE_CHIPS_OPTICAL_COMMAND, IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS, IBMPC_HARDWARE_CHIPS_OPTICAL_ENABLE, IBMPC_HARDWARE_CHIPS_OPTICAL_DISABLE, IBMPC_HARDWARE_CHIPS_OPTICAL_HCCA, IBMPC_HARDWARE_CHIPS_OPTICAL_PERIOD_CURRENT,
    IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL_HEAD, IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL_CURRENT, IBMPC_HARDWARE_CHIPS_OPTICAL_BULK_HEAD, IBMPC_HARDWARE_CHIPS_OPTICAL_BULK_CURRENT, IBMPC_HARDWARE_CHIPS_OPTICAL_DONE_HEAD,
    IBMPC_HARDWARE_CHIPS_OPTICAL_INTERVAL, IBMPC_HARDWARE_CHIPS_OPTICAL_REMAINING, IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME, IBMPC_HARDWARE_CHIPS_OPTICAL_PERIOD_START, IBMPC_HARDWARE_CHIPS_OPTICAL_LS_THRESHOLD, IBMPC_HARDWARE_CHIPS_OPTICAL_HUB_A, IBMPC_HARDWARE_CHIPS_OPTICAL_HUB_B,
    IBMPC_HARDWARE_CHIPS_OPTICAL_HUB_STATUS, IBMPC_HARDWARE_CHIPS_OPTICAL_PORT
};

enum { IBMPC_HARDWARE_CHIPS_OPTICAL_WRITEBACK = 2, IBMPC_HARDWARE_CHIPS_OPTICAL_SOF = 4, IBMPC_HARDWARE_CHIPS_OPTICAL_FATAL = 16, IBMPC_HARDWARE_CHIPS_OPTICAL_HUB_CHANGE = 64 };
#define IBMPC_HARDWARE_CHIPS_OPTICAL_MASTER 0x80000000u
#define IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER 0xfffffff0u

struct ibmpc_hardware_chips_optical_ohci {
    ibmpc_hardware_chips_optical_bus bus;
    lib_u32 reg[IBMPC_HARDWARE_CHIPS_OPTICAL_PORT + IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS];
    ibmpc_hardware_chips_optical_usb_disc discs[IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS];
    ibmpc_hardware_chips_optical_usb_function ports[IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS];
    lib_u64 frame;
    lib_u8 buffer[8192];
};

static lib_bool ibmpc_hardware_chips_optical_interrupt(ibmpc_hardware_chips_optical_ohci *hc)
{
    lib_u32 mask = hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_ENABLE];
    lib_bool asserted = (mask & IBMPC_HARDWARE_CHIPS_OPTICAL_MASTER) && (mask & hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS]);
    hc->bus.irq(hc->bus.context, asserted);
    return asserted;
}

static void ibmpc_hardware_chips_optical_reset_controller(ibmpc_hardware_chips_optical_ohci *hc)
{
    lib_memory_set(hc->reg, 0, sizeof(hc->reg));
    hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_REVISION] = 0x10;
    hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_INTERVAL] = 0x2edf;
    hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_LS_THRESHOLD] = 0x628;
    hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_HUB_A] = 0x02000200u | IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS;
    for (unsigned i = 0; i < IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS; ++i) {
        const ibmpc_hardware_chips_optical_usb_function *device = &hc->ports[i];
        hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_PORT + i] = device->packet ? 0x101 : 0x100;
        if (device->packet) device->reset(device->context);
    }
    ibmpc_hardware_chips_optical_interrupt(hc);
}

ibmpc_hardware_chips_optical_ohci *ibmpc_hardware_chips_optical_ohci_create(ibmpc_hardware_chips_optical_bus bus, lib_u32 identity)
{
    ibmpc_hardware_chips_optical_ohci *hc = lib_allocate_zero(1, sizeof(*hc));
    if (!hc) return LIB_NULL;
    hc->bus = bus;
    for (unsigned i = 0; i < IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS; ++i)
        hc->discs[i].identity = identity;
    ibmpc_hardware_chips_optical_reset_controller(hc);
    return hc;
}

void ibmpc_hardware_chips_optical_ohci_destroy(ibmpc_hardware_chips_optical_ohci *hc)
{
    lib_release(hc);
}

void ibmpc_hardware_chips_optical_ohci_reset(ibmpc_hardware_chips_optical_ohci *hc)
{
    ibmpc_hardware_chips_optical_reset_controller(hc);
    hc->frame = 0;
}

void ibmpc_hardware_chips_optical_ohci_attach(ibmpc_hardware_chips_optical_ohci *hc, unsigned port, const ibmpc_hardware_chips_optical_usb_function *function)
{
    hc->ports[port] = function ? *function : (ibmpc_hardware_chips_optical_usb_function){0};
    if (function) function->reset(function->context);
    hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_PORT + port] = function ? 0x10101 : 0x10100;
    hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] |= IBMPC_HARDWARE_CHIPS_OPTICAL_HUB_CHANGE;
    ibmpc_hardware_chips_optical_interrupt(hc);
}

static void ibmpc_hardware_chips_optical_reset_disc(void *context)
{
    ibmpc_hardware_chips_optical_usb_disc_reset(context);
}

static int ibmpc_hardware_chips_optical_disc_packet(void *context, unsigned endpoint, unsigned direction,
    lib_u8 *data, lib_u32 bytes)
{
    return ibmpc_hardware_chips_optical_usb_packet(context, endpoint, direction, data, bytes);
}

void ibmpc_hardware_chips_optical_ohci_connect(ibmpc_hardware_chips_optical_ohci *hc, unsigned port, const ibmpc_hardware_chips_optical_device *source)
{
    ibmpc_hardware_chips_optical_usb_disc *device = &hc->discs[port];
    device->drive = source ? *source : (ibmpc_hardware_chips_optical_device){0};
    const ibmpc_hardware_chips_optical_usb_function binding = {
        device, ibmpc_hardware_chips_optical_reset_disc, ibmpc_hardware_chips_optical_disc_packet, &device->address
    };
    ibmpc_hardware_chips_optical_ohci_attach(hc, port, source ? &binding : LIB_NULL);
}

static void ibmpc_hardware_chips_optical_port_write(ibmpc_hardware_chips_optical_ohci *hc, unsigned index, lib_u32 value)
{
    lib_u32 *port = &hc->reg[index];
    *port &= ~(value & 0x1f0000u);
    if (value & 1u) *port &= ~2u;
    if (!(*port & 1u)) return;
    if (value & 2u) *port |= 2u;
    if (value & 4u) *port |= 4u;
    if (value & 8u) *port = (*port & ~4u) | 0x40000u;
    if (value & 16u) {
        const ibmpc_hardware_chips_optical_usb_function *device = &hc->ports[index - IBMPC_HARDWARE_CHIPS_OPTICAL_PORT];
        device->reset(device->context);
        *port = (*port & ~4u) | 0x100002u;
    }
    if (*port & 0x1f0000u) hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] |= IBMPC_HARDWARE_CHIPS_OPTICAL_HUB_CHANGE;
}

lib_u32 ibmpc_hardware_chips_optical_ohci_read(const ibmpc_hardware_chips_optical_ohci *hc, unsigned index)
{
    if (index == IBMPC_HARDWARE_CHIPS_OPTICAL_DISABLE) return hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_ENABLE];
    return index < IBMPC_HARDWARE_CHIPS_OPTICAL_PORT + IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS ? hc->reg[index] : 0;
}

void ibmpc_hardware_chips_optical_ohci_write(ibmpc_hardware_chips_optical_ohci *hc, unsigned index, lib_u32 value)
{
    lib_u32 *reg = hc->reg;
    switch (index) {
    case IBMPC_HARDWARE_CHIPS_OPTICAL_COMMAND:
        if (value & 1u) ibmpc_hardware_chips_optical_reset_controller(hc);
        else reg[IBMPC_HARDWARE_CHIPS_OPTICAL_COMMAND] |= value & 6u;
        break;
    case IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS: reg[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] &= ~value; break;
    case IBMPC_HARDWARE_CHIPS_OPTICAL_ENABLE: reg[IBMPC_HARDWARE_CHIPS_OPTICAL_ENABLE] |= value; break;
    case IBMPC_HARDWARE_CHIPS_OPTICAL_DISABLE: reg[IBMPC_HARDWARE_CHIPS_OPTICAL_ENABLE] &= ~value; break;
    case IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL:
    case IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL_HEAD:
    case IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL_CURRENT:
    case IBMPC_HARDWARE_CHIPS_OPTICAL_BULK_HEAD:
    case IBMPC_HARDWARE_CHIPS_OPTICAL_BULK_CURRENT:
    case IBMPC_HARDWARE_CHIPS_OPTICAL_INTERVAL:
    case IBMPC_HARDWARE_CHIPS_OPTICAL_PERIOD_START:
    case IBMPC_HARDWARE_CHIPS_OPTICAL_LS_THRESHOLD: reg[index] = value; break;
    case IBMPC_HARDWARE_CHIPS_OPTICAL_HCCA: reg[IBMPC_HARDWARE_CHIPS_OPTICAL_HCCA] = value & ~255u; break;
    default:
        if (index >= IBMPC_HARDWARE_CHIPS_OPTICAL_PORT && index < IBMPC_HARDWARE_CHIPS_OPTICAL_PORT + IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS) ibmpc_hardware_chips_optical_port_write(hc, index, value);
        break;
    }
    ibmpc_hardware_chips_optical_interrupt(hc);
}

static lib_bool ibmpc_hardware_chips_optical_dma(ibmpc_hardware_chips_optical_ohci *hc, lib_u32 address, void *data, lib_size size, lib_bool write)
{
    return hc->bus.dma(hc->bus.context, address, data, size, write);
}

/* General TDs can span two non-contiguous pages. */
static lib_bool ibmpc_hardware_chips_optical_payload(ibmpc_hardware_chips_optical_ohci *hc, lib_u32 start, lib_u32 end, lib_u32 size, lib_bool write)
{
    if (!size) return LIB_TRUE;
    lib_u32 first = 4096u - (start & 4095u);
    if (size <= first) return ibmpc_hardware_chips_optical_dma(hc, start, hc->buffer, size, write);
    return ibmpc_hardware_chips_optical_dma(hc, start, hc->buffer, first, write) &&
        ibmpc_hardware_chips_optical_dma(hc, end & ~4095u, hc->buffer + first, size - first, write);
}

static const ibmpc_hardware_chips_optical_usb_function *ibmpc_hardware_chips_optical_find_device(ibmpc_hardware_chips_optical_ohci *hc, unsigned address)
{
    const ibmpc_hardware_chips_optical_usb_function *selected = LIB_NULL;
    for (unsigned i = 0; i < IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS; ++i) {
        if ((hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_PORT + i] & 7u) != 3u || *hc->ports[i].address != address) continue;
        if (selected) return LIB_NULL; /* Never route an ambiguous address to the first port. */
        selected = &hc->ports[i];
    }
    return selected;
}

static lib_u32 ibmpc_hardware_chips_optical_next_buffer(const lib_u32 *td, lib_u32 actual, lib_u32 size)
{
    if (actual == size) return 0;
    if ((td[1] & 4095u) + actual >= 4096u)
        return (td[3] & ~4095u) | ((td[1] + actual) & 4095u);
    return td[1] + actual;
}

static lib_bool ibmpc_hardware_chips_optical_ohci_packet(ibmpc_hardware_chips_optical_ohci *hc,
    lib_u32 *ed, lib_u32 *td, lib_u32 size, lib_bool *retry)
{
    const ibmpc_hardware_chips_optical_usb_function *device = ibmpc_hardware_chips_optical_find_device(hc, ed[0] & 127u);
    unsigned direction = (ed[0] >> 11) & 3u;
    if (!direction) direction = (td[0] >> 19) & 3u;
    /* The optical BOT engine already batches a complete general TD. */
    lib_bool disc = device && device->packet == ibmpc_hardware_chips_optical_disc_packet;
    lib_u32 limit = (ed[0] >> 16) & 2047u;
    if (disc || limit > size) limit = size;
    if (direction != 2 && !ibmpc_hardware_chips_optical_payload(hc, td[1], td[3], limit, LIB_FALSE)) return LIB_FALSE;
    int result = -1;
    if (device && direction != 3 && (limit || !size))
        result = device->packet(device->context, (ed[0] >> 7) & 15u, direction, hc->buffer, limit);
    if (result == IBMPC_HARDWARE_CHIPS_OPTICAL_USB_NAK) {
        *retry = LIB_TRUE;
        return LIB_TRUE;
    }
    unsigned cc = device ? 4 : 5;
    lib_u32 carry = 2;
    if (result >= 0 && (lib_u32)result <= limit) {
        lib_u32 actual = (lib_u32)result;
        if (direction == 2 && !ibmpc_hardware_chips_optical_payload(hc, td[1], td[3], actual, LIB_TRUE)) return LIB_FALSE;
        cc = actual < limit && !(td[0] & (1u << 18)) ? 9 : 0;
        td[1] = ibmpc_hardware_chips_optical_next_buffer(td, actual, size);
        if (!disc) {
            lib_u32 toggle = (td[0] & (1u << 25)) ? td[0] >> 23 : ed[2];
            carry = (toggle ^ 2u) & 2u;
        }
        if (actual == limit && actual < size) {
            td[0] &= ~(3u << 24);
            ed[2] = (ed[2] & IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER) | carry;
            *retry = LIB_TRUE;
            return ibmpc_hardware_chips_optical_dma(hc, ed[2] & IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER, td, 8, LIB_TRUE);
        }
    }
    ed[2] = (td[2] & IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER) | (cc ? 1u : carry);
    td[0] = (td[0] & 0x03ffffffu) | (cc << 28);
    return LIB_TRUE;
}

static lib_bool ibmpc_hardware_chips_optical_transfer(ibmpc_hardware_chips_optical_ohci *hc, lib_u32 *ed, lib_bool *retry)
{
    lib_u32 td[4], address = ed[2] & IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER;
    if (!ibmpc_hardware_chips_optical_dma(hc, address, td, sizeof(td), LIB_FALSE)) return LIB_FALSE;
    lib_u32 size = 0;
    if (td[1]) {
        size = (td[3] & 4095u) + 1u;
        if ((td[1] ^ td[3]) & ~4095u) size += 4096u;
        if (size < (td[1] & 4095u)) return LIB_FALSE;
        size -= td[1] & 4095u;
    }
    if (!ibmpc_hardware_chips_optical_ohci_packet(hc, ed, td, size, retry)) return LIB_FALSE;
    if (*retry) return LIB_TRUE;
    td[2] = hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_DONE_HEAD];
    hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_DONE_HEAD] = address;
    return ibmpc_hardware_chips_optical_dma(hc, address, td, sizeof(td), LIB_TRUE);
}

static lib_bool ibmpc_hardware_chips_optical_service_list(ibmpc_hardware_chips_optical_ohci *hc, unsigned head, unsigned flag)
{
    lib_u32 at = head & IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER;
    lib_bool pending = LIB_FALSE;
    unsigned budget = 256;
    while (at) {
        lib_u32 ed[4];
        if (!budget-- || !ibmpc_hardware_chips_optical_dma(hc, at, ed, sizeof(ed), LIB_FALSE)) return LIB_FALSE;
        if (!(ed[0] & 0xc000u)) {
            lib_u32 old = ed[2];
            while (!(ed[2] & 1u) && (ed[2] & IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER) != (ed[1] & IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER)) {
                lib_bool retry = LIB_FALSE;
                if (!budget-- || !ibmpc_hardware_chips_optical_transfer(hc, ed, &retry)) return LIB_FALSE;
                if (retry) pending = LIB_TRUE;
                if (retry || !flag) break;
            }
            if (old != ed[2] && !ibmpc_hardware_chips_optical_dma(hc, at + 8, ed + 2, 4, LIB_TRUE)) return LIB_FALSE;
        }
        at = ed[3] & IBMPC_HARDWARE_CHIPS_OPTICAL_POINTER;
    }
    if (!pending) hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_COMMAND] &= ~flag;
    return LIB_TRUE;
}

/* Visit each elapsed interrupt slot at most once after a delayed service. */
static lib_bool ibmpc_hardware_chips_optical_periodic(ibmpc_hardware_chips_optical_ohci *hc, lib_u32 elapsed)
{
    lib_u32 frame = hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME];
    if (elapsed > 32) elapsed = 32;
    while (elapsed) {
        lib_u32 slot = (frame - --elapsed) & 31u;
        lib_u32 head;
        if (!ibmpc_hardware_chips_optical_dma(hc, hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_HCCA] + 4 * slot, &head, 4, LIB_FALSE) ||
            !ibmpc_hardware_chips_optical_service_list(hc, head, 0)) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool ibmpc_hardware_chips_optical_frame(ibmpc_hardware_chips_optical_ohci *hc, lib_u32 elapsed, lib_bool master)
{
    lib_u32 *r = hc->reg;
    r[IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME] = (r[IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME] + elapsed) & 0xffffu;
    r[IBMPC_HARDWARE_CHIPS_OPTICAL_REMAINING] = r[IBMPC_HARDWARE_CHIPS_OPTICAL_INTERVAL] & 0x80003fffu;
    r[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] |= IBMPC_HARDWARE_CHIPS_OPTICAL_SOF;
    if (!r[IBMPC_HARDWARE_CHIPS_OPTICAL_HCCA] || !master) return LIB_TRUE;
    if (!ibmpc_hardware_chips_optical_dma(hc, r[IBMPC_HARDWARE_CHIPS_OPTICAL_HCCA] + 128, r + IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME, 4, LIB_TRUE)) return LIB_FALSE;
    if ((r[IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL] & 16u) && (r[IBMPC_HARDWARE_CHIPS_OPTICAL_COMMAND] & 2u) &&
        !ibmpc_hardware_chips_optical_service_list(hc, r[IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL_HEAD], 2)) return LIB_FALSE;
    if ((r[IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL] & 4u) && !ibmpc_hardware_chips_optical_periodic(hc, elapsed)) return LIB_FALSE;
    if ((r[IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL] & 32u) && (r[IBMPC_HARDWARE_CHIPS_OPTICAL_COMMAND] & 4u) &&
        !ibmpc_hardware_chips_optical_service_list(hc, r[IBMPC_HARDWARE_CHIPS_OPTICAL_BULK_HEAD], 4)) return LIB_FALSE;
    if (r[IBMPC_HARDWARE_CHIPS_OPTICAL_DONE_HEAD] && !(r[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] & IBMPC_HARDWARE_CHIPS_OPTICAL_WRITEBACK)) {
        lib_u32 done = r[IBMPC_HARDWARE_CHIPS_OPTICAL_DONE_HEAD] | ((r[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] & r[IBMPC_HARDWARE_CHIPS_OPTICAL_ENABLE]) ? 1u : 0u);
        if (!ibmpc_hardware_chips_optical_dma(hc, r[IBMPC_HARDWARE_CHIPS_OPTICAL_HCCA] + 132, &done, 4, LIB_TRUE)) return LIB_FALSE;
        r[IBMPC_HARDWARE_CHIPS_OPTICAL_DONE_HEAD] = 0;
        r[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] |= IBMPC_HARDWARE_CHIPS_OPTICAL_WRITEBACK;
    }
    return LIB_TRUE;
}

lib_bool ibmpc_hardware_chips_optical_ohci_service(ibmpc_hardware_chips_optical_ohci *hc, lib_u64 ticks, lib_bool master)
{
    lib_u64 now = ticks / 1000000u;
    if (now == hc->frame) return LIB_FALSE;
    lib_u32 elapsed = (lib_u32)(now - hc->frame);
    hc->frame = now;
    /* A connected port wakes an idle, remote-wake enabled root hub. */
    if ((hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL] & 0x4c0u) == 0x4c0u && (hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] & IBMPC_HARDWARE_CHIPS_OPTICAL_HUB_CHANGE)) {
        hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL] &= ~0x80u;
        hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] |= 8u;
    }
    if ((hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL] & 0xc0u) != 0x80u) return ibmpc_hardware_chips_optical_interrupt(hc);
    if (!ibmpc_hardware_chips_optical_frame(hc, elapsed, master)) {
        hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_STATUS] |= IBMPC_HARDWARE_CHIPS_OPTICAL_FATAL;
        hc->reg[IBMPC_HARDWARE_CHIPS_OPTICAL_CONTROL] &= ~0xc0u;
    }
    return ibmpc_hardware_chips_optical_interrupt(hc);
}
