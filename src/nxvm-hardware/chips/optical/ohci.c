#include "nxvm-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

/* OHCI operational register indices, in dwords. */
enum {
    REVISION, CONTROL, COMMAND, STATUS, ENABLE, DISABLE, HCCA, PERIOD_CURRENT,
    CONTROL_HEAD, CONTROL_CURRENT, BULK_HEAD, BULK_CURRENT, DONE_HEAD,
    INTERVAL, REMAINING, FRAME, PERIOD_START, LS_THRESHOLD, HUB_A, HUB_B,
    HUB_STATUS, PORT
};

enum { WRITEBACK = 2, SOF = 4, FATAL = 16, HUB_CHANGE = 64 };
#define MASTER 0x80000000u
#define POINTER 0xfffffff0u

struct x86_ohci {
    x86_optical_bus bus;
    lib_u32 reg[PORT + X86_USB_PORTS];
    x86_usb_disc ports[X86_USB_PORTS];
    lib_u64 frame;
    lib_u8 buffer[8192];
};

static lib_bool interrupt(x86_ohci *hc)
{
    lib_u32 mask = hc->reg[ENABLE];
    lib_bool asserted = (mask & MASTER) && (mask & hc->reg[STATUS]);
    hc->bus.irq(hc->bus.context, asserted);
    return asserted;
}

static void reset_controller(x86_ohci *hc)
{
    lib_memory_set(hc->reg, 0, sizeof(hc->reg));
    hc->reg[REVISION] = 0x10;
    hc->reg[INTERVAL] = 0x2edf;
    hc->reg[LS_THRESHOLD] = 0x628;
    hc->reg[HUB_A] = 0x02000200u | X86_USB_PORTS;
    for (unsigned i = 0; i < X86_USB_PORTS; ++i) {
        hc->reg[PORT + i] = hc->ports[i].drive.probe ? 0x101 : 0x100;
        x86_usb_disc_reset(&hc->ports[i]);
    }
    interrupt(hc);
}

x86_ohci *x86_ohci_create(x86_optical_bus bus, lib_u32 identity)
{
    x86_ohci *hc = lib_allocate_zero(1, sizeof(*hc));
    if (!hc) return LIB_NULL;
    hc->bus = bus;
    for (unsigned i = 0; i < X86_USB_PORTS; ++i)
        hc->ports[i].identity = identity;
    reset_controller(hc);
    return hc;
}

void x86_ohci_destroy(x86_ohci *hc)
{
    lib_release(hc);
}

void x86_ohci_reset(x86_ohci *hc)
{
    reset_controller(hc);
    hc->frame = 0;
}

void x86_ohci_connect(x86_ohci *hc, unsigned port, const x86_optical *source)
{
    x86_usb_disc *device = &hc->ports[port];
    x86_usb_disc_reset(device);
    device->drive = source ? *source : (x86_optical){0};
    hc->reg[PORT + port] = source ? 0x10101 : 0x10100;
    hc->reg[STATUS] |= HUB_CHANGE;
}

static void port_write(x86_ohci *hc, unsigned index, lib_u32 value)
{
    lib_u32 *port = &hc->reg[index];
    *port &= ~(value & 0x1f0000u);
    if (value & 1u) *port &= ~2u;
    if (!(*port & 1u)) return;
    if (value & 2u) *port |= 2u;
    if (value & 4u) *port |= 4u;
    if (value & 8u) *port = (*port & ~4u) | 0x40000u;
    if (value & 16u) {
        x86_usb_disc_reset(&hc->ports[index - PORT]);
        *port = (*port & ~4u) | 0x100002u;
    }
    if (*port & 0x1f0000u) hc->reg[STATUS] |= HUB_CHANGE;
}

lib_u32 x86_ohci_read(const x86_ohci *hc, unsigned index)
{
    if (index == DISABLE) return hc->reg[ENABLE];
    return index < PORT + X86_USB_PORTS ? hc->reg[index] : 0;
}

void x86_ohci_write(x86_ohci *hc, unsigned index, lib_u32 value)
{
    lib_u32 *reg = hc->reg;
    switch (index) {
    case COMMAND:
        if (value & 1u) reset_controller(hc);
        else reg[COMMAND] |= value & 6u;
        break;
    case STATUS: reg[STATUS] &= ~value; break;
    case ENABLE: reg[ENABLE] |= value; break;
    case DISABLE: reg[ENABLE] &= ~value; break;
    case CONTROL:
    case CONTROL_HEAD:
    case CONTROL_CURRENT:
    case BULK_HEAD:
    case BULK_CURRENT:
    case INTERVAL:
    case PERIOD_START:
    case LS_THRESHOLD: reg[index] = value; break;
    case HCCA: reg[HCCA] = value & ~255u; break;
    default:
        if (index >= PORT && index < PORT + X86_USB_PORTS) port_write(hc, index, value);
        break;
    }
    interrupt(hc);
}

static lib_bool dma(x86_ohci *hc, lib_u32 address, void *data, lib_size size, lib_bool write)
{
    return hc->bus.dma(hc->bus.context, address, data, size, write);
}

/* General TDs can span two non-contiguous pages. */
static lib_bool payload(x86_ohci *hc, lib_u32 start, lib_u32 end, lib_u32 size, lib_bool write)
{
    if (!size) return LIB_TRUE;
    lib_u32 first = 4096u - (start & 4095u);
    if (size <= first) return dma(hc, start, hc->buffer, size, write);
    return dma(hc, start, hc->buffer, first, write) &&
        dma(hc, end & ~4095u, hc->buffer + first, size - first, write);
}

