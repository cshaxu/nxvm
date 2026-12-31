#include <ntdef.h>
#include <ddk/miniport.h>
#include "surface.h"
#include "viewport.h"
#include <devioctl.h>
#include <ntddvdeo.h>
#include <ddk/video.h>
#include <winerror.h>

#include "../common/vbe.h"

enum { APP_RUNOS_ADDON_WINNT_LIMIT = 32 };

typedef struct app_runos_addon_winnt_adapter {
    PHYSICAL_ADDRESS pixels;
    PULONG hint;
    ULONG capacity;
    BOOLEAN coherent, text_ready;
    PVOID surface;
    ULONG views, preferred, current, count, standard;
    VIDEO_MODE_INFORMATION modes[APP_RUNOS_ADDON_WINNT_LIMIT + 2];
    USHORT numbers[APP_RUNOS_ADDON_WINNT_LIMIT + 2];
} app_runos_addon_winnt_adapter;

static VP_STATUS NTAPI app_runos_addon_winnt_find_adapter(PVOID context, PVOID unused, PWSTR args,
    PVIDEO_PORT_CONFIG_INFO config, PUCHAR again)
{
    app_runos_addon_winnt_adapter *card = context;
    VIDEO_ACCESS_RANGE ranges[6] = {0};
    ULONG slot = 0;
    *again = FALSE;
    VP_STATUS status = VideoPortGetAccessRanges(context, 0, NULL, 6, ranges,
        NULL, NULL, &slot);
    if (status != NO_ERROR) return status;
    for (ULONG i = 0; i < 6; ++i) {
        if (ranges[i].RangeInIoSpace || ranges[i].RangeLength <= card->capacity) continue;
        card->pixels = ranges[i].RangeStart;
        card->capacity = ranges[i].RangeLength;
    }
    if (!card->capacity || card->pixels.HighPart) return ERROR_DEV_NOT_EXIST;
    /* Only the coherent virtual RAM adapter permits cached kernel aliases. */
    ULONG id = 0;
    card->coherent = VideoPortGetBusData(context, PCIConfiguration, slot, &id, 0, 4) == 4 &&
        id == 0x00045255;
    if (card->coherent) {
        for (ULONG i = 0; i < 6; ++i) {
            if (!ranges[i].RangeInIoSpace || ranges[i].RangeLength != 16) continue;
            card->hint = VideoPortGetDeviceBase(context, ranges[i].RangeStart, 16, TRUE);
            break;
        }
    }
    config->VdmPhysicalVideoMemoryAddress.LowPart = 0xa0000;
    config->VdmPhysicalVideoMemoryLength = 0x20000;
    return NO_ERROR;
}

typedef struct app_runos_addon_winnt_transfer {
    VIDEO_PORT_INT10_INTERFACE bios;
    USHORT seg, off;
    UCHAR bytes[512];
} app_runos_addon_winnt_transfer;

static BOOLEAN app_runos_addon_winnt_query(app_runos_addon_winnt_transfer *t, ULONG function, ULONG bx, ULONG cx, ULONG size)
{
    INT10_BIOS_ARGUMENTS regs = {.Eax = function, .Ebx = bx, .Ecx = cx,
        .SegEs = t->seg, .Edi = t->off};
    PVOID ctx = t->bios.Context;
    return !t->bios.Int10CallBios(ctx, &regs) && (USHORT)regs.Eax == 0x004f &&
        !t->bios.Int10ReadMemory(ctx, t->seg, t->off, t->bytes, size);
}

static void app_runos_addon_winnt_define_mode(app_runos_addon_winnt_adapter *card, ULONG i, const app_runos_addon_common_mode *m)
{
    card->numbers[i] = m->number;
    card->modes[i] = (VIDEO_MODE_INFORMATION){
        sizeof(VIDEO_MODE_INFORMATION), i, m->width, m->height, m->pitch, 1, 32, 60, 320, 240,
        8, 8, 8, 0xff0000, 0xff00, 0xff,
        VIDEO_MODE_COLOR | VIDEO_MODE_GRAPHICS | VIDEO_MODE_LINEAR | VIDEO_MODE_NO_OFF_SCREEN,
        m->width, m->height, 0
    };
}

