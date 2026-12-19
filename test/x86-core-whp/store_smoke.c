#include "lib/types/test_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include "x86-core-whp/store.h"
#include <winerror.h>

/* The first MOV has retired. Only the host calls are substituted. */
static WHV_REGISTER_VALUE registers[18];
static lib_u32 transfers, address;
static lib_bool denied, reload;

HRESULT WINAPI __wrap_WHvGetVirtualProcessorRegisters(WHV_PARTITION_HANDLE partition,
    UINT32 vp, const WHV_REGISTER_NAME *names, UINT32 count, WHV_REGISTER_VALUE *out)
{
    (void)partition;
    lib_test_assert(!vp && count == 18u && names[8] == WHvX64RegisterRip);
    lib_memory_copy(out, registers, sizeof(registers));
    return S_OK;
}

HRESULT WINAPI __wrap_WHvSetVirtualProcessorRegisters(WHV_PARTITION_HANDLE partition,
    UINT32 vp, const WHV_REGISTER_NAME *names, UINT32 count, const WHV_REGISTER_VALUE *in)
{
    (void)partition;
    lib_test_assert(!vp && count == 10u && names[9] == WHvX64RegisterRflags);
    lib_memory_copy(registers, in, count * sizeof(*in));
    return S_OK;
}

HRESULT WINAPI __wrap_WHvTranslateGva(WHV_PARTITION_HANDLE partition, UINT32 vp,
    WHV_GUEST_VIRTUAL_ADDRESS va, WHV_TRANSLATE_GVA_FLAGS flags,
    WHV_TRANSLATE_GVA_RESULT *result, WHV_GUEST_PHYSICAL_ADDRESS *physical)
{
    (void)partition;
    (void)vp;
    if (denied && flags == WHvTranslateGvaFlagValidateWrite) return E_FAIL;
    result->ResultCode = WHvTranslateGvaResultSuccess;
    *physical = va;
    return S_OK;
}

static lib_status memory(void *owner, lib_u32 gpa, lib_u8 bytes, lib_bool write, lib_u8 *data)
{
    (void)owner;
    if (reload) {
        lib_test_assert(write && bytes == 1u && gpa == ++address);
        lib_test_assert(*data == 91u + transfers);
        ++transfers;
        return LIB_STATUS_OK;
    }
    lib_test_assert(bytes == 1u && write == (transfers % 2u));
    if (!write) address += 80u;
    lib_test_assert(gpa == address);
    if (write) lib_test_assert(*data == 0x24u);
    else *data = 0xa5u;
    ++transfers;
    return LIB_STATUS_OK;
}

static lib_bool next(whp_store *store, x86_core_memory_map *map)
{
    const x86_core_devices bus = {.memory = memory};
    lib_bool hit = LIB_FALSE;
    lib_test_assert(whp_store_next(store, LIB_NULL, map, &bus, LIB_NULL, &hit) == LIB_STATUS_OK);
    return hit;
}

static void seed(whp_store *store)
{
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonMemoryAccess;
    event.VpContext.Cs.Attributes = 0xc09bu;
    event.VpContext.Cs.Limit = LIB_UINT32_MAX;
    event.VpContext.Rip = 0x107u;
    event.MemoryAccess.AccessInfo.AccessType = WHvMemoryAccessWrite;
    event.MemoryAccess.AccessInfo.GpaUnmapped = 1u;
    event.MemoryAccess.Gpa = address = 0xa0000u;
    event.MemoryAccess.InstructionByteCount = 2u;
    event.MemoryAccess.InstructionBytes[0] = 0x88u;
    event.MemoryAccess.InstructionBytes[1] = 0x19u;
    transfers = 0u;
    registers[0].Reg64 = 32u;
    registers[1].Reg64 = address;
    registers[2].Reg64 = 0x3cu;
    registers[5].Reg64 = 0x4000u;
    registers[8].Reg64 = 0x109u;
    registers[9].Reg64 = 0x203u;
    registers[10].Segment.Selector = 16u;
    registers[10].Segment.Attributes = 0xc093u;
    registers[10].Segment.Limit = LIB_UINT32_MAX;
    registers[11] = registers[10];
    registers[15].Reg64 = 0x80010011u;
    registers[16].Reg64 = 0x2000u;
    whp_store_observe(store, &event);
    lib_test_assert(store->remaining);
}

int main(void)
{
    static const lib_u8 code[] = {
        0x8b,0x4d,0x10,0x8a,0x19,0x23,0xda,0x88,0x19,0x83,0xc1,0x50,
        0x48,0x89,0x4d,0x10,0x75,0xee
    };
    x86_core_memory_map *map = x86_core_memory_map_create(65536u,
        (x86_core_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, LIB_NULL, LIB_NULL);
    lib_test_assert(map);
    x86_core_machine_memory_freeze_mappings(map);
    lib_u32 *ram = lib_uptr_to_pointer(x86_core_memory_map_storage(map).backing);
    ram[0x2000u / 4u] = 0x3023u;
    ram[0x3000u / 4u] = 0x23u;
    ram[0x3000u / 4u + 4u] = 0x4063u;
    lib_u32 *pte = &ram[0x3000u / 4u + 0xa0u];
    *pte = 0xa0063u;
    lib_memory_copy(ram + 64u, code, sizeof(code));
    whp_store store = {0};
    seed(&store);
    for (lib_u32 i = 0; i < 19u; ++i) {
        lib_test_assert(next(&store, map) && transfers == i + 1u);
        lib_test_assert(registers[8].Reg64 == (i % 2u ? 0x109u : 0x105u));
        lib_test_assert(ram[0x4010u / 4u] == address);
    }
    /* At an arbitration cut after the read, the VP can execute AND. */
    lib_test_assert(registers[0].Reg64 == 22u && registers[1].Reg64 == 0xa0320u);
    lib_test_assert(registers[3].Reg8 == 0xa5u && registers[9].Reg64 == 0x202u);
    lib_test_assert(next(&store, map) && registers[9].Reg64 == 0x206u);
    lib_test_assert(registers[3].Reg64 == 0x24u && transfers == 20u);
    ram[64] ^= 1u;
    lib_test_assert(!next(&store, map) && !store.remaining && transfers == 20u);
    ram[64] ^= 1u;
    seed(&store);
    lib_test_assert(next(&store, map));
    *pte ^= 2u;
    lib_test_assert(!next(&store, map) && transfers == 1u && registers[8].Reg64 == 0x105u);
    *pte ^= 2u;
    seed(&store);
    denied = LIB_TRUE;
    lib_test_assert(!next(&store, map) && !transfers);
    /* Reload the stack byte each turn, including a bus-master edit. */
    static const lib_u8 fill[] = {0x8a,0x5d,0x10,0x88,0x19,0x41,0x48,0x75,0xf7};
    lib_memory_copy((lib_u8 *)ram + 0x104u, fill, sizeof(fill));
    denied = LIB_FALSE;
    reload = LIB_TRUE;
    seed(&store);
    for (lib_u32 i = 0; i < 2u; ++i) {
        ram[0x4010u / 4u] = 91u + i;
        lib_test_assert(next(&store, map) && transfers == i + 1u);
    }
    x86_core_memory_map_destroy(map);
    return 0;
}
