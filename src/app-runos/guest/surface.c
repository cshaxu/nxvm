#include <ddk/wdm.h>
#include "surface.h"

PVOID runvid_map_ram(PHYSICAL_ADDRESS address, ULONG bytes)
{
    return MmMapIoSpace(address, bytes, MmCached);
}

void runvid_unmap_ram(PVOID base, ULONG bytes)
{
    MmUnmapIoSpace(base, bytes);
}