static BOOLEAN app_runos_addon_winnt_enumerate(app_runos_addon_winnt_adapter *card, app_runos_addon_winnt_transfer *t)
{
    PVOID ctx = t->bios.Context;
    UCHAR signature[] = {'V','B','E','2'};
    if (t->bios.Int10WriteMemory(ctx, t->seg, t->off, signature, 4) ||
        !app_runos_addon_winnt_query(t, 0x4f00, 0, 0, 512) || app_runos_addon_common_dword(t->bytes) != 0x41534556) return FALSE;
    USHORT version = app_runos_addon_common_word(t->bytes + 4);
    USHORT seg = app_runos_addon_common_word(t->bytes + 16), off = app_runos_addon_common_word(t->bytes + 14);
    ULONG capacity = (ULONG)app_runos_addon_common_word(t->bytes + 18) << 16;
    if (version < 0x200 || !capacity || capacity > card->capacity) return FALSE;
    /* A controller may embed the mode list inside its return buffer. */
    USHORT list[256];
    ULONG n = 0;
    for (; n < ARRAYSIZE(list); ++n) {
        if (off > 0xfffe || t->bios.Int10ReadMemory(ctx, seg, off, &list[n], 2)) return FALSE;
        if (list[n] == 0xffff) break;
        if (off == 0xfffe) return FALSE;
        off += 2;
    }
    if (n == ARRAYSIZE(list)) return FALSE;
    card->capacity = capacity;
    card->count = 0;
    for (ULONG i = 0; i < n && card->count < APP_RUNOS_ADDON_WINNT_LIMIT; ++i) {
        app_runos_addon_common_mode m;
        if (app_runos_addon_winnt_query(t, 0x4f01, 0, list[i], 256) &&
            app_runos_addon_common_describe(&m, list[i], t->bytes, version, capacity) &&
            m.base == card->pixels.LowPart) app_runos_addon_winnt_define_mode(card, card->count++, &m);
    }
    return card->count != 0;
}

static void app_runos_addon_winnt_preference(app_runos_addon_winnt_adapter *card, app_runos_addon_winnt_transfer *t, ULONG x, ULONG y)
{
    if (t && app_runos_addon_winnt_query(t, 0x4f15, 1, 0, 128) && t->bytes[0] == 0 && t->bytes[1] == 255) {
        UCHAR sum = 0;
        for (ULONG i = 0; i < 128; ++i) sum += t->bytes[i];
        const UCHAR *timing = t->bytes + 54;
        if (!sum && app_runos_addon_common_word(timing)) {
            x = timing[2] | ((timing[4] & 240) << 4);
            y = timing[5] | ((timing[7] & 240) << 4);
        }
    }
    for (ULONG i = 0; i < card->count; ++i)
        if (card->modes[i].VisScreenWidth == x && card->modes[i].VisScreenHeight == y)
            card->preferred = i;
    card->current = card->preferred;
    x = card->modes[card->current].VisScreenWidth;
    y = card->modes[card->current].VisScreenHeight;
    VideoPortSetRegistryParameters(card, L"DefaultSettings.XResolution", &x, sizeof(x));
    VideoPortSetRegistryParameters(card, L"DefaultSettings.YResolution", &y, sizeof(y));
}

/* Windows 2000 SP2 lacks the buffered INT10 interface. Only our
 * firmware defines this register query. Set mode still uses VBE 4F02. */
static BOOLEAN app_runos_addon_winnt_register_modes(app_runos_addon_winnt_adapter *card)
{
    /* Register-only VBE has no TotalMemory field. All RunOS modes
     * fit the guaranteed 16 MiB prefix, even with a padded PCI BAR. */
    if (card->capacity > 16u * 1024u * 1024u) card->capacity = 16u * 1024u * 1024u;
    ULONG timing = 0;
    for (ULONG i = 0; i < APP_RUNOS_ADDON_WINNT_LIMIT; ++i) {
        VIDEO_X86_BIOS_ARGUMENTS regs = {.Eax = 0x4ff0, .Ebx = 0x5256, .Ecx = i};
        if (VideoPortInt10(card, &regs) || (USHORT)regs.Eax != 0x4f) break;
        if ((USHORT)regs.Esi != 0x5642 || regs.Edx != card->pixels.LowPart) return FALSE;
        if ((regs.Ecx >> 24) != 32) continue;
        USHORT x = regs.Ecx & 4095, y = (regs.Ecx >> 12) & 4095;
        if (!x || !y || (ULONG)x * y * 4 > card->capacity) return FALSE;
        app_runos_addon_common_mode mode = {(USHORT)regs.Ebx, x, y, (USHORT)(x * 4), regs.Edx};
        app_runos_addon_winnt_define_mode(card, card->count++, &mode);
        timing = regs.Edi;
    }
    if (!card->count) return FALSE;
    app_runos_addon_winnt_preference(card, NULL, timing & 65535, timing >> 16);
    return TRUE;
}

