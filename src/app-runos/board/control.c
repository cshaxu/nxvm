#include "display_interface.h"
#include "resources_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/yield_interface.h"

/* BAR3 belongs to the enhanced driver only after explicit negotiation.
 * One DMA list at a time. Completion remains latched until acknowledged. */
enum {
    APP_RUNOS_BOARD_PROTOCOL = 1,
    APP_RUNOS_BOARD_CONTROL = 0,
    APP_RUNOS_BOARD_MASK = 4,
    APP_RUNOS_BOARD_PENDING = 8,
    APP_RUNOS_BOARD_SUBMIT = 12,
    APP_RUNOS_BOARD_FENCE = 16,
    APP_RUNOS_BOARD_CAPACITY = 20,
    APP_RUNOS_BOARD_PACKET_COUNT = 24,
    APP_RUNOS_BOARD_SCANOUT = 28,
    APP_RUNOS_BOARD_UPLOAD = 1,
    APP_RUNOS_BOARD_READBACK = 2,
    APP_RUNOS_BOARD_FILL = 3,
    APP_RUNOS_BOARD_BLIT = 4,
    APP_RUNOS_BOARD_COLOR = 5,
    APP_RUNOS_BOARD_RENDER_CLEAR = 6,
    APP_RUNOS_BOARD_STRETCH = 7,
    APP_RUNOS_BOARD_DRAW = 8
};

typedef struct app_runos_board_packet {
    lib_u32 version, size, operation;
    lib_u32 operand, offset, bytes, rows, pitch, source_pitch;
} app_runos_board_packet;

void app_runos_board_display_interrupt(app_runos_board_display *display)
{
    const app_runos_board_control *control = &display->control;
    if (control->pending & control->mask)
        nxvm_hardware_board_base_pic_irq_source_assert(display->pci.interrupt);
    else nxvm_hardware_board_base_pic_irq_source_deassert(display->pci.interrupt);
}

lib_bool app_runos_board_display_retrace(app_runos_board_display *display)
{
    app_runos_board_control *control = &display->control;
    if (display->chip.pending) control->surface = 0;
    nxvm_hardware_chips_svga_retrace(&display->chip);
    if (!(control->mask & APP_RUNOS_BOARD_VSYNC)) return LIB_FALSE;
    /* Hiding the WDDM source stops fetches, not the vertical clock.
     * Keep the last latched address until a surface is visible again. */
    if (display->chip.mode) control->scanout = app_runos_board_display_origin(display) * 4u;
    control->pending |= APP_RUNOS_BOARD_VSYNC;
    app_runos_board_display_interrupt(display);
    return LIB_TRUE;
}

static void app_runos_board_control_decode(void *owner, lib_bool enabled)
{
    app_runos_board_control *control = owner;
    if (enabled || !control->active) return;
    *control = (app_runos_board_control){.bus = control->bus, .display = control->display};
    app_runos_board_display_interrupt(control->display);
}

