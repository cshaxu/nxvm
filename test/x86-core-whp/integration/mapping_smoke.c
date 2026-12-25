#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include <winhvplatform.h>
#include <winerror.h>

/* Exercise real subrange operations. Fail one host call before it takes
 * effect so reset must reconcile the successful prefix, not replay it. */
static lib_u64 x86_core_whp_test_integration_mapped;
static lib_u64 x86_core_whp_test_integration_unmapped;
static lib_bool x86_core_whp_test_integration_fail_map;
static lib_bool x86_core_whp_test_integration_fail_unmap;

HRESULT WINAPI __real_WHvMapGpaRange(WHV_PARTITION_HANDLE, void *,
    WHV_GUEST_PHYSICAL_ADDRESS, UINT64, WHV_MAP_GPA_RANGE_FLAGS);
HRESULT WINAPI __real_WHvUnmapGpaRange(WHV_PARTITION_HANDLE,
    WHV_GUEST_PHYSICAL_ADDRESS, UINT64);

HRESULT WINAPI __wrap_WHvMapGpaRange(WHV_PARTITION_HANDLE partition, void *source,
    WHV_GUEST_PHYSICAL_ADDRESS address, UINT64 bytes, WHV_MAP_GPA_RANGE_FLAGS flags)
{
    if (x86_core_whp_test_integration_fail_map) {
        x86_core_whp_test_integration_fail_map = LIB_FALSE;
        return E_FAIL;
    }
    x86_core_whp_test_integration_mapped += bytes;
    return __real_WHvMapGpaRange(partition, source, address, bytes, flags);
}

HRESULT WINAPI __wrap_WHvUnmapGpaRange(WHV_PARTITION_HANDLE partition,
    WHV_GUEST_PHYSICAL_ADDRESS address, UINT64 bytes)
{
    if (x86_core_whp_test_integration_fail_unmap) {
        x86_core_whp_test_integration_fail_unmap = LIB_FALSE;
        return E_FAIL;
    }
    x86_core_whp_test_integration_unmapped += bytes;
    return __real_WHvUnmapGpaRange(partition, address, bytes);
}

