#include "exe-nxvm/nxvm_storage_interface.h"
#include "lib/types/memory_interface.h"

void exe_nxvm_storage_release(void *bytes)
{
    lib_release(bytes);
}