static BOOLEAN app_runos_addon_winnt_discover(PVOID context)
{
    app_runos_addon_winnt_adapter *card = context;
    app_runos_addon_winnt_transfer t = {0};
    t.bios.Size = sizeof(t.bios);
    t.bios.Version = VIDEO_PORT_INT10_INTERFACE_VERSION_1;
    if (VideoPortQueryServices(context, VideoPortServicesInt10, (PINTERFACE)&t.bios))
        return card->coherent && app_runos_addon_winnt_register_modes(card);
    ULONG bytes = sizeof(t.bytes);
    BOOLEAN ok = FALSE;
    if (!t.bios.Int10AllocateBuffer(t.bios.Context, &t.seg, &t.off, &bytes)) {
        ok = bytes >= sizeof(t.bytes) && app_runos_addon_winnt_enumerate(card, &t);
        if (ok) app_runos_addon_winnt_preference(card, &t, 1024, 768);
        t.bios.Int10FreeBuffer(t.bios.Context, t.seg, t.off);
    }
    if (t.bios.InterfaceDereference) t.bios.InterfaceDereference(t.bios.Context);
    return ok;
}

/* Drop the level in the ISR. Read the latest coalesced value at
 * DISPATCH_LEVEL before handing registry work to a passive worker. */
static VOID NTAPI app_runos_addon_winnt_viewport_dpc(PVOID context, PVOID unused)
{
    app_runos_addon_winnt_adapter *card = context;
    const ULONG hint = VideoPortReadPortUlong(card->hint + 3);
    app_runos_addon_winnt_notify((hint & 0x80000000u) ? hint & 0x3fffffffu : 0);
}

static BOOLEAN NTAPI app_runos_addon_winnt_interrupt(PVOID context)
{
    app_runos_addon_winnt_adapter *card = context;
    if (!card->hint || !(VideoPortReadPortUlong(card->hint + 3) & 0x40000000u)) return FALSE;
    VideoPortWritePortUlong(card->hint + 3, 2);
    VideoPortQueueDpc(card, app_runos_addon_winnt_viewport_dpc, NULL);
    return TRUE;
}

static BOOLEAN NTAPI app_runos_addon_winnt_initialize(PVOID context)
{
    app_runos_addon_winnt_adapter *card = context;
    if (!app_runos_addon_winnt_discover(context)) return FALSE;
    card->standard = card->count;
    if (card->hint) VideoPortWritePortUlong(card->hint + 3, 1);
    return TRUE;
}

static BOOLEAN NTAPI app_runos_addon_winnt_reset(PVOID context, ULONG cols, ULONG rows)
{
    return FALSE;
}

/* RunOS scanout overlays an independent VGA. After the first BIOS
 * reset, dropping a linear mode reveals the same text plane. Recheck
 * the BIOS mode in case a legacy client has taken over in between. */
static VP_STATUS app_runos_addon_winnt_reset_display(app_runos_addon_winnt_adapter *card)
{
    if (card->hint && card->text_ready && VideoPortReadPortUlong(card->hint)) {
        VIDEO_X86_BIOS_ARGUMENTS app_runos_addon_winnt_query = {.Eax = 0x0f00};
        if (!VideoPortInt10(card, &app_runos_addon_winnt_query) && (USHORT)app_runos_addon_winnt_query.Eax == 0x5003) {
            VideoPortWritePortUlong(card->hint, 0);
            return NO_ERROR;
        }
    }
    VIDEO_X86_BIOS_ARGUMENTS text = {.Eax = 3};
    card->text_ready = !VideoPortInt10(card, &text);
    return card->text_ready ? NO_ERROR : ERROR_INVALID_FUNCTION;
}