static x86_usb_disc *find_device(x86_ohci *hc, unsigned address)
{
    for (unsigned i = 0; i < X86_USB_PORTS; ++i)
        if ((hc->reg[PORT + i] & 7u) == 3u && hc->ports[i].address == address)
            return &hc->ports[i];
    return LIB_NULL;
}

static lib_bool transfer(x86_ohci *hc, lib_u32 *ed)
{
    lib_u32 td[4], address = ed[2] & POINTER;
    if (!dma(hc, address, td, sizeof(td), LIB_FALSE)) return LIB_FALSE;
    unsigned direction = (ed[0] >> 11) & 3u;
    if (!direction) direction = (td[0] >> 19) & 3u;
    lib_u32 size = 0;
    if (td[1]) {
        size = (td[3] & 4095u) + 1u;
        if ((td[1] ^ td[3]) & ~4095u) size += 4096u;
        if (size < (td[1] & 4095u)) return LIB_FALSE;
        size -= td[1] & 4095u;
    }
    if (direction != 2 && !payload(hc, td[1], td[3], size, LIB_FALSE)) return LIB_FALSE;
    x86_usb_disc *device = find_device(hc, ed[0] & 127u);
    int result = device ? x86_usb_packet(device, (ed[0] >> 7) & 15u,
        direction, hc->buffer, size) : -1;
    unsigned cc = device ? 4 : 5;
    if (result >= 0) {
        lib_u32 actual = (lib_u32)result;
        if (direction == 2 && !payload(hc, td[1], td[3], actual, LIB_TRUE)) return LIB_FALSE;
        cc = actual < size && !(td[0] & (1u << 18)) ? 9 : 0;
        if (actual == size) td[1] = 0;
        else if ((td[1] & 4095u) + actual >= 4096u)
            td[1] = (td[3] & ~4095u) | ((td[1] + actual) & 4095u);
        else td[1] += actual;
    }
    ed[2] = (td[2] & POINTER) | (cc ? 1u : 2u);
    td[0] = (td[0] & 0x03ffffffu) | (cc << 28);
    td[2] = hc->reg[DONE_HEAD];
    hc->reg[DONE_HEAD] = address;
    return dma(hc, address, td, sizeof(td), LIB_TRUE);
}

static lib_bool service_list(x86_ohci *hc, unsigned head, unsigned flag)
{
    lib_u32 at = hc->reg[head] & POINTER;
    unsigned budget = 256;
    while (at) {
        lib_u32 ed[4];
        if (!budget-- || !dma(hc, at, ed, sizeof(ed), LIB_FALSE)) return LIB_FALSE;
        if (!(ed[0] & 0xc000u)) {
            lib_u32 old = ed[2];
            while (!(ed[2] & 1u) && (ed[2] & POINTER) != (ed[1] & POINTER)) {
                if (!budget-- || !transfer(hc, ed)) return LIB_FALSE;
            }
            if (old != ed[2] && !dma(hc, at + 8, ed + 2, 4, LIB_TRUE)) return LIB_FALSE;
        }
        at = ed[3] & POINTER;
    }
    hc->reg[COMMAND] &= ~flag;
    return LIB_TRUE;
}

static lib_bool frame(x86_ohci *hc, lib_u32 elapsed, lib_bool master)
{
    lib_u32 *r = hc->reg;
    r[FRAME] = (r[FRAME] + elapsed) & 0xffffu;
    r[REMAINING] = r[INTERVAL] & 0x80003fffu;
    r[STATUS] |= SOF;
    if (!r[HCCA] || !master) return LIB_TRUE;
    if (!dma(hc, r[HCCA] + 128, r + FRAME, 4, LIB_TRUE)) return LIB_FALSE;
    if ((r[CONTROL] & 16u) && (r[COMMAND] & 2u) &&
        !service_list(hc, CONTROL_HEAD, 2)) return LIB_FALSE;
    if ((r[CONTROL] & 32u) && (r[COMMAND] & 4u) &&
        !service_list(hc, BULK_HEAD, 4)) return LIB_FALSE;
    if (r[DONE_HEAD] && !(r[STATUS] & WRITEBACK)) {
        lib_u32 done = r[DONE_HEAD] | ((r[STATUS] & r[ENABLE]) ? 1u : 0u);
        if (!dma(hc, r[HCCA] + 132, &done, 4, LIB_TRUE)) return LIB_FALSE;
        r[DONE_HEAD] = 0;
        r[STATUS] |= WRITEBACK;
    }
    return LIB_TRUE;
}

lib_bool x86_ohci_service(x86_ohci *hc, lib_u64 ticks, lib_bool master)
{
    lib_u64 now = ticks / 1000000u;
    if (now == hc->frame) return LIB_FALSE;
    lib_u32 elapsed = (lib_u32)(now - hc->frame);
    hc->frame = now;
    /* A connected port wakes an idle, remote-wake enabled root hub. */
    if ((hc->reg[CONTROL] & 0x4c0u) == 0x4c0u && (hc->reg[STATUS] & HUB_CHANGE)) {
        hc->reg[CONTROL] &= ~0x80u;
        hc->reg[STATUS] |= 8u;
    }
    if ((hc->reg[CONTROL] & 0xc0u) != 0x80u) return interrupt(hc);
    if (!frame(hc, elapsed, master)) {
        hc->reg[STATUS] |= FATAL;
        hc->reg[CONTROL] &= ~0xc0u;
    }
    return interrupt(hc);
}
