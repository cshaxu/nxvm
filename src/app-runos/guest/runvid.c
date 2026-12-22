#include <ntdef.h>
#include <ddk/miniport.h>
#include "surface.h"
#include <devioctl.h>
#include <ntddvdeo.h>
#include <ddk/video.h>
#include <winerror.h>

typedef struct adapter {
    PHYSICAL_ADDRESS pixels;
    PULONG control;
    PVOID surface;
    ULONG views;
} adapter;

static const VIDEO_MODE_INFORMATION mode = {
    sizeof(VIDEO_MODE_INFORMATION), 0, 1280, 1024, 5120, 1, 32, 60, 320, 240,
    8, 8, 8, 0xff0000, 0xff00, 0xff,
    VIDEO_MODE_COLOR | VIDEO_MODE_GRAPHICS | VIDEO_MODE_LINEAR | VIDEO_MODE_NO_OFF_SCREEN,
    1280, 1024, 0
};

static VP_STATUS NTAPI find_adapter(PVOID context, PVOID unused, PWSTR args,
    PVIDEO_PORT_CONFIG_INFO config, PUCHAR again)
{
    adapter *card = context;
    VIDEO_ACCESS_RANGE ranges[3] = {0};
    USHORT vendor = 0x1002, device = 0x4749;
    ULONG slot = 0;
    *again = FALSE;
    VP_STATUS status = VideoPortGetAccessRanges(context, 0, NULL, 3, ranges,
        &vendor, &device, &slot);
    if (status != NO_ERROR) return status;

    VIDEO_ACCESS_RANGE *ram = NULL, *regs = NULL;
    for (ULONG i = 0; i < 3; ++i) {
        if (ranges[i].RangeInIoSpace) continue;
        if (ranges[i].RangeLength == 16777216) ram = ranges + i;
        if (ranges[i].RangeLength == 4096) regs = ranges + i;
    }
    if (!ram || !regs) return ERROR_DEV_NOT_EXIST;

    card->control = VideoPortGetDeviceBase(context, regs->RangeStart, 4096, 0);
    if (!card->control) return ERROR_NOT_ENOUGH_MEMORY;
    /* The PCI identity alone must never authorize mode writes. */
    if (VideoPortReadRegisterUlong(card->control + 0xffc / 4) != 0x32534f52) {
        VideoPortFreeDeviceBase(context, card->control);
        return ERROR_DEV_NOT_EXIST;
    }
    card->pixels = ram->RangeStart;
    return NO_ERROR;
}

static BOOLEAN NTAPI initialize(PVOID context)
{
    return TRUE;
}

static BOOLEAN NTAPI reset(PVOID context, ULONG cols, ULONG rows)
{
    adapter *card = context;
    VideoPortWriteRegisterUlong(card->control + 0x41c / 4, 0);
    return FALSE;
}

static VP_STATUS map_pixels(adapter *card, PVIDEO_REQUEST_PACKET request)
{
    VIDEO_MEMORY_INFORMATION info = {0};
    if (request->InputBufferLength < sizeof(VIDEO_MEMORY) ||
        request->OutputBufferLength < sizeof(info)) return ERROR_INSUFFICIENT_BUFFER;

    info.VideoRamBase = ((PVIDEO_MEMORY)request->InputBuffer)->RequestedVirtualAddress;
    info.VideoRamLength = mode.ScreenStride * mode.VisScreenHeight;
    /* Only the RunOS identity bus advertises coherent BAR0. Keep every
     * alias of this range at one cache type, even across a mode reset. */

    if (info.VideoRamBase) return ERROR_INVALID_PARAMETER;
    if (!card->views) {
        card->surface = runvid_map_ram(card->pixels, info.VideoRamLength);
        if (!card->surface) return ERROR_NOT_ENOUGH_MEMORY;
    }
    ++card->views;
    info.VideoRamBase = card->surface;
    info.FrameBufferBase = info.VideoRamBase;
    info.FrameBufferLength = mode.ScreenStride * mode.VisScreenHeight;
    *(PVIDEO_MEMORY_INFORMATION)request->OutputBuffer = info;
    request->StatusBlock->Information = sizeof(info);
    return NO_ERROR;
}