static VP_STATUS app_runos_addon_winnt_map_pixels(app_runos_addon_winnt_adapter *card, PVIDEO_REQUEST_PACKET request)
{
    VIDEO_MODE_INFORMATION *modes = card->modes;
    VIDEO_MEMORY_INFORMATION info = {0};
    if (request->InputBufferLength < sizeof(VIDEO_MEMORY) ||
        request->OutputBufferLength < sizeof(info)) return ERROR_INSUFFICIENT_BUFFER;

    info.VideoRamBase = ((PVIDEO_MEMORY)request->InputBuffer)->RequestedVirtualAddress;
    info.VideoRamLength = card->capacity;
    /* Only the RunOS identity bus advertises coherent BAR0. Keep every
     * alias of this range at one cache type, even across a mode reset. */

    if (info.VideoRamBase) return ERROR_INVALID_PARAMETER;
    if (!card->views) {
        card->surface = app_runos_addon_winnt_map_ram(card->pixels, info.VideoRamLength, card->coherent);
        if (!card->surface) return ERROR_NOT_ENOUGH_MEMORY;
    }
    ++card->views;
    info.VideoRamBase = card->surface;
    info.FrameBufferBase = info.VideoRamBase;
    info.FrameBufferLength = modes[card->current].ScreenStride * modes[card->current].VisScreenHeight;
    *(PVIDEO_MEMORY_INFORMATION)request->OutputBuffer = info;
    request->StatusBlock->Information = sizeof(info);
    return NO_ERROR;
}

/* Refresh only at the start of a mode query. Keep the active index
 * intact until Framebuf has finished switching to the new surface. */
static void app_runos_addon_winnt_offer_viewport(app_runos_addon_winnt_adapter *card)
{
    if (!card->hint) return;
    ULONG hint = VideoPortReadPortUlong(card->hint + 3);
    if (!(hint & 0x80000000u)) return;
    ULONG size = app_runos_addon_common_size(hint & 0x3fffffffu);
    USHORT x = (USHORT)size, y = size >> 16;
    for (ULONG i = 0; i < card->count; ++i)
        if (card->modes[i].VisScreenWidth == x && card->modes[i].VisScreenHeight == y)
            return;
    ULONG slot = card->standard + (card->current == card->standard);
    app_runos_addon_common_mode custom = {0, x, y, (USHORT)(x * 4), card->pixels.LowPart};
    app_runos_addon_winnt_define_mode(card, slot, &custom);
    if (slot == card->count) ++card->count;
}

static VP_STATUS app_runos_addon_winnt_dispatch(app_runos_addon_winnt_adapter *card, PVIDEO_REQUEST_PACKET request)
{
    VIDEO_MODE_INFORMATION *modes = card->modes;
    if (request->IoControlCode == IOCTL_VIDEO_QUERY_NUM_AVAIL_MODES) app_runos_addon_winnt_offer_viewport(card);
    VIDEO_NUM_MODES count = {card->count, sizeof(modes[0])};
    switch (request->IoControlCode) {
    case IOCTL_VIDEO_QUERY_NUM_AVAIL_MODES:
        if (request->OutputBufferLength < sizeof(count)) return ERROR_INSUFFICIENT_BUFFER;
        *(PVIDEO_NUM_MODES)request->OutputBuffer = count;
        request->StatusBlock->Information = sizeof(count);
        return NO_ERROR;
    case IOCTL_VIDEO_QUERY_AVAIL_MODES: {
        if (request->OutputBufferLength < (card->count * sizeof(modes[0]))) return ERROR_INSUFFICIENT_BUFFER;
        /* Framebuf can select the first mode when no saved mode matches.
         * Keep each hardware index stable across enumeration order changes. */
        PVIDEO_MODE_INFORMATION list = request->OutputBuffer;
        *list++ = modes[card->preferred];
        for (ULONG i = 0; i < card->count; ++i)
            if (i != card->preferred) *list++ = modes[i];
        request->StatusBlock->Information = (card->count * sizeof(modes[0]));
        return NO_ERROR;
    }
    case IOCTL_VIDEO_QUERY_CURRENT_MODE:
        if (request->OutputBufferLength < sizeof(modes[0])) return ERROR_INSUFFICIENT_BUFFER;
        *(PVIDEO_MODE_INFORMATION)request->OutputBuffer = modes[card->current];
        request->StatusBlock->Information = sizeof(modes[0]);
        return NO_ERROR;
    case IOCTL_VIDEO_SET_CURRENT_MODE: {
        if (request->InputBufferLength < sizeof(VIDEO_MODE)) return ERROR_INSUFFICIENT_BUFFER;
        ULONG flags = ((PVIDEO_MODE)request->InputBuffer)->RequestedMode;
        ULONG index = flags & ~(VIDEO_MODE_MAP_MEM_LINEAR | VIDEO_MODE_NO_ZERO_MEMORY);
        if (index >= card->count) return ERROR_INVALID_PARAMETER;
        if (index >= card->standard) {
            ULONG mode = modes[index].VisScreenWidth | (modes[index].VisScreenHeight << 12) | (32u << 24);
            VideoPortWritePortUlong(card->hint, mode | ((flags & VIDEO_MODE_NO_ZERO_MEMORY) ? 0 : 0x80000000u));
            if (VideoPortReadPortUlong(card->hint) != mode) return ERROR_INVALID_FUNCTION;
            card->current = index;
            return NO_ERROR;
        }
        VIDEO_X86_BIOS_ARGUMENTS regs = {0};
        regs.Eax = 0x4f02;
        regs.Ebx = card->numbers[index] | 0x4000;
        if (flags & VIDEO_MODE_NO_ZERO_MEMORY) regs.Ebx |= 0x8000;
        if (VideoPortInt10(card, &regs) || (USHORT)regs.Eax != 0x004f)
            return ERROR_INVALID_FUNCTION;
        card->current = index;
        return NO_ERROR;
    }
    case IOCTL_VIDEO_MAP_VIDEO_MEMORY:
        return app_runos_addon_winnt_map_pixels(card, request);
    case IOCTL_VIDEO_UNMAP_VIDEO_MEMORY:
        if (request->InputBufferLength < sizeof(VIDEO_MEMORY)) return ERROR_INSUFFICIENT_BUFFER;
        PVOID base = ((PVIDEO_MEMORY)request->InputBuffer)->RequestedVirtualAddress;
        if (!card->views || base != card->surface) return ERROR_INVALID_PARAMETER;
        if (!--card->views) {
            app_runos_addon_winnt_unmap_ram(base, card->capacity);
            card->surface = NULL;
        }
        return NO_ERROR;
    case IOCTL_VIDEO_RESET_DEVICE:
        return app_runos_addon_winnt_reset_display(card);
    default:
        return ERROR_INVALID_FUNCTION;
    }
}

