#include "ohci_interface.h"
#include "power_interface.h"
#include "resources_interface.h"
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

static lib_bool interrupt(runos_ohci *hc)
{
    lib_u32 mask = hc->reg[ENABLE];
    if ((mask & MASTER) && (mask & hc->reg[STATUS])) {
        x86_nxvm_board_pic_irq_source_assert(hc->pci.interrupt);
        return LIB_TRUE;
    }
    x86_nxvm_board_pic_irq_source_deassert(hc->pci.interrupt);
    return LIB_FALSE;
}

static void reset_controller(runos_ohci *hc)
{
    lib_memory_set(hc->reg, 0, sizeof(hc->reg));
    hc->reg[REVISION] = 0x10;
    hc->reg[INTERVAL] = 0x2edf;
    hc->reg[LS_THRESHOLD] = 0x628;
    hc->reg[HUB_A] = 0x02000200u | RUNOS_USB_PORTS;
    for (unsigned i = 0; i < RUNOS_USB_PORTS; ++i) {
        hc->reg[PORT + i] = hc->ports[i].drive.letter ? 0x101 : 0x100;
        runos_usb_disc_reset(&hc->ports[i]);
    }
    interrupt(hc);
}

void runos_ohci_reset(runos_ohci *hc)
{
    if (!hc->bus) return;
    reset_controller(hc);
    hc->frame = hc->scan = 0;
}

void runos_ohci_close(runos_ohci *hc)
{
    for (unsigned i = 0; i < RUNOS_USB_PORTS; ++i)
        runos_optical_close(&hc->ports[i].drive);
}

static lib_bool bound(const runos_ohci *hc, lib_u32 number, lib_u32 letters)
{
    for (lib_size i = 0; i < hc->fixed_count; ++i)
        if (hc->fixed[i]->number == number && (letters & (1u << (hc->fixed[i]->letter - 'A'))))
            return LIB_TRUE;
    for (unsigned i = 0; i < RUNOS_USB_PORTS; ++i) {
        const runos_optical *drive = &hc->ports[i].drive;
        if (drive->letter && drive->number == number) return LIB_TRUE;
    }
    return LIB_FALSE;
}

static void scan(runos_ohci *hc)
{
    const lib_u32 present = runos_optical_letters();
    lib_u32 letters = present & ~hc->reserved;
    lib_u32 added = letters & ~hc->letters;
    hc->letters &= letters;
    for (unsigned i = 0; i < RUNOS_USB_PORTS; ++i) {
        runos_optical *drive = &hc->ports[i].drive;
        if (!drive->letter || (letters & (1u << (drive->letter - 'A')))) continue;
        runos_optical_close(drive);
        drive->letter = 0;
        hc->reg[PORT + i] = 0x10100;
        hc->reg[STATUS] |= HUB_CHANGE;
    }
    for (char letter = 'A'; added; ++letter, added >>= 1) {
        if (!(added & 1u)) continue;
        unsigned i = 0;
        while (i < RUNOS_USB_PORTS && hc->ports[i].drive.letter) ++i;
        if (i == RUNOS_USB_PORTS) break;
        runos_optical drive;
        if (!runos_optical_probe(&drive, letter)) continue;
        if (bound(hc, drive.number, present)) {
            runos_optical_close(&drive);
            continue;
        }
        hc->ports[i].drive = drive;
        hc->letters |= 1u << (letter - 'A');
        runos_usb_disc_reset(&hc->ports[i]);
        hc->reg[PORT + i] = 0x10101;
        hc->reg[STATUS] |= HUB_CHANGE;
    }
}

static void port_write(runos_ohci *hc, unsigned index, lib_u32 value)
{
    lib_u32 *port = &hc->reg[index];
    *port &= ~(value & 0x1f0000u);
    if (value & 1u) *port &= ~2u;
    if (!(*port & 1u)) return;
    if (value & 2u) *port |= 2u;
    if (value & 4u) *port |= 4u;
    if (value & 8u) *port = (*port & ~4u) | 0x40000u;
    if (value & 16u) {
        runos_usb_disc_reset(&hc->ports[index - PORT]);
        *port = (*port & ~4u) | 0x100002u;
    }
    if (*port & 0x1f0000u) hc->reg[STATUS] |= HUB_CHANGE;
}