static lib_status app_runos_board_control_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes <= 4u - (address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status app_runos_board_control_read(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const app_runos_board_control *control = owner;
    lib_u32 value = 0;
    switch (address & 0xffcu) {
    case APP_RUNOS_BOARD_CONTROL: value = APP_RUNOS_BOARD_PROTOCOL | (control->active ? 0x80000000u : 0u); break;
    case APP_RUNOS_BOARD_MASK: value = control->mask; break;
    case APP_RUNOS_BOARD_PENDING: value = control->pending; break;
    case APP_RUNOS_BOARD_SUBMIT: value = control->queued; break;
    case APP_RUNOS_BOARD_SCANOUT: value = control->scanout; break;
    case APP_RUNOS_BOARD_CAPACITY: value = control->display->chip.bytes; break;
    case APP_RUNOS_BOARD_FENCE: value = control->completed; break;
    }
    lib_memory_copy(lib_uptr_to_pointer(dest), (lib_u8 *)&value + (address & 3u), bytes);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_control_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    app_runos_board_control *control = owner;
    if (bytes != 4u) return LIB_STATUS_OK;
    const unsigned reg = address & 4095u;
    lib_u32 value;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), sizeof(value));
    if (reg == APP_RUNOS_BOARD_CONTROL) {
        if (!value) app_runos_board_control_decode(control, LIB_FALSE);
        else if (value == APP_RUNOS_BOARD_PROTOCOL && !control->display->armed &&
            control->display->pci.interrupt) {
            if (!control->active) control->packets = 1;
            control->active = LIB_TRUE;
        }
        return LIB_STATUS_OK;
    }
    if (!control->active) return LIB_STATUS_OK;
    switch (reg) {
    case APP_RUNOS_BOARD_MASK:
        control->mask = value & (APP_RUNOS_BOARD_VIEWPORT | APP_RUNOS_BOARD_COMPLETE | APP_RUNOS_BOARD_FAULT | APP_RUNOS_BOARD_VSYNC);
        if (!(control->mask & APP_RUNOS_BOARD_VSYNC)) control->pending &= ~(lib_u32)APP_RUNOS_BOARD_VSYNC;
        break;
    case APP_RUNOS_BOARD_PENDING:
        control->pending &= ~value;
        break;
    case APP_RUNOS_BOARD_PACKET_COUNT:
        if (!control->queued) control->packets = value;
        break;
    case APP_RUNOS_BOARD_SUBMIT:
        if (control->queued || (control->pending & (APP_RUNOS_BOARD_COMPLETE | APP_RUNOS_BOARD_FAULT)))
            control->pending |= APP_RUNOS_BOARD_FAULT;
        else {
            control->descriptor = value;
            control->queued = LIB_TRUE;
            x86_core_base_machine_yield_budget(control->bus->core);
        }
        break;
    }
    app_runos_board_display_interrupt(control->display);
    return LIB_STATUS_OK;
}

static lib_bool app_runos_board_rectangle(lib_u32 size, lib_u32 offset,
    lib_u32 bytes, lib_u32 pitch, lib_u32 rows)
{
    if (!rows || !bytes || pitch < bytes || offset >= size || bytes > size - offset) return LIB_FALSE;
    return rows - 1u <= (size - offset - bytes) / pitch;
}

static lib_bool app_runos_board_present(nxvm_hardware_chips_svga_device *chip,
    const app_runos_board_packet *p)
{
    if (!app_runos_board_rectangle(chip->bytes, p->offset, p->bytes, p->pitch, p->rows))
        return LIB_FALSE;
    const lib_bool copy = p->operation == APP_RUNOS_BOARD_BLIT;
    if (copy && !app_runos_board_rectangle(chip->bytes, p->operand, p->bytes, p->source_pitch, p->rows))
        return LIB_FALSE;
    if (!copy && ((p->offset | p->pitch | p->bytes) & 3u)) return LIB_FALSE;
    lib_u8 *base = (lib_u8 *)chip->pixels;
    for (lib_u32 i = 0; i < p->rows; ++i) {
        const lib_u32 row = copy && p->offset > p->operand ? p->rows - i - 1u : i;
        lib_u8 *dest = base + p->offset + row * p->pitch;
        if (copy) lib_memory_move(dest, base + p->operand + row * p->source_pitch, p->bytes);
        else for (lib_u32 j = 0; j < p->bytes; j += 4)
            lib_memory_copy(dest + j, &p->operand, sizeof(p->operand));
    }
    return LIB_TRUE;
}

