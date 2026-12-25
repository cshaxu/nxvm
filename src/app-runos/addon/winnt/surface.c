#include <ddk/wdm.h>
#include "surface.h"

PVOID app_runos_addon_winnt_map_ram(PHYSICAL_ADDRESS address, ULONG bytes, BOOLEAN coherent)
{
    return MmMapIoSpace(address, bytes, coherent ? MmCached : MmNonCached);
}

void app_runos_addon_winnt_unmap_ram(PVOID base, ULONG bytes)
{
    MmUnmapIoSpace(base, bytes);
}