static VP_STATUS dispatch(adapter *card, PVIDEO_REQUEST_PACKET request)
{
    VIDEO_NUM_MODES count = {1, sizeof(mode)};
    switch (request->IoControlCode) {
    case IOCTL_VIDEO_QUERY_NUM_AVAIL_MODES:
        if (request->OutputBufferLength < sizeof(count)) return ERROR_INSUFFICIENT_BUFFER;
        *(PVIDEO_NUM_MODES)request->OutputBuffer = count;
        request->StatusBlock->Information = sizeof(count);
        return NO_ERROR;
    case IOCTL_VIDEO_QUERY_AVAIL_MODES:
    case IOCTL_VIDEO_QUERY_CURRENT_MODE:
        if (request->OutputBufferLength < sizeof(mode)) return ERROR_INSUFFICIENT_BUFFER;
        *(PVIDEO_MODE_INFORMATION)request->OutputBuffer = mode;
        request->StatusBlock->Information = sizeof(mode);
        return NO_ERROR;
    case IOCTL_VIDEO_SET_CURRENT_MODE:
        if (request->InputBufferLength < sizeof(VIDEO_MODE)) return ERROR_INSUFFICIENT_BUFFER;
        if (((PVIDEO_MODE)request->InputBuffer)->RequestedMode &
            ~(VIDEO_MODE_MAP_MEM_LINEAR | VIDEO_MODE_NO_ZERO_MEMORY)) return ERROR_INVALID_PARAMETER;
        /* VESA 1280x1024 at 60 Hz. Publish the enabled CRTC last. */
        VideoPortWriteRegisterUlong(card->control + 0x400 / 4, (159u << 16) | 210u);
        VideoPortWriteRegisterUlong(card->control + 0x408 / 4, (1023u << 16) | 1065u);
        VideoPortWriteRegisterUlong(card->control + 0x414 / 4, 160u << 22);
        VideoPortWriteRegisterUlong(card->control + 0x41c / 4, 0x03000600);

        return NO_ERROR;
    case IOCTL_VIDEO_MAP_VIDEO_MEMORY:
        return map_pixels(card, request);
    case IOCTL_VIDEO_UNMAP_VIDEO_MEMORY:
        if (request->InputBufferLength < sizeof(VIDEO_MEMORY)) return ERROR_INSUFFICIENT_BUFFER;
        PVOID base = ((PVIDEO_MEMORY)request->InputBuffer)->RequestedVirtualAddress;
        if (!card->views || base != card->surface) return ERROR_INVALID_PARAMETER;
        if (!--card->views) {
            runvid_unmap_ram(base, mode.ScreenStride * mode.VisScreenHeight);
            card->surface = NULL;
        }
        return NO_ERROR;
    case IOCTL_VIDEO_RESET_DEVICE:
        reset(card, 0, 0);
        return NO_ERROR;
    default:
        return ERROR_INVALID_FUNCTION;
    }
}

static BOOLEAN NTAPI start_io(PVOID context, PVIDEO_REQUEST_PACKET request)
{
    request->StatusBlock->Information = 0;
    request->StatusBlock->Status = dispatch(context, request);
    return TRUE;
}

static VP_STATUS NTAPI power(PVOID context, ULONG id, PVIDEO_POWER_MANAGEMENT state)
{
    return state->PowerState == VideoPowerOn ? NO_ERROR : ERROR_INVALID_FUNCTION;
}

static VP_STATUS NTAPI child(PVOID context, PVIDEO_CHILD_ENUM_INFO info,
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
    hw.HwDeviceExtensionSize = sizeof(adapter);
    hw.HwFindAdapter = find_adapter;
    hw.HwInitialize = initialize;
    hw.HwStartIO = start_io;
    hw.HwResetHw = reset;
    hw.HwGetPowerState = power;
    hw.HwSetPowerState = power;
    hw.HwGetVideoChildDescriptor = child;
    return VideoPortInitialize(first, second, &hw, NULL);
}
