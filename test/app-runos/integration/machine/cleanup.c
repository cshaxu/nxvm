#include "lib/types/file_interface.h"
#include "lib/types/types_interface.h"
#include <stdlib.h>
#include <winhvplatform.h>
#include <winerror.h>

HRESULT WINAPI __real_WHvCreateVirtualProcessor(WHV_PARTITION_HANDLE, UINT32, UINT32);
HRESULT WINAPI __real_WHvDeletePartition(WHV_PARTITION_HANDLE);

static lib_bool inject(const char *name)
{
    const char *fault = getenv("RUNOS_FAULT");
    return fault != LIB_NULL && lib_text_compare(fault, name) == 0;
}

HRESULT WINAPI __wrap_WHvCreateVirtualProcessor(WHV_PARTITION_HANDLE partition,
    UINT32 index, UINT32 flags)
{
    if (inject("create")) {
        lib_c_printf("cleanup: create failed\n");
        return E_FAIL;
    }
    return __real_WHvCreateVirtualProcessor(partition, index, flags);
}

HRESULT WINAPI __wrap_WHvDeletePartition(WHV_PARTITION_HANDLE partition)
{
    /* Reset between ROM passes releases the first partition. */
    static lib_u32 deletions;
    ++deletions;
    if (deletions >= 2u && (inject("always") || (deletions == 2u && inject("once")))) {
        lib_c_printf("cleanup: retained\n");
        return E_FAIL;
    }
    const HRESULT result = __real_WHvDeletePartition(partition);
    if (SUCCEEDED(result)) lib_c_printf("cleanup: released\n");
    return result;
}
