#include "display_interface.h"
#include "resources_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/yield_interface.h"

_Static_assert(sizeof(dll_runos_board_packet) == 36, "BAR3 packet");
_Static_assert(sizeof(dll_runos_board_stretch_clip) == sizeof(dll_runos_board_packet), "BAR3 stretch clip");
_Static_assert(sizeof(dll_runos_board_strip) % sizeof(dll_runos_board_packet) == 0, "BAR3 draw");

void dll_runos_board_display_interrupt(dll_runos_board_display *display)
{
    const dll_runos_board_control *control = &display->control;
    if (control->pending & control->mask)
        ibmpc_hardware_board_base_pic_irq_source_assert(display->pci.interrupt);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(display->pci.interrupt);
}

static void dll_runos_board_control_decode(void *owner, lib_bool enabled)
{
    dll_runos_board_control *control = owner;
    if (enabled || !control->active) return;
    *control = (dll_runos_board_control){.bus = control->bus, .display = control->display};
    dll_runos_board_display_interrupt(control->display);
}

static lib_status dll_runos_board_control_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes <= 4u - (address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_runos_board_control_read(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const dll_runos_board_control *control = owner;
    lib_u32 value = 0;
    switch ((address & 4095u) / 4u) {
    case DLL_RUNOS_BOARD_CONTROL: value = DLL_RUNOS_BOARD_PROTOCOL | (control->active ? DLL_RUNOS_BOARD_ACTIVE : 0u); break;
    case DLL_RUNOS_BOARD_MASK: value = control->mask; break;
    case DLL_RUNOS_BOARD_PENDING: value = control->pending; break;
    case DLL_RUNOS_BOARD_SUBMIT: value = control->queued; break;
    case DLL_RUNOS_BOARD_SCANOUT: value = control->scanout; break;
    case DLL_RUNOS_BOARD_FRAME_REMAINING: {
        /* Q16 frame fraction, rounded up. Zero means no active raster. */
        const dll_runos_board_display *display = control->display;
        const lib_u32 period = display->chip.period;
        if ((display->chip.mode || control->active) && display->until_retrace_ns && display->until_retrace_ns <= period)
            value = (lib_u32)(((lib_u64)display->until_retrace_ns * 65536u + period - 1u) / period);
        break;
    }
    case DLL_RUNOS_BOARD_QUEUE_DEPTH: value = 2; break;
    case DLL_RUNOS_BOARD_DRAW_VERSION: value = DLL_RUNOS_BOARD_DRAW_REVISION; break;
    case DLL_RUNOS_BOARD_DRAW_LIMIT: value = sizeof(control->strip); break;
    case DLL_RUNOS_BOARD_DMA_LIMIT: value = DLL_RUNOS_BOARD_DMA_BYTES; break;
    case DLL_RUNOS_BOARD_CAPACITY: value = control->display->chip.bytes; break;
    case DLL_RUNOS_BOARD_FENCE: value = control->completed; break;
    }
    lib_memory_copy(lib_uptr_to_pointer(dest), (lib_u8 *)&value + (address & 3u), bytes);
    return LIB_STATUS_OK;
}

const lib_u32 *dll_runos_board_display_gamma(const dll_runos_board_display *display)
{
    return display->control.gamma_enabled ? display->control.ramp : LIB_NULL;
}

/* Publish a complete ramp between frames. The default linear mapping
 * needs no conversion even if the guest explicitly uploads it. */
static void dll_runos_board_gamma(dll_runos_board_control *control, lib_u32 enable)
{
    control->gamma_enabled = LIB_FALSE;
    if (!enable) return;
    for (lib_u32 i = 0; i < DLL_RUNOS_BOARD_GAMMA_ENTRIES; ++i) {
        if (control->staging[i] == i * 0x010101u) continue;
        lib_memory_copy(control->ramp, control->staging, sizeof(control->ramp));
        control->gamma_enabled = LIB_TRUE;
        return;
    }
}

void dll_runos_board_display_ack(dll_runos_board_control *control, lib_u32 value)
{
    if (value & control->pending & DLL_RUNOS_BOARD_COMPLETE && control->posted) {
        control->descriptor = control->next_descriptor;
        control->packets = control->next_packets;
        control->queued = LIB_TRUE;
        control->posted = LIB_FALSE;
        if (control->prepared.bytes) {
            control->render = control->prepared;
            control->accepted = control->prepared_accepted;
            control->offered = control->prepared_count;
            control->prepared.bytes = 0;
        }
        x86_core_base_machine_yield_budget(control->bus->core);
    }
    control->pending &= ~value;
}

static lib_status dll_runos_board_control_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    dll_runos_board_control *control = owner;
    /* The route rejects accesses spanning adjacent registers. */
    if (bytes != 4u) return LIB_STATUS_OK;
    const unsigned reg = (address & 4095u) / 4u;
    lib_u32 value;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), sizeof(value));
    if (reg == DLL_RUNOS_BOARD_CONTROL) {
        if (!value) dll_runos_board_control_decode(control, LIB_FALSE);
        else if (value == DLL_RUNOS_BOARD_PROTOCOL && !control->display->armed &&
            control->display->pci.interrupt) {
            if (!control->active) control->packets = 1;
            control->active = LIB_TRUE;
        }
        return LIB_STATUS_OK;
    }
    if (!control->active) return LIB_STATUS_OK;
    if (reg >= DLL_RUNOS_BOARD_GAMMA_TABLE &&
        reg < DLL_RUNOS_BOARD_GAMMA_TABLE + DLL_RUNOS_BOARD_GAMMA_ENTRIES) {
        control->staging[reg - DLL_RUNOS_BOARD_GAMMA_TABLE] = value & 0xffffffu;
        return LIB_STATUS_OK;
    }
    switch (reg) {
    case DLL_RUNOS_BOARD_GAMMA_ENABLE:
        dll_runos_board_gamma(control, value);
        break;
    case DLL_RUNOS_BOARD_MASK:
        control->mask = value & (DLL_RUNOS_BOARD_VIEWPORT | DLL_RUNOS_BOARD_COMPLETE | DLL_RUNOS_BOARD_FAULT | DLL_RUNOS_BOARD_VSYNC);
        if (!(control->mask & DLL_RUNOS_BOARD_VSYNC)) control->pending &= ~(lib_u32)DLL_RUNOS_BOARD_VSYNC;
        break;
    case DLL_RUNOS_BOARD_PENDING:
        dll_runos_board_display_ack(control, value);
        break;
    case DLL_RUNOS_BOARD_NEXT_SCANOUT: {
        /* BAR3 posts a byte address. BAR1 latches a pixel origin. */
        const lib_u32 pixel = (control->display->chip.mode >> 24) / 8u;
        if (!(value & 3u) && value < control->display->chip.bytes && pixel >= 2u)
            control->next_surface = value / pixel + 1u;
        break;
    }
    case DLL_RUNOS_BOARD_NEXT_COUNT:
        if (!control->posted) control->next_packets = value;
        break;
    case DLL_RUNOS_BOARD_NEXT_SUBMIT:
        if (control->posted || (!control->queued && !(control->pending & DLL_RUNOS_BOARD_COMPLETE)))
            control->pending |= DLL_RUNOS_BOARD_FAULT;
        else {
            control->next_descriptor = value;
            control->posted = LIB_TRUE;
            x86_core_base_machine_yield_budget(control->bus->core);
        }
        break;
    case DLL_RUNOS_BOARD_PACKET_COUNT:
        if (!control->queued) control->packets = value;
        break;
    case DLL_RUNOS_BOARD_SUBMIT:
        if (control->queued || (control->pending & (DLL_RUNOS_BOARD_COMPLETE | DLL_RUNOS_BOARD_FAULT)))
            control->pending |= DLL_RUNOS_BOARD_FAULT;
        else {
            control->descriptor = value;
            control->queued = LIB_TRUE;
            x86_core_base_machine_yield_budget(control->bus->core);
        }
        break;
    }
    dll_runos_board_display_interrupt(control->display);
    return LIB_STATUS_OK;
}

