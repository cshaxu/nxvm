#include <ddk/wdm.h>
#include "surface.h"

PVOID runvbe_map_ram(PHYSICAL_ADDRESS address, ULONG bytes, BOOLEAN coherent)
{
    return MmMapIoSpace(address, bytes, coherent ? MmCached : MmNonCached);
}

void runvbe_unmap_ram(PVOID base, ULONG bytes)
{
    MmUnmapIoSpace(base, bytes);
}
