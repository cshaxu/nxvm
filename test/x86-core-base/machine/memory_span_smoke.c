#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/memory.h"

typedef struct {
    lib_status status, query_status;
    lib_u32 reads, writes, failures, faults, observed;
    lib_u32 last_address;
    lib_size width;
    lib_u8 value;
    lib_bool inspected;
} x86_core_base_test_machine_span_device;

static lib_status x86_core_base_test_machine_span_query(void *owner, lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    x86_core_base_test_machine_span_device *device = owner;
    (void)access;
    if (device->query_status == LIB_STATUS_IO_ERROR) {
        device->last_address = physical;
        device->width = bytes;
    }
    return device->query_status;
}

static lib_status x86_core_base_test_machine_span_read(void *owner, lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    x86_core_base_test_machine_span_device *device = owner;
    ++device->reads;
    device->last_address = physical;
    device->width = bytes;
    device->inspected = observe_only;
    if (device->status == LIB_STATUS_OK)
        lib_memory_set((void *)destination, device->value, bytes);
    return device->status;
}

static lib_status x86_core_base_test_machine_span_write(void *owner, lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    x86_core_base_test_machine_span_device *device = owner;
    ++device->writes;
    device->last_address = physical;
    device->width = bytes;
    if (device->status != LIB_STATUS_UNSUPPORTED) device->value = *(const lib_u8 *)source;
    return device->status;
}

static void x86_core_base_test_machine_span_failure(void *owner, lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access, lib_status status)
{
    x86_core_base_test_machine_span_device *device = owner;
    if (physical == device->last_address && bytes == device->width &&
        access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE && status == LIB_STATUS_IO_ERROR)
        ++device->failures;
}

static void x86_core_base_test_machine_span_watch(void *owner, lib_u32 physical, lib_uptr bytes)
{
    x86_core_base_test_machine_span_device *device = owner;
    if (physical == 0x1ffeu + device->observed && bytes == 1u) ++device->observed;
}

static void x86_core_base_test_machine_span_fault(void *owner, lib_u32 physical)
{
    x86_core_base_test_machine_span_device *device = owner;
    ++device->faults;
    device->last_address = physical;
}

/* A raw word may decline once. Its pieces must not revisit the same
 * registration, even when it also matches in the decoded search. */
static lib_i32 x86_core_base_test_machine_masked_decline(void)
{
    x86_core_base_machine_memory_map map = {0};
    x86_core_base_test_machine_span_device device = {.status = LIB_STATUS_UNSUPPORTED};
    const x86_core_base_machine_memory_watch watch = {0x1ffeu, 0x2001u, x86_core_base_test_machine_span_watch};
    const x86_core_base_machine_memory_parity_config parity = {0x4000u, x86_core_base_test_machine_span_fault};
    const x86_core_base_machine_memory_device_route raw = {0u, 0x4000u,
        {x86_core_base_test_machine_span_read, x86_core_base_test_machine_span_write, x86_core_base_test_machine_span_query}, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY,
        x86_core_base_test_machine_span_failure};
    const lib_u8 input[] = {0x12u, 0x34u, 0x56u, 0x78u};
    lib_u8 output[4] = {0};
    if (x86_core_base_machine_memory_allocate_for(&map, 0x4000u) != LIB_STATUS_OK) return 1;
    lib_u8 *ram = (lib_u8 *)map.connect.backing;
    map.connect.address_decode.last = LIB_UINT32_MAX;
    lib_i32 failed = x86_core_base_machine_memory_map_install(&map, &raw, 1u, &watch, &parity,
        &device) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(&map);
    x86_core_base_machine_memory_map_set_mask(&map, 0x2000u);
    failed |= x86_core_base_machine_memory_write_physical(&map, 0x1ffeu, (lib_uptr)input,
        sizeof(input), LIB_TRUE) != LIB_STATUS_OK || device.writes != 1u ||
        device.width != sizeof(input) || device.observed != 4u || device.failures != 0u ||
        ram[0x1ffeu] != 0x12u || ram[0x1fffu] != 0x34u || ram[0] != 0x56u ||
        ram[1] != 0x78u || ram[0x2000u] != 0u || ram[0x2001u] != 0u;
    failed |= x86_core_base_machine_memory_read_instruction_physical(&map, 0x1ffeu,
        (lib_uptr)output, sizeof(output)) != LIB_STATUS_OK || device.reads != 1u ||
        device.faults != 0u || lib_memory_compare(input, output, sizeof(output)) != 0;
    ram[0] ^= 1u;
    failed |= x86_core_base_machine_memory_inspect_physical(&map, 0x1ffeu, (lib_uptr)output,
        sizeof(output), LIB_FALSE) != LIB_STATUS_OK || !device.inspected ||
        output[2] != 0x57u || device.faults != 0u || device.reads != 2u;
    failed |= x86_core_base_machine_memory_read_physical(&map, 0x1ffeu, (lib_uptr)output,
        sizeof(output), LIB_FALSE) != LIB_STATUS_OK || device.inspected ||
        device.reads != 3u || device.faults != 1u || device.last_address != 0x2000u;
    x86_core_base_machine_memory_finalize(&map);
    return failed;
}