static lib_bool dll_runos_board_rectangle(lib_u32 size, lib_u32 offset,
    lib_u32 bytes, lib_u32 pitch, lib_u32 rows)
{
    if (!rows || !bytes || pitch < bytes || offset >= size || bytes > size - offset) return LIB_FALSE;
    return rows - 1u <= (size - offset - bytes) / pitch;
}

static lib_bool dll_runos_board_present(ibmpc_hardware_chips_svga_device *chip,
    const dll_runos_board_packet *p)
{
    if (!dll_runos_board_rectangle(chip->bytes, p->offset, p->bytes, p->pitch, p->rows))
        return LIB_FALSE;
    const lib_bool copy = p->operation == DLL_RUNOS_BOARD_BLIT;
    if (copy && !dll_runos_board_rectangle(chip->bytes, p->source, p->bytes, p->source_pitch, p->rows))
        return LIB_FALSE;
    const lib_u32 step = p->operation == DLL_RUNOS_BOARD_CLEAR_D16 ? 2u : 4u;
    if (!copy && ((p->offset | p->pitch | p->bytes) & (step - 1u))) return LIB_FALSE;
    const lib_u32 first = p->operation == DLL_RUNOS_BOARD_CLEAR_STENCIL ? 3u : 0u;
    const lib_u32 end = p->operation == DLL_RUNOS_BOARD_CLEAR_DEPTH ? 3u : step;
    lib_u8 *base = (lib_u8 *)chip->pixels;
    for (lib_u32 i = 0; i < p->rows; ++i) {
        const lib_u32 row = copy && p->offset > p->source ? p->rows - i - 1u : i;
        lib_u8 *dest = base + p->offset + row * p->pitch;
        if (copy) lib_memory_move(dest, base + p->source + row * p->source_pitch, p->bytes);
        else for (lib_u32 j = 0; j < p->bytes; j += step)
            lib_memory_copy(dest + j + first, (const lib_u8 *)&p->source + first, end - first);
    }
    return LIB_TRUE;
}