static BOOLEAN NTAPI app_runos_addon_winnt_start_io(PVOID context, PVIDEO_REQUEST_PACKET request)
{
    request->StatusBlock->Information = 0;
    request->StatusBlock->Status = app_runos_addon_winnt_dispatch(context, request);
    return TRUE;
}

static VP_STATUS NTAPI app_runos_addon_winnt_power(PVOID context, ULONG id, PVIDEO_POWER_MANAGEMENT state)
{
    return state->PowerState == VideoPowerOn ? NO_ERROR : ERROR_INVALID_FUNCTION;
}

static VP_STATUS NTAPI app_runos_addon_winnt_child(PVOID context, PVIDEO_CHILD_ENUM_INFO info,
    PVIDEO_CHILD_TYPE type, PUCHAR data, PULONG id, PULONG unused)
{
    /* One fixed monitor without DDC. No EDID bytes to return. */
    if (info->ChildIndex != 1u) return VIDEO_ENUM_NO_MORE_DEVICES;
    *type = Monitor;
    *id = 1u;
    return VIDEO_ENUM_MORE_DEVICES;
}

ULONG NTAPI DriverEntry(PVOID first, PVOID second)
{
    VIDEO_HW_INITIALIZATION_DATA hw = {0};
    hw.HwInitDataSize = SIZE_OF_W2K_VIDEO_HW_INITIALIZATION_DATA;
    hw.AdapterInterfaceType = PCIBus;
    hw.HwDeviceExtensionSize = sizeof(app_runos_addon_winnt_adapter);
    hw.HwFindAdapter = app_runos_addon_winnt_find_adapter;
    hw.HwInitialize = app_runos_addon_winnt_initialize;
    app_runos_addon_winnt_attach(first);
    hw.HwInterrupt = app_runos_addon_winnt_interrupt;
    hw.HwStartIO = app_runos_addon_winnt_start_io;
    hw.HwResetHw = app_runos_addon_winnt_reset;
    hw.HwGetPowerState = app_runos_addon_winnt_power;
    hw.HwSetPowerState = app_runos_addon_winnt_power;
    hw.HwGetVideoChildDescriptor = app_runos_addon_winnt_child;
    return VideoPortInitialize(first, second, &hw, NULL);
}