static lib_bool app_runos_board_render_packet(app_runos_board_control *control,
    const app_runos_board_packet *p)
{
    const lib_u32 size = control->display->chip.bytes;
    app_runos_board_render job = {
        .offset = p->offset, .pitch = p->pitch, .bytes = p->bytes, .rows = p->rows, .operand = p->operand
    };
    if (p->operation != APP_RUNOS_BOARD_RENDER_CLEAR) {
        job.source_width = p->bytes >> 16;
        job.source_height = p->rows >> 16;
        job.source_pitch = p->source_pitch;
        job.bytes &= 0xffffu;
        job.rows &= 0xffffu;
        if ((job.operand | job.source_pitch) & 3u ||
            !app_runos_board_rectangle(size, job.operand, job.source_width * 4u,
                job.source_pitch, job.source_height)) return LIB_FALSE;
    }
    if (((job.offset | job.bytes | job.pitch) & 3u) ||
        !app_runos_board_rectangle(size, job.offset, job.bytes, job.pitch, job.rows)) return LIB_FALSE;
    if (p->operation == APP_RUNOS_BOARD_DRAW) {
        if (control->packets * sizeof(*p) != sizeof(*p) + sizeof(control->strip) ||
            app_runos_board_pci_transfer(control->bus, &control->display->pci,
                control->descriptor + sizeof(*p), &control->strip, sizeof(control->strip),
                X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK ||
            control->strip.count < 3 || control->strip.count > 4) return LIB_FALSE;
    } else {
        if (control->packets != 1) return LIB_FALSE;
        control->strip.count = 0;
    }
    control->render = job;
    return LIB_TRUE;
}

static lib_bool app_runos_board_transfer_pixels(app_runos_board_control *control, lib_u32 index)
{
    app_runos_board_display *display = control->display;
    app_runos_board_packet packet;
    if (app_runos_board_pci_transfer(control->bus, &display->pci, control->descriptor,
            &packet, sizeof(packet), X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (packet.version != APP_RUNOS_BOARD_PROTOCOL || packet.size != sizeof(packet)) return LIB_FALSE;
    if (packet.operation == APP_RUNOS_BOARD_DRAW || packet.operation == APP_RUNOS_BOARD_STRETCH ||
        packet.operation == APP_RUNOS_BOARD_RENDER_CLEAR)
        return !index && app_runos_board_render_packet(control, &packet);
    if (!packet.bytes || packet.offset >= display->chip.bytes ||
        packet.bytes > display->chip.bytes - packet.offset) return LIB_FALSE;

    lib_u8 *surface = (lib_u8 *)display->chip.pixels + packet.offset;
    switch (packet.operation) {
    case APP_RUNOS_BOARD_BLIT:
    case APP_RUNOS_BOARD_COLOR:
        if (!app_runos_board_present(&display->chip, &packet)) return LIB_FALSE;
        break;
    case APP_RUNOS_BOARD_FILL:
        if ((packet.offset | packet.bytes) & 3u) return LIB_FALSE;
        for (lib_u32 i = 0; i < packet.bytes; i += 4)
            lib_memory_copy(surface + i, &packet.operand, sizeof(packet.operand));
        break;
    case APP_RUNOS_BOARD_UPLOAD:
    case APP_RUNOS_BOARD_READBACK:
        if (app_runos_board_pci_transfer(control->bus, &display->pci, packet.operand,
                surface, packet.bytes, packet.operation == APP_RUNOS_BOARD_UPLOAD
                    ? X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ
                    : X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) return LIB_FALSE;
        break;
    default:
        return LIB_FALSE;
    }
    return LIB_TRUE;
}

void app_runos_board_display_service(app_runos_board_display *display)
{
    app_runos_board_control *control = &display->control;
    /* One page of kernel descriptors per submission. An empty buffer
     * orders a fence after earlier transfers without fetching guest RAM. */
    const lib_u32 count = control->packets;
    const lib_u32 stride = sizeof(app_runos_board_packet);
    lib_bool done = count <= 4096u / stride &&
        (!count || control->descriptor <= LIB_UINT32_MAX - (count * stride - 1u));
    for (lib_u32 i = 0; done && i < count; ++i) {
        done = app_runos_board_transfer_pixels(control, i);
        if (control->render.bytes) return;
        control->descriptor += stride;
    }
    app_runos_board_display_finish(display, done);
}

void app_runos_board_display_finish(app_runos_board_display *display, lib_bool done)
{
    app_runos_board_control *control = &display->control;
    control->queued = LIB_FALSE;
    control->render.bytes = 0;
    if (done) ++control->completed;
    control->pending |= done ? APP_RUNOS_BOARD_COMPLETE : APP_RUNOS_BOARD_FAULT;
    app_runos_board_display_interrupt(display);
}

lib_status app_runos_board_control_install(app_runos_board_pci_bus *bus, app_runos_board_display *display)
{
    app_runos_board_control *control = &display->control;
    control->bus = bus;
    control->display = display;
    display->pci.bars[3] = (app_runos_board_pci_bar){
        .bytes = 4096u, .owner = control, .decode_changed = app_runos_board_control_decode
    };
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = APP_RUNOS_BOARD_HIGH_PCI_FIRST, .bytes = 4096u,
        .callbacks = {app_runos_board_control_read, app_runos_board_control_write, app_runos_board_control_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(bus->core,
        &route, 1u, LIB_NULL, LIB_NULL, control);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_set_memory_device_range(bus->core, control, 0, 0);
}