static lib_bool dll_runos_board_sample_area(lib_u32 size, lib_u32 offset, lib_u32 width,
    lib_u32 pitch, lib_u32 height, lib_u32 code)
{
    const lib_u32 format = dll_runos_board_sample_format(code);
    const lib_u32 levels = dll_runos_board_sample_levels(code);
    const lib_u32 step = dll_runos_board_sample_bytes(format);
    const lib_u32 cube = dll_runos_board_sample_cube(code);
    const lib_u32 depth = dll_runos_board_sample_depth(code);
    if (levels > 1 || cube || depth) {
        const lib_u32 bytes = dll_runos_board_texture_bytes(width, height, depth, cube, format, levels);
        if (!bytes || offset > size || bytes > size - offset ||
            pitch != dll_runos_board_level_pitch(width, format)) return LIB_FALSE;
    }
    if (dll_runos_board_block_format(format)) {
        if (((width | height) & 3u) || pitch % step) return LIB_FALSE;
        width /= 4u;
        height /= 4u;
    }
    return width <= size / step && !((offset | pitch) & 3u) &&
        dll_runos_board_rectangle(size, offset, width * step, pitch, height);
}

static lib_bool dll_runos_board_textures(const dll_runos_board_strip *strip, lib_u32 size)
{
    for (lib_u32 i = 0; i < DLL_RUNOS_BOARD_SAMPLERS - 1; ++i) {
        const dll_runos_board_texture *t = &strip->textures[i];
        if (!t->width) continue;
        if (!dll_runos_board_sample_area(size, t->offset, t->width, t->pitch, t->height, t->xrgb))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool dll_runos_board_face_valid(const dll_runos_board_stencil_face *face)
{
    return face->fail >= 1 && face->fail <= 8 && face->zfail >= 1 && face->zfail <= 8 &&
        face->pass >= 1 && face->pass <= 8 && face->func >= 1 && face->func <= 8;
}

static lib_bool dll_runos_board_depth(const dll_runos_board_strip *strip, lib_u32 bytes,
    const dll_runos_board_render *job, lib_u32 size)
{
    const dll_runos_board_draw_state *state = &strip->state;
    const dll_runos_board_stencil *stencil = &strip->stencil;
    const lib_bool extended = bytes >= DLL_RUNOS_BOARD_EXTENDED_BYTES;
    const lib_bool d24 = extended && stencil->d24s8;
    if (extended && stencil->enabled && (!d24 || !dll_runos_board_face_valid(&stencil->front) ||
        (stencil->two_sided && !dll_runos_board_face_valid(&stencil->back)))) return LIB_FALSE;
    if (!state->depth_func) return !state->depth_write && !d24;
    const lib_u32 row = d24 ? job->bytes : job->bytes / 2u;
    if (state->depth_func > 8 || state->depth_write > 1 ||
        ((state->depth_offset | state->depth_pitch) & 3u) ||
        !dll_runos_board_rectangle(size, state->depth_offset, row,
            state->depth_pitch, job->rows)) return LIB_FALSE;
    const lib_u32 last = job->rows - 1u;
    return state->depth_offset >= job->offset + last * job->pitch + job->bytes ||
        job->offset >= state->depth_offset + last * state->depth_pitch + row;
}

static lib_bool dll_runos_board_stretch_region(dll_runos_board_control *control,
    dll_runos_board_render *job)
{
    dll_runos_board_stretch_clip *clip = &job->clip;
    if (dll_runos_board_pci_transfer(control->bus, &control->display->pci,
            control->descriptor + sizeof(dll_runos_board_packet), clip, sizeof(*clip),
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK) return LIB_FALSE;
    /* The host scales to the complete image, even for a one-pixel clip. */
    return clip->width <= DLL_RUNOS_BOARD_STRETCH_LIMIT && clip->height <= DLL_RUNOS_BOARD_STRETCH_LIMIT &&
        clip->x < clip->width && clip->y < clip->height &&
        job->bytes / 4u <= clip->width - clip->x && job->rows <= clip->height - clip->y;
}

static lib_bool dll_runos_board_render_packet(dll_runos_board_control *control,
    const dll_runos_board_packet *p)
{
    const lib_u32 size = control->display->chip.bytes;
    dll_runos_board_render job = {
        .offset = p->offset, .pitch = p->pitch, .bytes = p->bytes, .rows = p->rows, .operand = p->source,
        .opaque = p->operation == DLL_RUNOS_BOARD_STRETCH_XRGB || p->operation == DLL_RUNOS_BOARD_LINEAR_XRGB,
        .linear = p->operation == DLL_RUNOS_BOARD_LINEAR || p->operation == DLL_RUNOS_BOARD_LINEAR_XRGB
    };
    if (p->operation != DLL_RUNOS_BOARD_RENDER_CLEAR) {
        job.source_width = p->bytes >> 16;
        job.source_height = p->rows >> 16;
        job.source_pitch = p->source_pitch;
        job.bytes &= 0xffffu;
        job.rows &= 0xffffu;
        if (p->operation != DLL_RUNOS_BOARD_DRAW &&
            !dll_runos_board_sample_area(size, job.operand, job.source_width, job.source_pitch,
                job.source_height, DLL_RUNOS_BOARD_ARGB)) return LIB_FALSE;
    }
    if (((job.offset | job.bytes | job.pitch) & 3u) ||
        !dll_runos_board_rectangle(size, job.offset, job.bytes, job.pitch, job.rows)) return LIB_FALSE;
    if (p->operation == DLL_RUNOS_BOARD_DRAW) {
        const lib_u32 bytes = (control->packets - 1u) * (lib_u32)sizeof(*p);
        const lib_u32 groups = dll_runos_board_batch_count(bytes);
        const int mesh = dll_runos_board_mesh_length(bytes);
        if (bytes > sizeof(control->draw_data) ||
            (!mesh && !groups && bytes != DLL_RUNOS_BOARD_COMPACT_BYTES && bytes != DLL_RUNOS_BOARD_EXTENDED_BYTES &&
            bytes != DLL_RUNOS_BOARD_WIDE_BYTES && bytes != sizeof(control->strip)) ||
            dll_runos_board_pci_transfer(control->bus, &control->display->pci,
                control->descriptor + sizeof(*p), control->draw_data, bytes,
                X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK ||
            (mesh && !dll_runos_board_mesh_valid(&control->strip, bytes)) ||
            (groups && (control->strip.count != 4 || control->strip.state.depth_func)) ||
            !control->strip.count || control->strip.count > 4 ||
            (!mesh && !dll_runos_board_depth(&control->strip, bytes, &job, size))) return LIB_FALSE;
        if (bytes < DLL_RUNOS_BOARD_EXTENDED_BYTES) control->strip.volume_depth = 0;
        const lib_u32 volume = mesh ? 0 : control->strip.volume_depth;
        if (volume > DLL_RUNOS_BOARD_VOLUME_LIMIT) return LIB_FALSE;
        if (!job.source_width && !job.source_height) {
            if (job.operand || job.source_pitch) return LIB_FALSE;
        } else if (!dll_runos_board_sample_area(size, job.operand, job.source_width, job.source_pitch,
                job.source_height, control->strip.state.source_xrgb | (volume << 8))) return LIB_FALSE;
        if (bytes == sizeof(control->strip) && !dll_runos_board_textures(&control->strip, size))
            return LIB_FALSE;
    } else {
        if (p->operation == DLL_RUNOS_BOARD_STRETCH && control->packets == 2) {
            if (!dll_runos_board_stretch_region(control, &job)) return LIB_FALSE;
        } else if (control->packets != 1) return LIB_FALSE;
        control->strip.count = 0;
    }
    control->render = job;
    return LIB_TRUE;
}

/* The descriptor lengths are consumed once. Each draw uses the same
 * validation as a stand-alone submission. A visibility boundary leaves
 * the next descriptor for service after GPU collection. */
static lib_bool dll_runos_board_list_start(dll_runos_board_control *control,
    const void *header)
{
    dll_runos_board_list list;
    _Static_assert(sizeof(list) == sizeof(dll_runos_board_packet), "draw list header");
    lib_memory_copy(&list, header, sizeof(list));
    lib_u32 left = control->packets - 1u;
    lib_u32 count = 0;
    const lib_bool filters = dll_runos_board_list_length(&list, 0) == 1;
    const lib_u32 limit = filters ? DLL_RUNOS_BOARD_LIST_LIMIT : DLL_RUNOS_BOARD_LONG_LIMIT;
    while (count < limit) {
        const lib_u32 length = dll_runos_board_list_length(&list, count);
        if (!length) break;
        /* Filter records are single packets. Draws always carry vertex data.
         * Do not mix the two completion paths in a list. */
        if (length > left || (length == 1) != filters)
            return LIB_FALSE;
        control->lengths[count++] = length;
        left -= length;
    }
    if (left || !count) return LIB_FALSE;
    control->cursor = control->descriptor + (lib_u32)sizeof(list);
    control->accepted = 0;
    control->offered = count;
    return dll_runos_board_display_follow(control);
}

lib_bool dll_runos_board_display_follow(dll_runos_board_control *control)
{
    if (control->accepted >= control->offered) return LIB_FALSE;
    control->descriptor = control->cursor;
    control->packets = control->lengths[control->accepted];
    dll_runos_board_packet packet;
    if (dll_runos_board_pci_transfer(control->bus, &control->display->pci, control->descriptor,
            &packet, sizeof(packet), X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK ||
        packet.operation != (control->packets == 1 ? DLL_RUNOS_BOARD_LINEAR : DLL_RUNOS_BOARD_DRAW) ||
        packet.version != DLL_RUNOS_BOARD_PROTOCOL ||
        packet.size != sizeof(packet)) return LIB_FALSE;
    return dll_runos_board_render_packet(control, &packet);
}

void dll_runos_board_display_accept(dll_runos_board_control *control)
{
    control->cursor += control->packets * (lib_u32)sizeof(dll_runos_board_packet);
    ++control->accepted;
}

/* Decode only the first enhanced draw. Never touch a later paging
 * buffer, blit or query before the previous fence becomes visible. */
lib_bool dll_runos_board_display_second(dll_runos_board_control *control)
{
    dll_runos_board_list list;
    const lib_u32 address = control->next_descriptor;
    const lib_u32 packets = control->next_packets;
    if (packets < 2 || packets > DLL_RUNOS_BOARD_DMA_BYTES / sizeof(list) ||
        address > LIB_UINT32_MAX - (packets * sizeof(list) - 1u) ||
        dll_runos_board_pci_transfer(control->bus, &control->display->pci, address,
            &list, sizeof(list), X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK ||
        list.version != DLL_RUNOS_BOARD_PROTOCOL || list.size != sizeof(list) ||
        list.operation != DLL_RUNOS_BOARD_DRAW_LIST || dll_runos_board_list_length(&list, 0) == 1)
        return LIB_FALSE;
    control->descriptor = address;
    control->packets = packets;
    return dll_runos_board_list_start(control, &list);
}

static lib_bool dll_runos_board_transfer_pixels(dll_runos_board_control *control, lib_u32 index)
{
    dll_runos_board_display *display = control->display;
    dll_runos_board_packet packet;
    if (dll_runos_board_pci_transfer(control->bus, &display->pci, control->descriptor,
            &packet, sizeof(packet), X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (packet.version != DLL_RUNOS_BOARD_PROTOCOL || packet.size != sizeof(packet)) return LIB_FALSE;
    if (packet.operation == DLL_RUNOS_BOARD_DRAW_LIST)
        return !index && dll_runos_board_list_start(control, &packet);
    if (packet.operation == DLL_RUNOS_BOARD_DRAW || packet.operation == DLL_RUNOS_BOARD_STRETCH ||
        packet.operation == DLL_RUNOS_BOARD_STRETCH_XRGB || packet.operation == DLL_RUNOS_BOARD_RENDER_CLEAR ||
        packet.operation == DLL_RUNOS_BOARD_LINEAR || packet.operation == DLL_RUNOS_BOARD_LINEAR_XRGB)
        return !index && dll_runos_board_render_packet(control, &packet);
    if (!packet.bytes || packet.offset >= display->chip.bytes ||
        packet.bytes > display->chip.bytes - packet.offset) return LIB_FALSE;

    lib_u8 *surface = (lib_u8 *)display->chip.pixels + packet.offset;
    switch (packet.operation) {
    case DLL_RUNOS_BOARD_BLIT:
    case DLL_RUNOS_BOARD_CLEAR_DEPTH:
    case DLL_RUNOS_BOARD_CLEAR_STENCIL:
    case DLL_RUNOS_BOARD_CLEAR_D16:
    case DLL_RUNOS_BOARD_COLOR:
        if (!dll_runos_board_present(&display->chip, &packet)) return LIB_FALSE;
        break;
    case DLL_RUNOS_BOARD_FILL:
        if ((packet.offset | packet.bytes) & 3u) return LIB_FALSE;
        for (lib_u32 i = 0; i < packet.bytes; i += 4)
            lib_memory_copy(surface + i, &packet.source, sizeof(packet.source));
        break;
    case DLL_RUNOS_BOARD_UPLOAD:
    case DLL_RUNOS_BOARD_READBACK:
        if (dll_runos_board_pci_transfer(control->bus, &display->pci, packet.source,
                surface, packet.bytes, packet.operation == DLL_RUNOS_BOARD_UPLOAD
                    ? X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ
                    : X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) return LIB_FALSE;
        break;
    default:
        return LIB_FALSE;
    }
    return LIB_TRUE;
}

void dll_runos_board_display_service(dll_runos_board_display *display)
{
    dll_runos_board_control *control = &display->control;
    /* One contiguous kernel buffer per submission. An empty buffer
     * orders a fence after earlier transfers without fetching guest RAM. */
    if (control->offered) {
        if (dll_runos_board_display_follow(control)) dll_runos_board_display_accept(control);
        else dll_runos_board_display_finish(display, LIB_FALSE);
        return;
    }
    const lib_u32 count = control->packets;
    const lib_u32 stride = sizeof(dll_runos_board_packet);
    lib_bool done = count <= DLL_RUNOS_BOARD_DMA_BYTES / stride &&
        (!count || control->descriptor <= LIB_UINT32_MAX - (count * stride - 1u));
    for (lib_u32 i = 0; done && i < count; ++i) {
        done = dll_runos_board_transfer_pixels(control, i);
        if (control->render.bytes) {
            if (control->offered) dll_runos_board_display_accept(control);
            return;
        }
        control->descriptor += stride;
    }
    dll_runos_board_display_finish(display, done);
}

void dll_runos_board_display_finish(dll_runos_board_display *display, lib_bool done)
{
    dll_runos_board_control *control = &display->control;
    /* Both synchronous transfers and collected GPU results reach here,
     * including partial failures. An empty fence never writes pixels. */
    if (control->packets || control->render.bytes) control->sampled = LIB_FALSE;
    control->render.bytes = 0;
    if (done && control->accepted < control->offered) return;
    control->offered = control->accepted = 0;
    control->queued = LIB_FALSE;
    if (done) ++control->completed;
    else {
        control->posted = LIB_FALSE;
        control->prepared.bytes = 0;
    }
    control->pending |= done ? DLL_RUNOS_BOARD_COMPLETE : DLL_RUNOS_BOARD_FAULT;
    dll_runos_board_display_interrupt(display);
}

lib_status dll_runos_board_control_install(dll_runos_board_pci_bus *bus, dll_runos_board_display *display)
{
    dll_runos_board_control *control = &display->control;
    control->bus = bus;
    control->display = display;
    display->pci.bars[3] = (dll_runos_board_pci_bar){
        .bytes = 4096u, .owner = control, .decode_changed = dll_runos_board_control_decode
    };
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = DLL_RUNOS_BOARD_HIGH_PCI_FIRST, .bytes = 4096u,
        .callbacks = {dll_runos_board_control_read, dll_runos_board_control_write, dll_runos_board_control_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(bus->core,
        &route, 1u, LIB_NULL, LIB_NULL, control);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_set_memory_device_range(bus->core, control, 0, 0);
}
