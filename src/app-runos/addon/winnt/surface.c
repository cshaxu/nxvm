#include <ddk/wdm.h>
#include "surface.h"

PVOID runvid_map_ram(PHYSICAL_ADDRESS address, ULONG bytes, BOOLEAN coherent)
{
    return MmMapIoSpace(address, bytes, coherent ? MmCached : MmNonCached);
}

void runvid_unmap_ram(PVOID base, ULONG bytes)
{
    MmUnmapIoSpace(base, bytes);
}