static lib_i32 x86_core_base_test_machine_provider_order(void)
{
    x86_core_base_machine_memory_map map = {0};
    x86_core_base_test_machine_span_device raw = {.status = LIB_STATUS_UNSUPPORTED};
    x86_core_base_test_machine_span_device replacement = {.status = LIB_STATUS_UNSUPPORTED};
    x86_core_base_test_machine_span_device lower = {.status = LIB_STATUS_OK, .value = 0x6cu};
    const x86_core_base_machine_memory_device_callbacks callbacks = {x86_core_base_test_machine_span_read, x86_core_base_test_machine_span_write, x86_core_base_test_machine_span_query};
    const x86_core_base_machine_memory_device_route routes[] = {
        {0u, 4096u, callbacks, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_OVERLAY, x86_core_base_test_machine_span_failure},
        {0u, 4096u, callbacks, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, x86_core_base_test_machine_span_failure},
        {0u, 4096u, callbacks, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, x86_core_base_test_machine_span_failure}};
    const lib_u8 input[] = {0x5au, 0x88u};
    lib_u8 output[2] = {0};
    if (x86_core_base_machine_memory_allocate_for(&map, 4096u) != LIB_STATUS_OK) return 1;
    lib_i32 failed = x86_core_base_machine_memory_map_install(&map, routes, 1u,
            LIB_NULL, LIB_NULL, &raw) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_install(&map, routes + 1, 1u,
            LIB_NULL, LIB_NULL, &replacement) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_install(&map, routes + 2, 1u,
            LIB_NULL, LIB_NULL, &lower) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(&map);
    failed |= x86_core_base_machine_memory_read_physical(&map, 0u, (lib_uptr)output,
        sizeof(output), LIB_TRUE) != LIB_STATUS_OK || output[0] != 0x6cu || output[1] != 0x6cu ||
        raw.reads != 1u || replacement.reads != 1u || lower.reads != 1u || lower.width != 2u;
    failed |= x86_core_base_machine_memory_write_physical(&map, 0u, (lib_uptr)input,
        sizeof(input), LIB_FALSE) != LIB_STATUS_OK || raw.writes != 0u ||
        replacement.writes != 1u || lower.writes != 1u || lower.width != 2u || lower.value != 0x5au;
    replacement.status = LIB_STATUS_IO_ERROR;
    failed |= x86_core_base_machine_memory_write_physical(&map, 0u, (lib_uptr)input,
        sizeof(input), LIB_TRUE) != LIB_STATUS_IO_ERROR || raw.writes != 1u ||
        replacement.writes != 2u || replacement.failures != 1u || replacement.value != 0x5au ||
        raw.failures != 0u || lower.writes != 1u || *(lib_u8 *)map.connect.backing != 0u;
    raw.query_status = LIB_STATUS_IO_ERROR;
    failed |= x86_core_base_machine_memory_write_physical(&map, 1u, (lib_uptr)input,
        sizeof(input), LIB_TRUE) != LIB_STATUS_IO_ERROR || raw.failures != 1u ||
        raw.writes != 1u || raw.last_address != 1u || replacement.writes != 2u;
    raw.query_status = LIB_STATUS_UNSUPPORTED;
    replacement.query_status = LIB_STATUS_IO_ERROR;
    failed |= x86_core_base_machine_memory_write_physical(&map, 2u, (lib_uptr)input,
        sizeof(input), LIB_TRUE) != LIB_STATUS_IO_ERROR || raw.failures != 1u ||
        replacement.failures != 2u || replacement.writes != 2u ||
        replacement.last_address != 2u || lower.writes != 1u;
    x86_core_base_machine_memory_finalize(&map);
    return failed;
}

static lib_i32 x86_core_base_test_machine_check_write(x86_core_base_machine_memory_map *map, lib_u32 physical, lib_status expected)
{
    const lib_u8 input[] = {0x12u, 0x34u, 0x56u, 0x78u};
    x86_core_base_machine_memory_route route;
    return x86_core_base_machine_memory_query_physical(map, physical, sizeof(input),
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route, LIB_FALSE) != expected ||
        (expected == LIB_STATUS_OK && route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM) ||
        x86_core_base_machine_memory_write_physical(map, physical, (lib_uptr)input,
            sizeof(input), LIB_FALSE) != expected;
}

