#include "board/pci_interface.h"
#include "board/profile_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "bar_code.h"

static lib_status read_io(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)port;
    (void)tick;
    *value = *(const lib_u8 *)owner;
    return LIB_STATUS_OK;
}

static lib_status write_io(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    (void)port;
    lib_test_assert(bytes == 1u);
    *(lib_u8 *)owner = (lib_u8)value;
    return LIB_STATUS_OK;
}

static lib_status query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return (address & 4095u) == 0u && bytes == 1u ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status read_memory(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)address;
    (void)observe;
    lib_test_assert(bytes == 1u);
    *(lib_u8 *)dest = *(const lib_u8 *)owner;
    return LIB_STATUS_OK;
}

static lib_status write_memory(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    (void)address;
    lib_test_assert(bytes == 1u);
    *(lib_u8 *)owner = *(const lib_u8 *)source;
    return LIB_STATUS_OK;
}

static void check_unmapped(x86_core_machine *core, lib_u32 address)
{
    lib_u8 byte = 0;
    const lib_status status = x86_core_machine_memory_read(core, address, &byte, 1u);
    lib_test_assert(status != LIB_STATUS_OK || byte != 0x63u);
}

void runos_check_bar(x86_core_machine *core)
{
    lib_u8 latch = 0, other = 0;
    runos_pci_function device = {
        .identity = 0x00045255u,
        .bars = {
            {.bytes = 4096u, .prefetch = LIB_TRUE, .owner = &latch},
            {.bytes = 16u, .io = LIB_TRUE, .owner = &latch, .ports = {read_io, write_io}},
            {.bytes = 16u, .io = LIB_TRUE, .owner = &other, .ports = {read_io, write_io}}
        }
    };
    runos_pci_bus bus = {.slots = {[3] = &device}};
    const x86_core_machine_memory_device_route memory = {
        .physical_start = RUNOS_PCI_FIRST, .bytes = 4096u,
        .callbacks = {read_memory, write_memory, query},
        .mode = X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_test_assert(x86_core_machine_install_memory_device_routes(core, &memory, 1u,
        LIB_NULL, LIB_NULL, &latch) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_set_memory_device_range(core, &latch, 0, 0) == LIB_STATUS_OK);
    lib_test_assert(runos_pci_install(core, &bus) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_freeze_execution_providers(core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_reset(core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_memory_write(core, 0x1000u, bar_code, sizeof(bar_code)) == LIB_STATUS_OK);
    const x86_core_machine_run_budget limit = {.ticks = 1000000000u};
    x86_core_machine_run_result result;
    lib_test_assert(x86_core_machine_run(core, limit, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_u8 marker;
    lib_test_assert(x86_core_machine_memory_read(core, 0x500u, &marker, 1u) == LIB_STATUS_OK);
    lib_test_assert(marker == 1u && latch == 0x63u);
    lib_test_assert(!device.bars[2].enabled);
    check_unmapped(core, 0xe0000000u);
    lib_test_assert(runos_pci_reset(&bus) == LIB_STATUS_OK);
    check_unmapped(core, 0xe1000000u);
    lib_test_assert(!device.command && !device.bars[1].enabled);
}