static lib_status x86_core_whp_test_integration_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)address;
    (void)bytes;
    (void)access;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_read_window(void *owner, lib_u32 address, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    (void)observe_only;
    lib_memory_copy(lib_uptr_to_pointer(destination), (lib_u8 *)owner + address, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_write_window(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    lib_memory_copy((lib_u8 *)owner + address, lib_uptr_to_pointer(source), bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_run(x86_core_base_executor *executor)
{
    x86_core_base_run_result result;
    do {
        const lib_status status = x86_core_base_executor_run(executor, 1000u, &result);
        if (status != LIB_STATUS_OK) return status;
    } while (result.reason == X86_CORE_BASE_EXIT_CANCELLED);
    lib_test_assert(result.reason == X86_CORE_BASE_EXIT_HALT_MASKED);
    return LIB_STATUS_OK;
}

int main(void)
{
    /* Keep a large direct RAM run beyond the moving provider hole. */
    const lib_u32 bytes = 4u * 1024u * 1024u;
    /* Read both neighbors, store their sum at 7000h and halt. */
    const lib_u8 code[] = {0xa0,0xff,0x3f,0x02,0x06,0,0x60,0xa2,0,0x70,0xf4};
    const x86_core_base_machine_memory_device_route window = {
        0x4000u, 8192u, {x86_core_whp_test_integration_read_window, x86_core_whp_test_integration_write_window, x86_core_whp_test_integration_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL};
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(bytes,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    lib_test_assert(map != LIB_NULL);
    lib_u8 *ram = lib_uptr_to_pointer(x86_core_base_machine_memory_map_storage(map).backing);
    lib_memory_copy(ram, code, sizeof(code));
    ram[bytes - 1u] = 0x5au;
    ram[0x3fffu] = 12u;
    ram[0x6000u] = 17u;
    lib_test_assert(x86_core_base_machine_memory_map_install(map, &window, 1u, LIB_NULL,
        LIB_NULL, ram) == LIB_STATUS_OK);
    x86_core_base_machine_memory_freeze_mappings(map);
    const x86_core_base_plan plan = {.memory = map, .owner = ram, .ticks_per_second = 10000000u};
    x86_core_base_executor *executor;
    lib_test_assert(x86_core_base_executor_create(&plan, &executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run(executor) == LIB_STATUS_OK && ram[0x7000u] == 29u);
    lib_test_assert(x86_core_whp_test_integration_mapped == bytes - window.bytes && x86_core_whp_test_integration_unmapped == 0u);

    lib_u32 previous;
    lib_size size;
    x86_core_whp_test_integration_mapped = 0u;
    lib_test_assert(x86_core_base_machine_memory_map_move(map, ram, 0u, 0u, &previous, &size) == LIB_STATUS_OK);
    x86_core_whp_test_integration_fail_map = LIB_TRUE;
    lib_test_assert(x86_core_whp_test_integration_run(executor) == LIB_STATUS_IO_ERROR && !x86_core_whp_test_integration_fail_map);
    lib_test_assert(x86_core_base_executor_reset(executor) == LIB_STATUS_OK);
    ram[0x7000u] = 0u;
    lib_test_assert(x86_core_whp_test_integration_run(executor) == LIB_STATUS_OK && ram[0x7000u] == 29u);
    lib_test_assert(x86_core_whp_test_integration_mapped == window.bytes && x86_core_whp_test_integration_unmapped == 0u);

    x86_core_whp_test_integration_mapped = 0u;
    lib_test_assert(x86_core_base_machine_memory_map_move(map, ram, window.physical_start,
        window.bytes, &previous, &size) == LIB_STATUS_OK);
    x86_core_whp_test_integration_fail_unmap = LIB_TRUE;
    lib_test_assert(x86_core_whp_test_integration_run(executor) == LIB_STATUS_IO_ERROR && !x86_core_whp_test_integration_fail_unmap);
    lib_test_assert(x86_core_base_executor_reset(executor) == LIB_STATUS_OK);
    ram[0x7000u] = 0u;
    lib_test_assert(x86_core_whp_test_integration_run(executor) == LIB_STATUS_OK && ram[0x7000u] == 29u);
    lib_test_assert(x86_core_whp_test_integration_unmapped == window.bytes && x86_core_whp_test_integration_mapped == 0u);
    /* Move the hole forward. Closing the old hole succeeds before the
     * new withdrawal fails. Reset must not map the filled gap twice. */
    x86_core_whp_test_integration_unmapped = 0u;
    lib_test_assert(x86_core_base_machine_memory_map_move(map, ram, 0x8000u,
        window.bytes, &previous, &size) == LIB_STATUS_OK);
    x86_core_whp_test_integration_fail_unmap = LIB_TRUE;
    lib_test_assert(x86_core_whp_test_integration_run(executor) == LIB_STATUS_IO_ERROR && !x86_core_whp_test_integration_fail_unmap);
    lib_test_assert(x86_core_whp_test_integration_mapped == window.bytes && x86_core_whp_test_integration_unmapped == 0u);
    lib_test_assert(x86_core_base_executor_reset(executor) == LIB_STATUS_OK);
    ram[0x7000u] = 0u;
    lib_test_assert(x86_core_whp_test_integration_run(executor) == LIB_STATUS_OK && ram[0x7000u] == 29u);
    lib_test_assert(x86_core_whp_test_integration_mapped == window.bytes && x86_core_whp_test_integration_unmapped == window.bytes);
    lib_test_assert(ram[bytes - 1u] == 0x5au);
    lib_test_assert(x86_core_base_executor_destroy(executor) == LIB_STATUS_OK);
    x86_core_base_machine_memory_map_destroy(map);
    return 0;
}