static lib_i32 x86_core_base_test_machine_address_limits(void)
{
    x86_core_base_machine_memory_map map = {0};
    if (x86_core_base_machine_memory_allocate_for(&map, 0x2000u) != LIB_STATUS_OK) return 1;
    map.connect.address_decode.last = LIB_UINT32_MAX;
    lib_u8 *ram = (lib_u8 *)map.connect.backing;
    x86_core_base_machine_memory_freeze_mappings(&map);
    x86_core_base_machine_memory_map_set_mask(&map, 0x2000u);
    lib_i32 failed = x86_core_base_test_machine_check_write(&map, 0x1ffeu, LIB_STATUS_OK) ||
        ram[0x1fffu] != 0x34u || ram[0] != 0x56u;
    ram[0x1ffeu] = 0u;
    failed |= x86_core_base_test_machine_check_write(&map, 0x3ffeu, LIB_STATUS_INTERNAL_ERROR) || ram[0x1ffeu] != 0u;
    x86_core_base_machine_memory_map_set_mask(&map, 0xfffff000u);
    failed |= x86_core_base_test_machine_check_write(&map, 0xfffffffeu, LIB_STATUS_INTERNAL_ERROR) || ram[0xffeu] != 0u;
    x86_core_base_machine_memory_map_set_mask(&map, 0u);
    failed |= x86_core_base_test_machine_check_write(&map, 0x1ffeu, LIB_STATUS_INTERNAL_ERROR) || ram[0x1ffeu] != 0u;
    x86_core_base_machine_memory_finalize(&map);
    return failed;
}

static lib_i32 x86_core_base_test_machine_alias_edges(void)
{
    x86_core_base_machine_memory_map map = {0};
    const x86_core_base_machine_memory_alias_config aliases[] = {
        {0x2000u, 0x2000u, 2u}, {0x4000u, 0u, 2u}};
    if (x86_core_base_machine_memory_allocate_for(&map, 0x4000u) != LIB_STATUS_OK) return 1;
    lib_u8 *ram = (lib_u8 *)map.connect.backing;
    lib_i32 failed = x86_core_base_machine_memory_map_install_aliases(&map, aliases, 2u,
        LIB_TRUE) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(&map);
    failed |= x86_core_base_machine_memory_map_set_alias(&map, 0x2000u, 2u, LIB_TRUE, LIB_FALSE) != LIB_STATUS_OK ||
        x86_core_base_test_machine_check_write(&map, 0x1ffeu, LIB_STATUS_OK) || ram[0x1fffu] != 0x34u || ram[0x2000u] != 0u;
    failed |= x86_core_base_test_machine_check_write(&map, 0x3ffeu, LIB_STATUS_OK) || ram[0x3fffu] != 0x34u || ram[0] != 0x56u;
    x86_core_base_machine_memory_finalize(&map);
    return failed;
}

/* A byte-wide device can own the tail past installed RAM. The DMA
 * preflight must describe the whole access without invoking data callbacks. */
static lib_i32 x86_core_base_test_machine_mixed_tail(void)
{
    x86_core_base_machine_memory_map map = {0};
    x86_core_base_test_machine_span_device device = {.status = LIB_STATUS_OK};
    const x86_core_base_machine_memory_device_route tail = {0x2000u, 1u,
        {x86_core_base_test_machine_span_read, x86_core_base_test_machine_span_write, x86_core_base_test_machine_span_query}, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD,
        x86_core_base_test_machine_span_failure};
    const lib_u8 input[] = {0x3cu, 0xa5u};
    lib_u8 output[2] = {0};
    x86_core_base_machine_memory_route route;
    if (x86_core_base_machine_memory_allocate_for(&map, 0x2000u) != LIB_STATUS_OK) return 1;
    lib_i32 failed = x86_core_base_machine_memory_map_install(&map, &tail, 1u,
            LIB_NULL, LIB_NULL, &device) != LIB_STATUS_OK;
    x86_core_base_machine_memory_freeze_mappings(&map);
    /* Invalid requests must stop before a split access touches either owner. */
    route = X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM;
    failed |= x86_core_base_machine_memory_query_physical(&map, 0x1fffu, 0u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route, LIB_FALSE) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= x86_core_base_machine_memory_query_physical(&map, 0x1fffu, sizeof(input),
        (x86_core_base_machine_memory_access)2, &route, LIB_FALSE) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= x86_core_base_machine_memory_query_physical(&map, 0x1fffu, sizeof(input),
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route, 2u) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= x86_core_base_machine_memory_write_physical(&map, 0x1fffu, (lib_uptr)input,
        sizeof(input), 2u) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM ||
        ((const lib_u8 *)map.connect.backing)[0x1fffu] != 0u || device.writes != 0u;
    failed |= x86_core_base_machine_memory_query_physical(&map, 0x1fffu, sizeof(input),
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route, LIB_FALSE) != LIB_STATUS_OK ||
        route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER || device.writes != 0u ||
        x86_core_base_machine_memory_write_physical(&map, 0x1fffu, (lib_uptr)input,
            sizeof(input), LIB_FALSE) != LIB_STATUS_OK || device.writes != 1u ||
        device.width != 1u || device.last_address != 0x2000u || device.value != input[1] ||
        x86_core_base_machine_memory_read_physical(&map, 0x1fffu, (lib_uptr)output,
            sizeof(output), LIB_FALSE) != LIB_STATUS_OK || device.reads != 1u ||
        lib_memory_compare(input, output, sizeof(input)) != 0;
    x86_core_base_machine_memory_finalize(&map);
    return failed;
}

lib_i32 main(void)
{
    return x86_core_base_test_machine_masked_decline() || x86_core_base_test_machine_provider_order() || x86_core_base_test_machine_address_limits() || x86_core_base_test_machine_alias_edges() || x86_core_base_test_machine_mixed_tail();
}