static lib_status query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes <= 4u - (address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status read_mmio(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const runos_ohci *hc = owner;
    unsigned index = (address & 4095u) / 4;
    lib_u32 value = index < PORT + RUNOS_USB_PORTS ? hc->reg[index] : 0;
    if (index == DISABLE) value = hc->reg[ENABLE];
    lib_memory_copy(lib_uptr_to_pointer(dest), (lib_u8 *)&value + (address & 3u), bytes);
    return LIB_STATUS_OK;
}

static lib_status write_mmio(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    runos_ohci *hc = owner;
    unsigned index = (address & 4095u) / 4;
    lib_u32 *reg = hc->reg;
    lib_u32 value = 0;
    lib_memory_copy((lib_u8 *)&value + (address & 3u), lib_uptr_to_pointer(source), bytes);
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
        if (index >= PORT && index < PORT + RUNOS_USB_PORTS) port_write(hc, index, value);
        break;
    }
    interrupt(hc);
    return LIB_STATUS_OK;
}

static lib_bool dma(runos_ohci *hc, lib_u32 address, void *data, lib_size size, lib_bool write)
{
    return runos_pci_transfer(hc->bus, &hc->pci, address, data, size,
        write ? X86_CORE_MACHINE_MEMORY_ACCESS_WRITE : X86_CORE_MACHINE_MEMORY_ACCESS_READ)
        == LIB_STATUS_OK;
}

/* General TDs can span two non-contiguous pages. */
static lib_bool payload(runos_ohci *hc, lib_u32 start, lib_u32 end, lib_u32 size, lib_bool write)
{
    if (!size) return LIB_TRUE;
    lib_u32 first = 4096u - (start & 4095u);
    if (size <= first) return dma(hc, start, hc->buffer, size, write);
    return dma(hc, start, hc->buffer, first, write) &&
        dma(hc, end & ~4095u, hc->buffer + first, size - first, write);
}

static runos_usb_disc *find_device(runos_ohci *hc, unsigned address)
{
    for (unsigned i = 0; i < RUNOS_USB_PORTS; ++i)
        if ((hc->reg[PORT + i] & 7u) == 3u && hc->ports[i].address == address)
            return &hc->ports[i];
    return LIB_NULL;
}

static lib_bool transfer(runos_ohci *hc, lib_u32 *ed)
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
    runos_usb_disc *device = find_device(hc, ed[0] & 127u);
    int result = device ? runos_usb_packet(device, (ed[0] >> 7) & 15u,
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

static lib_bool service_list(runos_ohci *hc, unsigned head, unsigned flag)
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

static lib_bool frame(runos_ohci *hc, lib_u32 elapsed)
{
    lib_u32 *r = hc->reg;
    r[FRAME] = (r[FRAME] + elapsed) & 0xffffu;
    r[REMAINING] = r[INTERVAL] & 0x80003fffu;
    r[STATUS] |= SOF;
    if (!r[HCCA] || !(hc->pci.command & 4u)) return LIB_TRUE;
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

lib_bool runos_ohci_service(runos_ohci *hc, lib_u64 ticks)
{
    if (!hc->bus) return LIB_FALSE;
    lib_u64 now = ticks / 1000000u;
    if (now == hc->frame) return LIB_FALSE;
    lib_u32 elapsed = (lib_u32)(now - hc->frame);
    hc->frame = now;
    if (now >= hc->scan) {
        scan(hc);
        hc->scan = now + 500;
    }
    /* A connected port wakes an idle, remote-wake enabled root hub. */
    if ((hc->reg[CONTROL] & 0x4c0u) == 0x4c0u && (hc->reg[STATUS] & HUB_CHANGE)) {
        hc->reg[CONTROL] &= ~0x80u;
        hc->reg[STATUS] |= 8u;
    }
    if ((hc->reg[CONTROL] & 0xc0u) != 0x80u) return interrupt(hc);
    if (!frame(hc, elapsed)) {
        hc->reg[STATUS] |= FATAL;
        hc->reg[CONTROL] &= ~0xc0u;
    }
    return interrupt(hc);
}

lib_status runos_ohci_install(runos_pci_bus *bus, runos_ohci *hc)
{
    hc->bus = bus;
    hc->pci = (runos_pci_function){
        .identity = 0x00055255u, .class_revision = 0x0c031010u,
        .interrupt = bus->power->usb_irq, .wired_irq = RUNOS_USB_IRQ,
        .master_capable = LIB_TRUE, .bars = {{.bytes = 4096, .owner = hc}}
    };
    bus->slots[5] = &hc->pci;
    const x86_core_machine_memory_device_route route = {
        .physical_start = RUNOS_PCI_FIRST, .bytes = 4096,
        .callbacks = {read_mmio, write_mmio, query},
        .mode = X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_machine_install_memory_device_routes(bus->core,
        &route, 1, LIB_NULL, LIB_NULL, hc);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_machine_set_memory_device_range(bus->core, hc, 0, 0);
}
