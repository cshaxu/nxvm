#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/win32/memory_interface.h"
#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/port_map_interface.h"
#include "x86-core-whp/observation_interface.h"

typedef struct x86_core_whp_test_integration_fixture {
    x86_core_base_executor *executor;
    x86_core_base_machine_port_map *ports;
    lib_base_sync_event *entered;
    lib_base_sync_event *release;
    x86_core_base_machine_memory_map *map;
    lib_u8 *ram;
    const lib_u8 *bank;
    lib_u32 inputs;
    lib_u32 string_bytes;
    lib_u32 reject_at;
    lib_u32 moved, filled;
    lib_u32 copied;
    lib_bool moving, copying;
    lib_u32 accesses;
    lib_u32 observed_writes;
    lib_u32 acknowledgements;
    lib_bool pending;
    lib_u32 writes;
    lib_u32 completions;
    lib_status status;
    x86_core_base_run_result result;
} x86_core_whp_test_integration_fixture;

static lib_status x86_core_whp_test_integration_transfer(void *owner, lib_u16 port, lib_u8 width,
    lib_bool write, lib_u32 *value)
{
    x86_core_whp_test_integration_fixture *test = owner;
    if (port == 0x85u) {
        const lib_u32 step = test->completions;
        lib_test_assert(step < 6u && width == (1u << (step / 2u)));
        lib_test_assert(write == (step & 1u));
        if (write) {
            const lib_u32 expected[] = {0x78u, 0x5678u, 0x12345678u};
            lib_test_assert(*value == expected[step / 2u]);
        } else {
            lib_test_assert(test->inputs == step / 2u);
            ++test->inputs;
            *value = 0x12345678u;
        }
        return LIB_STATUS_OK;
    }
    if (write) return x86_core_base_machine_port_map_write(test->ports, port, width, *value);
    lib_test_assert(width == 1u);
    return x86_core_base_machine_port_map_read(test->ports, port, width, 7u, value);
}

static lib_status x86_core_whp_test_integration_read_port(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    x86_core_whp_test_integration_fixture *test = owner;
    if (port == 0x84u) {
        lib_test_assert(test->inputs == test->completions);
        *value = 0x50u + ++test->inputs;
        return LIB_STATUS_OK;
    }
    lib_test_assert(test->completions == 1u && port == 0x81u && tick == 7u);
    *value = 0x1234u;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_write_port(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    x86_core_whp_test_integration_fixture *test = owner;
    if (port == 0x83u) {
        lib_test_assert(width == 1u && value == 42u + test->string_bytes);
        if (test->string_bytes == test->reject_at) return LIB_STATUS_LIMIT_EXCEEDED;
        ++test->string_bytes;
        return LIB_STATUS_OK;
    }
    if (port == 0x82u) {
        lib_test_assert(lib_base_sync_event_signal(test->entered) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(test->release, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        return LIB_STATUS_OK;
    }
    lib_test_assert(port == 0x80u && width == 2u && value == 42u);
    return ++test->writes == 1u ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
}

static void x86_core_whp_test_integration_complete(void *owner, lib_u16 port, lib_u8 width, lib_bool write)
{
    x86_core_whp_test_integration_fixture *test = owner;
    if (port == 0x85u) {
        lib_test_assert(width == (1u << (test->completions / 2u)));
        lib_test_assert(write == (test->completions & 1u));
        ++test->completions;
        return;
    }
    if (port == 0x83u) {
        lib_test_assert(width == 1u && write && test->string_bytes == test->completions + 1u);
        test->ram[0x700u + test->string_bytes] = (lib_u8)(42u + test->string_bytes);
        ++test->completions;
        return;
    }
    if (port == 0x84u) {
        lib_test_assert(!write && width == 1u && test->inputs == test->completions + 1u);
        const lib_u8 expected = test->inputs == test->reject_at ?
            0u : (lib_u8)(0x50u + test->inputs);
        lib_test_assert(test->ram[0x700u + test->completions] == expected);
        ++test->completions;
        return;
    }
    lib_test_assert(port == 0x80u + test->completions);
    lib_test_assert(width == (port == 0x80u ? 2u : 1u));
    lib_test_assert(write == (port != 0x81u));
    ++test->completions;
}

static lib_status x86_core_whp_test_integration_memory(void *owner, lib_u32 address, lib_u8 bytes,
    lib_bool write, lib_u8 *data)
{
    x86_core_whp_test_integration_fixture *test = owner;
    if (test->moving && write && bytes == 4u) {
        lib_test_assert(address == 0x2000u + 4u * test->filled);
        lib_test_assert(data[0] == 0x20u && data[1] == 7u && data[2] == 0x20u && data[3] == 7u);
        ++test->filled;
        return LIB_STATUS_OK;
    }
    if (test->moving && write && bytes == 2u) {
        lib_test_assert(address == 0x2ffcu + test->filled * 2u);
        lib_test_assert(data[0] == 0x34u && data[1] == 0x12u);
        ++test->filled;
        return LIB_STATUS_OK;
    }
    if (test->moving && write) {
        lib_test_assert(bytes == 1u && address == 0x2000u + test->moved);
        lib_test_assert(*data == 0x60u + test->moved);
        ++test->moved;
        return LIB_STATUS_OK;
    }
    if (test->copying) {
        lib_u32 i = test->copied++;
        lib_test_assert(write && bytes == 1u && address == 0x2000u + i);
        lib_test_assert(*data == (i == 2u ? 0xa5u : i + (i >= 7u)));
        return LIB_STATUS_OK;
    }
    if (write && address == 0x701u && test->inputs == 2u && test->reject_at == 2u)
        return LIB_STATUS_LIMIT_EXCEEDED;
    return write ? x86_core_base_machine_memory_write_physical(test->map, address,
        lib_pointer_to_uptr(data), bytes, LIB_TRUE) :
        x86_core_base_machine_memory_read_physical(test->map, address,
            lib_pointer_to_uptr(data), bytes, LIB_TRUE);
}

static const lib_u8 *x86_core_whp_test_integration_read_bank(void *owner, lib_u32 address, lib_size bytes)
{
    const x86_core_whp_test_integration_fixture *test = owner;
    if (address != 0x2000u || bytes != 4096u) return LIB_NULL;
    return test->bank;
}

static lib_status x86_core_whp_test_integration_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    lib_test_assert(address == 0x2000u && bytes == 2u);
    return LIB_STATUS_OK;
}

static void x86_core_whp_test_integration_observe_write(void *owner, lib_u32 address, lib_uptr bytes)
{
    x86_core_whp_test_integration_fixture *test = owner;

    lib_test_assert(address == 0x8600u && bytes == 1u);
    ++test->observed_writes;
}

static lib_status x86_core_whp_test_integration_read_device(void *owner, lib_u32 address, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    x86_core_whp_test_integration_fixture *test = owner;
    lib_u8 *data = (lib_u8 *)destination;
    lib_test_assert(address == 0x2000u && bytes == 2u && !observe_only);
    if (++test->accesses == 3u) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(test->accesses == 1u);
    data[0] = 42u;
    data[1] = 1u;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_write_device(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    x86_core_whp_test_integration_fixture *test = owner;
    const lib_u8 *data = (const lib_u8 *)source;
    ++test->accesses;
    lib_test_assert(address == 0x2000u && bytes == 2u && test->accesses == 2u);
    lib_test_assert(data[0] == 43u && data[1] == 1u);
    return LIB_STATUS_OK;
}

static lib_bool x86_core_whp_test_integration_pending(void *owner)
{
    return ((x86_core_whp_test_integration_fixture *)owner)->pending;
}

static lib_status x86_core_whp_test_integration_acknowledge(void *owner, lib_u8 *vector)
{
    x86_core_whp_test_integration_fixture *test = owner;
    lib_test_assert(test->pending);
    test->pending = LIB_FALSE;
    ++test->acknowledgements;
    *vector = 0x20u;
    return LIB_STATUS_OK;
}

static void x86_core_whp_test_integration_run(void *owner, const lib_base_sync_task *task)
{
    x86_core_whp_test_integration_fixture *test = owner;
    (void)task;
    do {
        test->status = x86_core_base_executor_run(test->executor, 5000000u, &test->result);
    } while (test->status == LIB_STATUS_OK && test->result.reason == X86_CORE_BASE_EXIT_TRANSFER);
}

static x86_core_base_exit x86_core_whp_test_integration_run_once(x86_core_base_executor *executor)
{
    x86_core_base_run_result result;
    lib_test_assert(x86_core_base_executor_run(executor, 1000000u, &result) == LIB_STATUS_OK);
    return result.reason;
}

static void x86_core_whp_test_integration_expect_rejection(x86_core_base_executor *executor)
{
    x86_core_base_run_result result = {X86_CORE_BASE_EXIT_HALT, 17u, LIB_FALSE};
    lib_test_assert(x86_core_base_executor_run(executor, 1000000u, &result) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(x86_core_base_executor_run(executor, 1000000u, &result) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(result.reason == X86_CORE_BASE_EXIT_HALT && result.service_ticks == 17u);
}

static void x86_core_whp_test_integration_parity_fault(void *owner, lib_u32 physical)
{
    lib_test_assert(physical == 0x1000u);
    ++*(lib_u32 *)owner;
}

static void x86_core_whp_test_integration_check_parity(void)
{
    static const lib_u8 stores[] = {0xc6,0x06,0x00,0x10,0x02,0xf4};
    lib_u32 faults = 0u;
    lib_u8 value;
    x86_core_base_executor *executor;
    const x86_core_base_machine_memory_parity_config parity = {8192u, x86_core_whp_test_integration_parity_fault};
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(parity.bytes,
        (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, LIB_NULL, LIB_NULL);
    lib_test_assert(map != LIB_NULL);
    lib_test_assert(x86_core_base_machine_memory_map_install(map, LIB_NULL, 0u, LIB_NULL,
        &parity, &faults) == LIB_STATUS_OK);
    x86_core_base_machine_memory_freeze_mappings(map);
    lib_test_assert(x86_core_base_machine_memory_write_physical(map, 0u,
        lib_pointer_to_uptr(stores), sizeof(stores), LIB_FALSE) == LIB_STATUS_OK);
    const x86_core_base_region data = x86_core_base_machine_memory_map_page(map, 4096u);
    lib_test_assert(data.parity_map == map);
    const x86_core_base_plan plan = {.memory = map, .ticks_per_second = 10000000u};
    lib_test_assert(x86_core_base_executor_create(&plan, &executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(x86_core_base_machine_memory_read_physical(map, 4096u,
        lib_pointer_to_uptr(&value), 1u, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(value == 2u && faults == 0u);
    lib_test_assert(x86_core_base_executor_destroy(executor) == LIB_STATUS_OK);

    /* An out-of-band bit flip must still trap and report the original fault. */
    *(lib_u8 *)data.backing ^= 1u;
    lib_test_assert(x86_core_base_machine_memory_map_page(map, 4096u).backing == 0u);
    lib_test_assert(x86_core_base_machine_memory_read_physical(map, 4096u,
        lib_pointer_to_uptr(&value), 1u, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(value == 3u && faults == 1u);
    x86_core_base_machine_memory_map_destroy(map);
}

static void x86_core_whp_test_integration_check_reset_and_wake(void)
{
    /* Jump from the high reset vector into low RAM before the first IRET. */
    static const lib_u8 jump[] = {0xea,0x00,0x01,0x00,0x00};
    static const lib_u8 idle[] = {0xfa,0xbc,0x00,0x09,0xf4,0xf4,0xf4,0xeb,0xfe};
    static const lib_u8 handler[] = {0xfe,0x06,0x00,0x06,0xcf};
    x86_core_base_executor *executor;
    x86_core_base_run_result result;
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(4096u,
        (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0x100000u}, LIB_NULL, LIB_NULL);
    lib_test_assert(map != LIB_NULL);
    const x86_core_base_plan plan = {.memory = map, .cs = 0xf000u,
        .ip = 0xfff0u, .cs_base = 0xffff0000u, .ticks_per_second = 25000000u};

    lib_u8 image[4096] = {0};
    lib_u8 *ram = (lib_u8 *)x86_core_base_machine_memory_map_storage(map).backing;
    ram[9] = 2u;
    lib_memory_copy(ram + 0x100u, idle, sizeof(idle));
    lib_memory_copy(ram + 0x200u, handler, sizeof(handler));
    lib_memory_copy(image + 0xff0u, jump, sizeof(jump));
    lib_test_assert(x86_core_base_machine_memory_map_install_rom(map, 0xf0000u, 4096u,
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, image, 0u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_map_reset_window(map, 0xf0000u,
        0xfffff000u, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_executor_create(&plan, &executor) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(executor == LIB_NULL);
    x86_core_base_machine_memory_freeze_mappings(map);
    lib_test_assert(x86_core_base_executor_create(&plan, &executor) == LIB_STATUS_OK);
    x86_core_base_cpu_state state;
    lib_test_assert(x86_core_base_executor_run(executor, 0u, &result) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(x86_core_base_executor_capture_state(executor, &state) == LIB_STATUS_OK);
    lib_test_assert(state.cs == 0xf000u && state.cs_base == 0xffff0000u &&
        state.eip == 0xfff0u && !state.halted);
    lib_test_assert(x86_core_whp_test_integration_run_once(executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(x86_core_base_executor_capture_state(executor, &state) == LIB_STATUS_OK);
    lib_test_assert(state.cs == 0u && state.cs_base == 0u && state.eip == 0x105u &&
        (state.eflags & 0x200u) == 0u && state.halted);
    lib_test_assert(x86_core_base_executor_run(executor, 1000u, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_EXIT_HALT_MASKED && result.service_ticks == 0u);
    lib_test_assert(x86_core_base_executor_capture_state(executor, &state) == LIB_STATUS_OK);
    lib_test_assert(state.eip == 0x105u && state.halted);
    lib_test_assert(x86_core_base_executor_signal_nmi(executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_executor_reset(executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(executor) == X86_CORE_BASE_EXIT_HALT_MASKED && ram[0x600] == 0u);
    for (lib_u8 i = 1u; i <= 2u; ++i) {
        lib_test_assert(x86_core_base_executor_signal_nmi(executor) == LIB_STATUS_OK);
        lib_test_assert(x86_core_whp_test_integration_run_once(executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
        lib_test_assert(ram[0x600] == i);
    }
    /* A timed kick must return even when the guest never exits voluntarily. */
    lib_test_assert(x86_core_base_executor_signal_nmi(executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_executor_run(executor, 20000u, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_EXIT_CANCELLED && ram[0x600] == 3u);
    lib_test_assert(result.service_ticks > 0u);
    lib_test_assert(x86_core_base_executor_reset(executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(x86_core_base_executor_destroy(executor) == LIB_STATUS_OK);
    x86_core_base_machine_memory_map_destroy(map);
}

static lib_status x86_core_whp_test_integration_high_memory(void *owner, lib_u32 address, lib_u8 bytes,
    lib_bool write, lib_u8 *data)
{
    x86_core_whp_test_integration_fixture *test = owner;
    if (address < 0x100000u) {
        lib_test_assert(!write && ((address >= 0x40100u && address < 0x40140u) ||
            address == 0x71010u || address == 0x71011u));
        return x86_core_whp_test_integration_memory(owner, address, bytes, write, data);
    }
    if (write) {
        lib_test_assert(address == 0x100000u && bytes == 2u &&
            data[0] == 0x34u && data[1] == 0x12u);
        ++test->writes;
    } else {
        lib_test_assert((address == 0x101000u || address == 0x101001u ||
            address == 0x101fffu || address == 0x102000u || address == 0x10ffefu) && bytes == 1u);
        data[0] = (lib_u8)(address + 1u);
        ++test->accesses;
    }
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_window_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)address;
    (void)bytes;
    (void)access;
    return ((x86_core_whp_test_integration_fixture *)owner)->bank != LIB_NULL ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_whp_test_integration_window_read(void *owner, lib_u32 address, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    x86_core_whp_test_integration_fixture *test = owner;
    (void)observe_only;
    if (test->bank == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy((void *)destination, test->bank + (address - 0x2000u), bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_window_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    x86_core_whp_test_integration_fixture *test = owner;
    if (test->bank == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    lib_test_assert(address == 0x2020u && bytes == 1u);
    test->ram[0x5020] = *(const lib_u8 *)source;
    ++test->writes;
    return LIB_STATUS_OK;
}

static void x86_core_whp_test_integration_check_cpu_window(lib_bool ram)
{
    /* First store exits on a watch. Switch instruction fetch to the
     * overlay, store there and restore RAM without a processor reset. */
    static const lib_u8 code[] = {
        0xc6,0x06,0,0x86,1, 0xf4,0xf4,0xf4,0xf4,0xf4,
        0xf4,0xf4,0xf4,0xf4,0xf4, 0xc6,0x06,0x20,0x20,3,0xf4
    };
    static const lib_u8 shadow[] = {0xc6,0x06,0x20,0x20,2, 0xc6,0x06,0,0x86,4,0xf4};
    x86_core_whp_test_integration_fixture test = {0};
    const x86_core_base_machine_memory_device_route window = {
        0x2000u, 4096u, {x86_core_whp_test_integration_window_read, x86_core_whp_test_integration_window_write, x86_core_whp_test_integration_window_query},
        ram ? X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY :
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_PAGE_OVERLAY, LIB_NULL};
    const x86_core_base_machine_memory_watch watch = {0x8600u, 0x8600u, x86_core_whp_test_integration_observe_write};
    test.map = x86_core_base_machine_memory_map_create(0x10000u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    lib_test_assert(test.map != LIB_NULL);
    test.ram = (lib_u8 *)x86_core_base_machine_memory_map_storage(test.map).backing;
    lib_memory_copy(test.ram + 0x2000u, code, sizeof(code));
    lib_memory_copy(test.ram + 0x5005u, shadow, sizeof(shadow));
    const x86_core_base_plan plan = {.memory = test.map, .ip = 0x2000u,
        .owner = &test, .devices = {.memory = x86_core_whp_test_integration_memory}, .ticks_per_second = 10000000u};
    lib_test_assert(x86_core_base_machine_memory_map_install(test.map, &window, 1u, &watch,
        LIB_NULL, &test) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_map_bind(test.map, &test, LIB_NULL, LIB_NULL,
        x86_core_whp_test_integration_read_bank) == LIB_STATUS_OK);
    x86_core_base_machine_memory_freeze_mappings(test.map);
    lib_test_assert(x86_core_base_executor_create(&plan, &test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    lib_test_assert(test.observed_writes == 1u && test.ram[0x8600] == 1u);
    test.bank = test.ram + 0x5000u;
    x86_core_base_machine_memory_map_invalidate(test.map);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    if (!ram) lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    lib_test_assert(test.observed_writes == 2u && test.ram[0x8600] == 4u);
    lib_test_assert(test.writes == (ram ? 0u : 1u) &&
        test.ram[0x5020] == 2u && test.ram[0x2020] == 0u);
    test.bank = LIB_NULL;
    x86_core_base_machine_memory_map_invalidate(test.map);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(test.writes == (ram ? 0u : 1u) &&
        test.ram[0x5020] == 2u && test.ram[0x2020] == 3u);
    lib_test_assert(x86_core_base_executor_destroy(test.executor) == LIB_STATUS_OK);
    x86_core_base_machine_memory_map_destroy(test.map);
}

static void x86_core_whp_test_integration_check_tracked_window(void)
{
    /* Stop on the watch before the store. A native write to the last
     * byte must invalidate the next observation, but only once. */
    static const lib_u8 code[] = {0xc6,0x06,0,0x86,1, 0xc6,0x06,0xff,0x2f,2, 0xf4};
    const lib_u32 start = 0x2000u, bytes = 4096u;
    x86_core_whp_test_integration_fixture test = {0};
    const x86_core_base_machine_memory_device_route window = {
        start, bytes, {x86_core_whp_test_integration_window_read,
            x86_core_whp_test_integration_window_write, x86_core_whp_test_integration_window_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_TRACKED_RAM_OVERLAY, LIB_NULL};
    const x86_core_base_machine_memory_watch watch = {0x8600u, 0x8600u, x86_core_whp_test_integration_observe_write};
    test.map = x86_core_base_machine_memory_map_create(0x10000u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    lib_test_assert(test.map != LIB_NULL);
    test.ram = (lib_u8 *)x86_core_base_machine_memory_map_storage(test.map).backing;
    lib_memory_copy(test.ram, code, sizeof(code));
    lib_u8 *bank = lib_win32_virtual_alloc(LIB_NULL, bytes,
        LIB_WIN32_MEM_RESERVE | LIB_WIN32_MEM_COMMIT, LIB_WIN32_PAGE_READWRITE);
    lib_test_assert(bank != LIB_NULL);
    test.bank = bank;
    const lib_uptr backing = lib_pointer_to_uptr(bank);
    const x86_core_base_plan plan = {.memory = test.map, .owner = &test,
        .devices = {.memory = x86_core_whp_test_integration_memory}, .ticks_per_second = 10000000u};
    lib_test_assert(x86_core_base_machine_memory_map_install(test.map, &window, 1u, &watch,
        LIB_NULL, &test) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_map_bind(test.map, &test, LIB_NULL, LIB_NULL,
        x86_core_whp_test_integration_read_bank) == LIB_STATUS_OK);
    x86_core_base_machine_memory_freeze_mappings(test.map);
    lib_test_assert(x86_core_base_executor_create(&plan, &test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, backing, bytes));
    lib_test_assert(x86_core_whp_take_clean(test.executor, start, backing, bytes));
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(bank[bytes - 1u] == 2u && !test.writes);
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, backing, bytes));
    lib_test_assert(x86_core_whp_take_clean(test.executor, start, backing, bytes));
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, backing, bytes - 1u));
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, backing, bytes * 2u));
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, backing + bytes, bytes));
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, backing, bytes));
    lib_test_assert(x86_core_whp_take_clean(test.executor, start, backing, bytes));
    x86_core_base_machine_memory_map_invalidate(test.map);
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, backing, bytes));
    /* The replacement bank also has an ordinary writable RAM alias. */
    test.bank = test.ram + 0x5000u;
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    const lib_uptr alias = lib_pointer_to_uptr(test.bank);
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, alias, bytes));
    lib_test_assert(!x86_core_whp_take_clean(test.executor, start, alias, bytes));
    lib_test_assert(x86_core_base_executor_destroy(test.executor) == LIB_STATUS_OK);
    x86_core_base_machine_memory_map_destroy(test.map);
    lib_test_assert(lib_win32_virtual_free(bank, 0u, LIB_WIN32_MEM_RELEASE));
}

static void x86_core_whp_test_integration_check_high_memory(void)
{
    /* DS and ES use the same offset. The ROM write requires a refetch
     * from nonzero CS. A word spans two unmapped pages.
     * FS:FFFF then reads the last byte of the seventeenth segment page. */
    static const lib_u8 code[] = {
        0xfa, 0xb8, 0xff, 0xff, 0x8e, 0xc0, 0xb8, 0x00, 0x70, 0x8e, 0xd8,
        0xbe, 0x10, 0x10, 0xbf, 0x10, 0x10, 0xb9, 0x02, 0x00, 0xf3, 0xa6,
        0x89, 0x0e, 0x20, 0x00, 0x26, 0xc7, 0x06, 0x10, 0x00, 0x34, 0x12,
        0x26, 0xa1, 0x0f, 0x20, 0xa3, 0x22, 0x00, 0x8c, 0xc0, 0xa3, 0x24, 0x00,
        0x8e, 0xe0, 0x64, 0xa0, 0xff, 0xff, 0xa2, 0x26, 0x00, 0xf4
    };
    x86_core_whp_test_integration_fixture test = {0};
    lib_u8 image[4096] = {0};
    test.map = x86_core_base_machine_memory_map_create(0x100000u,
        (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, LIB_NULL, LIB_NULL);
    lib_test_assert(test.map != LIB_NULL);
    lib_u8 *ram = (lib_u8 *)x86_core_base_machine_memory_map_storage(test.map).backing;
    const x86_core_base_plan plan = {.memory = test.map, .cs = 0x4000u, .cs_base = 0x40000u,
        .ip = 0x100u, .owner = &test, .devices = {.memory = x86_core_whp_test_integration_high_memory},
        .ticks_per_second = 10000000u};
    lib_memory_copy(ram + 0x40100u, code, sizeof(code));
    ram[0x71010] = 1u;
    ram[0x71011] = 2u;
    ram[0x70020] = 0xffu;
    lib_test_assert(x86_core_base_machine_memory_map_install_rom(test.map, 0x100000u, sizeof(image),
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, image, 0u) == LIB_STATUS_OK);
    x86_core_base_machine_memory_freeze_mappings(test.map);
    lib_test_assert(x86_core_base_executor_create(&plan, &test.executor) == LIB_STATUS_OK);
    for (lib_u32 i = 0u; i < 4u; ++i)
        lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(test.accesses == 5u && test.writes == 1u && ram[0x70026] == 0xf0u);
    lib_test_assert(ram[0x70020] == 0u && ram[0x70022] == 0u && ram[0x70023] == 1u);
    lib_test_assert(ram[0x70024] == 0xffu && ram[0x70025] == 0xffu);
    lib_test_assert(x86_core_base_executor_destroy(test.executor) == LIB_STATUS_OK);
    x86_core_base_machine_memory_map_destroy(test.map);
}

/* Alternate immediate and DX operands. Store EAX after every read to
 * observe both the replacement and the untouched upper portion. */
static void x86_core_whp_test_integration_check_scalar_ports(x86_core_whp_test_integration_fixture *test)
{
    static const lib_u8 code[] = {
        0xba,0x85,0, 0x66,0xb8,0xdd,0xcc,0xbb,0xaa,
        0xe4,0x85, 0x66,0xa3,0,6, 0xee,
        0xed, 0x66,0xa3,4,6, 0xe7,0x85,
        0x66,0xe5,0x85, 0x66,0xa3,8,6, 0x66,0xef, 0xf4
    };
    const lib_u32 expected[] = {0xaabbcc78u, 0xaabb5678u, 0x12345678u};
    lib_memory_copy(test->ram, code, sizeof(code));
    test->pending = LIB_FALSE;
    test->inputs = test->completions = 0u;
    lib_test_assert(x86_core_base_executor_reset(test->executor) == LIB_STATUS_OK);
    for (lib_u32 step = 1u; step <= 6u; ++step) {
        lib_test_assert(x86_core_whp_test_integration_run_once(test->executor) == X86_CORE_BASE_EXIT_TRANSFER);
        lib_test_assert(test->completions == step);
    }
    lib_test_assert(x86_core_whp_test_integration_run_once(test->executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_u32 observed[3];
    lib_memory_copy(observed, test->ram + 0x600u, sizeof(observed));
    for (lib_u32 i = 0u; i < 3u; ++i) lib_test_assert(observed[i] == expected[i]);
}

static void x86_core_whp_test_integration_protected_entry(lib_u8 *ram)
{
    static const lib_u8 setup[] = {
        0x0f,1,0x16,0,3,0x0f,0x20,0xc0,0x0c,1,0x0f,0x22,0xc0,0xea,0x40,0,8,0
    };
    static const lib_u8 table[] = {
        23,0,0x10,3,0,0,
    };
    static const lib_u8 segments[] = {
        0xff,0xff,0,0,0,0x9b,0xcf,0, 0xff,0xff,0,0,0,0x93,0xcf,0
    };
    lib_memory_copy(ram, setup, sizeof(setup));
    lib_memory_copy(ram + 0x300u, table, sizeof(table));
    lib_memory_copy(ram + 0x318u, segments, sizeof(segments));
}

/* Enter the guest through IRETD. VM86 uses a real TSS bitmap for port
 * 85h. The next HLT faults in VM86, so the saved IP distinguishes a
 * rejected IN from an accepted IN followed by that HLT. */
static void x86_core_whp_test_integration_port_environment(lib_u8 *ram, lib_u32 flags, lib_u32 dr7, lib_bool deny)
{
    static const lib_u8 program[] = {
        0xb8,16,0,0,0,0x8e,0xd8,0x8e,0xd0,0x8e,0xc0,
        0x0f,1,0x1d,0x80,6,0,0, /* LIDT */
        0xb0,24,0x0f,0,0xd8, /* LTR AX */
        0xb8,8,0,0,0,0x0f,0x22,0xe0, /* CR4.DE */
        0xa1,0,6,0,0,0x0f,0x23,0xc0, /* DR0 */
        0xa1,4,6,0,0,0x0f,0x23,0xf8, /* DR7 */
        0xbc,0,13,0,0,0xcf
    };
    static const lib_u8 tss[] = {0x80,0,0,5,0,0x89,0,0};
    static const lib_u8 idtr[] = {7,1,0,7,0,0};
    static const lib_u8 handler[] = {
        0x8b,0x1c,0x24, /* saved EIP */
        0x0f,0x21,0xf2, /* DR6 */
        0xb8,16,0,0,0,0x8e,0xd8,
        0x89,0x1d,8,6,0,0,0x89,0x15,12,6,0,0,0xf4
    };
    const lib_u32 frame[] = {0x100u, (flags & 0x20000u) ? 0u : 8u, flags | 2u,
        0xe00u, 0u, 0u, 0u, 0u, 0u};
    const lib_u32 debug[] = {dr7 == 0x401u ? 0x100u : 0x85u, dr7, 0u, 0u};
    const lib_u8 gate[] = {0,9,8,0,0,0x8e,0,0};
    x86_core_whp_test_integration_protected_entry(ram);
    ram[0x300u] = 31u;
    lib_memory_copy(ram + 0x40u, program, sizeof(program));
    lib_memory_copy(ram + 0x328u, tss, sizeof(tss));
    lib_memory_set(ram + 0x500u, 0, 0x81u);
    ram[0x505u] = 15u; /* ESP0 = F00h */
    ram[0x508u] = 16u;
    ram[0x566u] = 0x68u;
    ram[0x578u] = deny ? 0x20u : 0u;
    lib_memory_copy(ram + 0x600u, debug, sizeof(debug));
    lib_memory_copy(ram + 0x680u, idtr, sizeof(idtr));
    lib_memory_copy(ram + 0x708u, gate, sizeof(gate));
    lib_memory_copy(ram + 0x768u, gate, sizeof(gate));
    lib_memory_copy(ram + 0x800u, gate, sizeof(gate));
    ram[0x768u] = 0xffu; /* #GP pops its error code at 8FFh */
    ram[0x769u] = 8u;
    ram[0x8ffu] = 0x58u;
    lib_memory_copy(ram + 0x900u, handler, sizeof(handler));
    lib_memory_copy(ram + 0xd00u, frame, sizeof(frame));
}

static void x86_core_whp_test_integration_check_port_events(x86_core_whp_test_integration_fixture *test)
{
    static const struct {
        lib_u32 flags, dr7, cause;
        lib_bool deny, sti;
    } cases[] = {
        {0x20000u, 0u, 0u, LIB_FALSE, LIB_FALSE}, /* VM86 IOPL 0 */
        {0x23000u, 0u, 0u, LIB_FALSE, LIB_FALSE}, /* VM86 IOPL 3 */
        {0x20000u, 0u, 0u, LIB_TRUE, LIB_FALSE},
        {0x23000u, 0u, 0u, LIB_TRUE, LIB_FALSE},
        {0x10000u, 0x401u, 0u, LIB_FALSE, LIB_FALSE}, /* RF, execution breakpoint */
        {0x300u, 0u, 0x4000u, LIB_FALSE, LIB_FALSE}, /* TF beats IRQ */
        {0u, 0x20401u, 1u, LIB_FALSE, LIB_FALSE}, /* I/O breakpoint */
        {0x100u, 0x20401u, 0x4001u, LIB_FALSE, LIB_FALSE},
        {0u, 0u, 0u, LIB_FALSE, LIB_TRUE} /* STI shadow ends at IN */
    };
    lib_u8 *ram = test->ram;
    for (lib_size i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        x86_core_whp_test_integration_port_environment(ram, cases[i].flags, cases[i].dr7, cases[i].deny);
        const lib_u32 ip = 0x100u + cases[i].sti;
        ram[0x100u] = 0xfbu;
        ram[ip] = 0xe4u;
        ram[ip + 1u] = 0x85u;
        ram[ip + 2u] = 0xf4u;
        test->inputs = test->completions = 0u;
        test->pending = LIB_FALSE;
        lib_test_assert(x86_core_base_executor_reset(test->executor) == LIB_STATUS_OK);
        if (!cases[i].deny) {
            lib_test_assert(x86_core_whp_test_integration_run_once(test->executor) == X86_CORE_BASE_EXIT_TRANSFER);
            x86_core_base_cpu_state state;
            lib_test_assert(x86_core_base_executor_capture_state(test->executor, &state) == LIB_STATUS_OK);
            lib_test_assert(state.eip == ip + 2u && !(state.eflags & 0x10000u));
            test->pending = cases[i].sti || (cases[i].flags & 0x200u);
        }
        lib_test_assert(x86_core_whp_test_integration_run_once(test->executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
        lib_test_assert(test->inputs == !cases[i].deny && test->completions == test->inputs);
        lib_u32 saved[2];
        lib_memory_copy(saved, ram + 0x608u, sizeof(saved));
        if (cases[i].flags & 0x20000u)
            lib_test_assert(saved[0] == ip + (cases[i].deny ? 0u : 2u));
        else if (cases[i].cause) {
            lib_test_assert(saved[0] == ip + 2u);
            lib_test_assert((saved[1] & 0x400fu) == cases[i].cause);
            if (cases[i].flags & 0x200u) lib_test_assert(test->pending);
        } else if (cases[i].sti)
            lib_test_assert(saved[0] == ip + 2u && !test->pending);
        else lib_test_assert(!saved[0]);
    }
}

/* A non-identity destination, flat protected segments and 4 KiB pages.
 * The host changes data between two stores, then changes
 * the displacement in the code page. */
static void x86_core_whp_test_integration_check_copy(x86_core_whp_test_integration_fixture *test)
{
    static const lib_u8 program[] = {
        0xb8,16,0,0,0,0x8e,0xd8,0x8e,0xd0,0x8e,0xc0, /* DS, SS, ES */
        0xb8,0,0x90,0,0,0x0f,0x22,0xd8, /* CR3 */
        0x0f,0x20,0xc0,0x0d,0,0,0,0x80,0x0f,0x22,0xc0,
        0xbc,0,0x0f,0,0,0x0f,0x01,0x1d,0x80,6,0,0,0xfb,0x90, /* ESP, LIDT, STI, NOP */
        0xbd,0,0x50,0,0,0x31,0xf6,0xbb,0,0x70,0,0,0xb9,32,0,0,0,
        0x8a,0x54,0x35,0,0x88,0x13,0x43,0x46,0x49,0x75,0xf5,
        0x89,0x1d,0,6,0,0,0xfa,0xf4
    };
    lib_u8 *ram = test->ram;
    /* IRQ 20h records the destination of the last completed write
     * before INC EBX. IRETD resumes the same 32-transfer workload. */
    static const lib_u8 idtr[] = {7,1,0,7,0,0};
    static const lib_u8 gate[] = {0,9,8,0,0,0x8e,0,0};
    static const lib_u8 handler[] = {0x89,0x1d,0x10,6,0,0,0xcf};
    lib_memory_copy(ram + 0x680u, idtr, sizeof(idtr));
    lib_memory_copy(ram + 0x800u, gate, sizeof(gate));
    lib_memory_copy(ram + 0x900u, handler, sizeof(handler));
    ram[0x610u] = ram[0x611u] = 0u;
    const lib_u32 directory = 0xa023u;
    const lib_u32 pages[] = {0x23,0,0,0,0,0x5023,0,0x2063};
    x86_core_whp_test_integration_protected_entry(ram);
    lib_memory_copy(ram + 0x40u, program, sizeof(program));
    lib_memory_copy(ram + 0x9000u, &directory, sizeof(directory));
    lib_memory_copy(ram + 0xa000u, pages, sizeof(pages));
    for (lib_u32 i = 0u; i < 33u; ++i) ram[0x5000u + i] = (lib_u8)i;
    lib_test_assert(x86_core_base_executor_reset(test->executor) == LIB_STATUS_OK);
    for (lib_u32 i = 0u; i < 32u; ++i) {
        if (i == 2u) ram[0x5002u] = 0xa5u;
        if (i == 7u) ram[0x40u + sizeof(program) - 16u] = 1u;
        if (i == 19u) test->pending = LIB_TRUE;
        lib_test_assert(x86_core_whp_test_integration_run_once(test->executor) == X86_CORE_BASE_EXIT_TRANSFER);
        lib_test_assert(test->copied == i + 1u);
        if (i == 19u) lib_test_assert(!test->pending && ram[0x610u] == 18u && ram[0x611u] == 0x70u);
    }
    lib_test_assert(x86_core_whp_test_integration_run_once(test->executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(ram[0x600u] == 32u && ram[0x601u] == 0x70u);
}

int main(void)
{
    lib_test_assert(x86_core_base_machine_execution_capabilities() ==
        (X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE | X86_CORE_BASE_MACHINE_CAP_SXLV_EXTERNAL_SMI |
            X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK | X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI |
            X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL | X86_CORE_BASE_MACHINE_CAP_LOCAL_APIC));
    /* Set AX=42, store x87 1+1, OUT AX, LGDT, enable PE and jump to 8:40. */
    static const lib_u8 real[] = {
        0xb8,0x29,0,0x40,0xdb,0xe3,0xd9,0xe8,0xd9,0xe8,0xde,0xc1,0xdb,0x1e,0,2,
        0xe7,0x80,0x0f,1,0x16,0,3,0x0f,0x20,0xc0,0x0c,1,0x0f,0x22,0xc0,0xea,0x40,0,8,0
    };
    static const lib_u8 gdtr[] = {15,0,0x10,3,0,0};
    static const lib_u8 code[] = {0xff,0xff,0,0,0,0x9b,0,0};
    /* Protected-mode IN AL must retain all other EAX bytes. */
    static const lib_u8 protected_code[] = {
        0x66,0xb8,0x78,0x56,0x34,0x12,0xe4,0x81,0x66,0xa3,4,2,0xf4
    };
    /* Read FFFF:0510 through the selected alias and save AL at 0600. */
    static const lib_u8 alias[] = {
        0xb8,0xff,0xff,0x8e,0xc0,0x26,0xa0,0x10,0x05,0xa2,0,6,0xf4
    };
    static const lib_u8 mmio[] = {0xa1,0,0x20,0x40,0xa3,0,0x20,0xf4};
    /* Keep IRQ pending across 64 watched writes. STI shadow ends after
     * NOP. Vector 20h stores a marker, then IRET. */
    static const lib_u8 enable[] = {
        0xbc,0,8,0xb9,64,0,0xc6,6,0,0x86,0x17,0xe2,0xf9,0xfb,0x90,0xf4
    };
    /* IRET resumes at INC. Copy the device byte from the shared page. */
    static const lib_u8 sleep[] = {
        0xbc,0,8,0xfb,0x90,0xf4,0xfe,6,0,4,0xa0,1,4,0xa2,2,4,0xf4
    };
    static const lib_u8 handler[] = {0xc6,0x06,0,0x04,0x55,0xcf};
    /* REP OUTSB must consume one byte per transfer and observe intervening writes. */
    static const lib_u8 string_io[] = {0xba,0x83,0,0xbe,0,7,0xb9,3,0,0xf3,0x6e,0xf4};
    /* Store the original ROM byte in direct RAM and then in watched RAM. */
    static const lib_u8 rom[4096] = {0x3cu};
    static const lib_u8 rom_access[] = {
        0xc6,0x06,0,0x40,0x99,0xa0,0,0x40,0xa2,0,0x06,0xa2,0,0x86,0xf4
    };
    static const lib_u8 handoff[] = {0xe6,0x82,0xeb,0xfe};
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(0x101000u,
        (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, LIB_NULL, LIB_NULL);
    lib_test_assert(map != LIB_NULL);
    x86_core_whp_test_integration_fixture test = {.map = map};
    const x86_core_base_machine_memory_device_route device = {
        0x3000u, 4096u, {x86_core_whp_test_integration_read_device, x86_core_whp_test_integration_write_device, x86_core_whp_test_integration_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL};
    const x86_core_base_machine_memory_watch watch = {0x8600u, 0x8600u, x86_core_whp_test_integration_observe_write};
    lib_test_assert(x86_core_base_machine_memory_map_install(map, &device, 1u,
        &watch, LIB_NULL, &test) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_map_bind(map, &test, LIB_NULL, LIB_NULL,
        x86_core_whp_test_integration_read_bank) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_map_install_rom(map, 0x4000u, sizeof(rom),
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, rom, 0u) == LIB_STATUS_OK);
    x86_core_base_machine_memory_freeze_mappings(map);
    x86_core_base_region region = x86_core_base_machine_memory_map_page(map, 0u);
    lib_u8 *ram = (lib_u8 *)x86_core_base_machine_memory_map_storage(map).backing;
    lib_test_assert(region.backing == lib_pointer_to_uptr(ram) &&
        region.bytes == 4096u && region.writable);
    test.ram = ram;
    x86_core_base_plan plan = {.memory = map, .owner = &test,
        .ports = {x86_core_whp_test_integration_transfer, x86_core_whp_test_integration_complete}, .devices = {x86_core_whp_test_integration_memory, x86_core_whp_test_integration_pending, x86_core_whp_test_integration_acknowledge},
        .ticks_per_second = 10000000u};
    lib_u32 result[2];
    lib_base_sync_task *worker;
    x86_core_base_exit reason;

    const x86_core_base_machine_port_route routes[] = {
        {.address = 0x80u, .write = x86_core_whp_test_integration_write_port, .owner = &test},
        {.address = 0x81u, .read = x86_core_whp_test_integration_read_port, .owner = &test},
        {.address = 0x82u, .write = x86_core_whp_test_integration_write_port, .owner = &test},
        {.address = 0x83u, .write = x86_core_whp_test_integration_write_port, .owner = &test},
        {.address = 0x84u, .read = x86_core_whp_test_integration_read_port, .owner = &test}
    };

    test.ports = x86_core_base_machine_port_map_create();
    lib_test_assert(test.ports != LIB_NULL);
    lib_test_assert(x86_core_base_machine_port_map_install(test.ports, routes,
        sizeof(routes) / sizeof(routes[0])) == LIB_STATUS_OK);
    lib_memory_copy(ram, real, sizeof(real));
    lib_memory_copy(ram + 0x300, gdtr, sizeof(gdtr));
    lib_memory_copy(ram + 0x318, code, sizeof(code));
    lib_memory_copy(ram + 0x40, protected_code, sizeof(protected_code));
    plan.ports.complete = LIB_NULL;
    lib_test_assert(x86_core_base_executor_create(&plan, &test.executor) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(test.executor == LIB_NULL);
    plan.ports.complete = x86_core_whp_test_integration_complete;
    plan.devices.interrupt_pending = LIB_NULL;
    lib_test_assert(x86_core_base_executor_create(&plan, &test.executor) == LIB_STATUS_INVALID_ARGUMENT);
    plan.devices.interrupt_pending = x86_core_whp_test_integration_pending;
    lib_test_assert(x86_core_base_executor_create(&plan, &test.executor) == LIB_STATUS_OK);
    for (lib_u32 i = 0u; i < 2u; ++i) {
        reason = x86_core_whp_test_integration_run_once(test.executor);
        lib_test_assert(reason == X86_CORE_BASE_EXIT_TRANSFER && test.completions == i + 1u);
    }
    reason = x86_core_whp_test_integration_run_once(test.executor);
    lib_test_assert(reason == X86_CORE_BASE_EXIT_HALT_MASKED && test.writes == 1u);
    lib_u32 fpu_value;
    lib_test_assert(x86_core_base_machine_memory_read_physical(map, 0x200u,
        lib_pointer_to_uptr(&fpu_value), sizeof(fpu_value), LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(fpu_value == 2u);
    lib_memory_copy(result, ram + 0x200, sizeof(result));
    lib_test_assert(result[0] == 2u && result[1] == 0x12345634u);

    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    x86_core_whp_test_integration_expect_rejection(test.executor);
    lib_test_assert(test.writes == 2u && test.completions == 2u);

    /* Withdraw a live mapping between runs. The same instruction stream
     * must now reach the device without touching the old backing. */
    lib_u32 old_start;
    lib_size old_bytes;
    x86_core_base_region window = x86_core_base_machine_memory_map_page(map, 0x2000u);
    lib_test_assert(window.writable && window.backing == lib_pointer_to_uptr(ram + 0x2000u));
    lib_memory_copy(ram, mmio, sizeof(mmio));
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    ram[0x2000u] = 17u;
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(test.accesses == 0u && ram[0x2000u] == 18u);
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_map_move(map, &test, 0x2000u, 4096u,
        &old_start, &old_bytes) == LIB_STATUS_OK);
    lib_test_assert(old_start == 0x3000u && old_bytes == 4096u);
    window = x86_core_base_machine_memory_map_page(map, 0x2000u);
    lib_test_assert(window.backing == 0u && !window.writable);
    for (lib_u32 i = 0u; i < 2u; ++i) {
        reason = x86_core_whp_test_integration_run_once(test.executor);
        lib_test_assert(reason == X86_CORE_BASE_EXIT_TRANSFER && test.accesses == i + 1u);
    }
    reason = x86_core_whp_test_integration_run_once(test.executor);
    lib_test_assert(reason == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    x86_core_whp_test_integration_expect_rejection(test.executor);
    lib_test_assert(test.accesses == 3u && ram[0x2000u] == 18u);

    /* Same GPA and length, different read-only bank between VP exits. */
    static const lib_u8 bank_read[] = {
        0xa0,0,0x20,0xa2,0,6,0xf4
    };
    lib_memory_copy(ram, bank_read, sizeof(bank_read));
    ram[0x5000] = 0x31u;
    ram[0x6000] = 0x42u;
    test.bank = ram + 0x5000;
    x86_core_base_machine_memory_map_invalidate(map);
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(ram[0x600] == 0x31u);
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    test.bank = ram + 0x6000;
    x86_core_base_machine_memory_map_invalidate(map);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_test_assert(ram[0x600] == 0x42u);
    test.bank = LIB_NULL;
    x86_core_base_machine_memory_map_invalidate(map);

    window = x86_core_base_machine_memory_map_page(map, 0x4000u);
    lib_test_assert(window.backing != 0u && !window.writable);
    lib_memory_copy(ram, rom_access, sizeof(rom_access));
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    lib_test_assert(ram[0x600] == rom[0] && ram[0x4000] == 0u);
    lib_test_assert(ram[0x8600] == rom[0] && test.observed_writes == 1u);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);

    lib_memory_copy(ram, enable, sizeof(enable));
    lib_memory_copy(ram + 0x100, handler, sizeof(handler));
    ram[0x81] = 1u;
    test.pending = LIB_TRUE;
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
    lib_test_assert(test.observed_writes == 2u && test.acknowledgements == 0u);
    /* Recreate the VP while the old window request is outstanding. */
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    for (lib_u32 k = 0u; k < 64u; ++k) {
        lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
        lib_test_assert(test.acknowledgements == 0u && test.observed_writes == k + 3u);
    }
    lib_test_assert(ram[0x8600] == 0x17u);
    reason = x86_core_whp_test_integration_run_once(test.executor);
    lib_test_assert(reason == X86_CORE_BASE_EXIT_INTERRUPT_WINDOW && test.acknowledgements == 0u);
    reason = x86_core_whp_test_integration_run_once(test.executor);
    lib_test_assert(reason == X86_CORE_BASE_EXIT_HALT && test.acknowledgements == 1u);
    lib_test_assert(ram[0x400] == 0x55u);

    lib_memory_copy(ram, sleep, sizeof(sleep));
    ram[0x400] = 0u;
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    reason = x86_core_whp_test_integration_run_once(test.executor);
    lib_test_assert(reason == X86_CORE_BASE_EXIT_HALT && ram[0x400] == 0u);
    x86_core_base_cpu_state halted;
    lib_test_assert(x86_core_base_executor_capture_state(test.executor, &halted) == LIB_STATUS_OK);
    lib_test_assert(halted.halted && halted.eip == 6u && (halted.eflags & 0x200u));
    const lib_u8 device_byte = 0xabu;
    lib_test_assert(x86_core_base_machine_memory_write_physical(map, 0x401u,
        lib_pointer_to_uptr(&device_byte), 1u, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_executor_run(test.executor, 1000u, &test.result) == LIB_STATUS_OK);
    lib_test_assert(test.result.reason == X86_CORE_BASE_EXIT_HALT && test.result.service_ticks == 0u);
    lib_test_assert(test.acknowledgements == 1u && ram[0x400] == 0u && ram[0x402] == 0u);
    test.pending = LIB_TRUE;
    reason = x86_core_whp_test_integration_run_once(test.executor);
    lib_test_assert(reason == X86_CORE_BASE_EXIT_HALT && test.acknowledgements == 2u);
    lib_test_assert(ram[0x400] == 0x56u && ram[0x402] == device_byte);
    lib_test_assert(x86_core_base_executor_capture_state(test.executor, &halted) == LIB_STATUS_OK);
    lib_test_assert(halted.halted && halted.eip == sizeof(sleep));

    lib_memory_copy(ram, alias, sizeof(alias));
    ram[0x500] = 0x5au;
    ram[0x100500] = 0xabu;
    for (lib_u32 page = 0u; page < 2u; ++page) {
        x86_core_base_machine_memory_map_set_mask(map, page == 0u ? 0x100000u : 0u);
        region = x86_core_base_machine_memory_map_page(map, 0x100000u);
        lib_test_assert(region.backing == lib_pointer_to_uptr(ram + page * 0x100000u));
        lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
        reason = x86_core_whp_test_integration_run_once(test.executor);
        lib_test_assert(reason == X86_CORE_BASE_EXIT_HALT_MASKED && ram[0x600] == ram[page * 0x100000u + 0x500]);
    }

    lib_memory_copy(ram, handoff, sizeof(handoff));
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &test.entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &test.release) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(x86_core_whp_test_integration_run, &test, &worker) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(test.entered, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(x86_core_base_executor_cancel(test.executor) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(test.release) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_destroy(worker) == LIB_STATUS_OK);
    lib_test_assert(test.status == LIB_STATUS_OK && test.result.reason == X86_CORE_BASE_EXIT_CANCELLED);
    lib_test_assert(test.completions == 3u);

    /* Re-enter the compute-only loop and kick a running VP. */
    lib_test_assert(lib_base_sync_task_create(x86_core_whp_test_integration_run, &test, &worker) == LIB_STATUS_OK);
    lib_base_sync_sleep_milliseconds(10u);
    lib_test_assert(x86_core_base_executor_cancel(test.executor) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_destroy(worker) == LIB_STATUS_OK);
    lib_test_assert(test.status == LIB_STATUS_OK && test.result.reason == X86_CORE_BASE_EXIT_CANCELLED);
    lib_test_assert(test.completions == 3u);
    lib_base_sync_event_destroy(test.release);
    lib_base_sync_event_destroy(test.entered);

    lib_memory_copy(ram, string_io, sizeof(string_io));
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    test.completions = 0u;
    test.reject_at = 3u;
    ram[0x700] = 42u;
    reason = x86_core_whp_test_integration_run_once(test.executor);
    lib_test_assert(reason == X86_CORE_BASE_EXIT_TRANSFER && test.string_bytes == 3u);
    reason = x86_core_whp_test_integration_run_once(test.executor);
    lib_test_assert(reason == X86_CORE_BASE_EXIT_HALT_MASKED && test.completions == 3u);

    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    test.completions = 0u;
    test.string_bytes = 0u;
    test.reject_at = 1u;
    x86_core_whp_test_integration_expect_rejection(test.executor);
    lib_test_assert(test.string_bytes == 1u && test.completions == 1u);

    /* An accepted INS releases its port once even on failed writeback. */
    const lib_u8 inputs[] = {0xba,0x84,0,0x66,0xbf,0,7,0xab,0x12,0x66,0xb9,3,0,0xef,0x34,
        0xf3,0x6c,0x66,0x89,0x3e,0,8,0x66,0x89,0x0e,4,8,0xf4};
    const lib_u8 wide[] = {0xba,0x84,0,0x66,0xbf,0,7,0,0,0x66,0xb9,3,0,0,0,0x67,0xf3,0x6c,0xf4};
    for (lib_u32 pass = 0u; pass < 4u; ++pass) {
        if (pass < 2u) lib_memory_copy(ram, inputs, sizeof(inputs));
        else lib_memory_copy(ram, wide, sizeof(wide));
        lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
        lib_memory_set(ram + 0x700u, 0, 3u);
        test.inputs = test.completions = 0u;
        test.reject_at = (pass & 1u) ? 0u : 2u;
        if (test.reject_at) {
            x86_core_whp_test_integration_expect_rejection(test.executor);
            lib_test_assert(test.inputs == 2u && test.completions == 2u && ram[0x702u] == 0u);
        } else {
            lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER);
            lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
            lib_test_assert(test.inputs == 3u && test.completions == 3u);
            if (pass < 2u) {
                lib_memory_copy(result, ram + 0x800u, sizeof(result));
                lib_test_assert(result[0] == 0x12ab0703u && result[1] == 0x34ef0000u);
            }
        }
    }

    /* Real REP MOVSB must preserve byte order and all three cursors. */
    static const lib_u8 copy[] = {
        0xbe,0,5,0xbf,0,0x20,0xb9,3,0,0xf3,0xa4,
        0x89,0x0e,0,6,0x89,0x36,2,6,0x89,0x3e,4,6,0xf4
    };
    lib_memory_copy(ram, copy, sizeof(copy));
    for (lib_u8 i = 0u; i < 3u; ++i) ram[0x500u + i] = 0x60u + i;
    test.moving = LIB_TRUE;
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER && test.moved == 3u);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    static const lib_u8 cursors[] = {0,0,3,5,3,0x20};
    lib_test_assert(!lib_memory_compare(ram + 0x600u, cursors, sizeof(cursors)));
    static const lib_u8 fill[] = {
        0xb8,0x34,0x12,0xbf,0xfc,0x2f,0xb9,3,0,0xf3,0xab,
        0x89,0x0e,0,6,0x89,0x3e,2,6,0xf4
    };
    lib_memory_copy(ram, fill, sizeof(fill));
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER && test.filled == 2u);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    static const lib_u8 end[] = {0,0,2,0x30};
    lib_test_assert(!lib_memory_compare(ram + 0x600u, end, sizeof(end)) &&
        ram[0x3000u] == 0x34u && ram[0x3001u] == 0x12u);
    /* VM86 crosses the same boundary with user ES. The following
     * privileged HLT reports its IP via the real #GP handler. */
    x86_core_whp_test_integration_port_environment(ram, 0x23000u, 0u, LIB_FALSE);
    lib_memory_copy(ram + 0x100u, fill, sizeof(fill));
    test.filled = 0u;
    ram[0x3000u] = 0u;
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER && test.filled == 2u);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    lib_u32 saved_ip;
    lib_memory_copy(&saved_ip, ram + 0x608u, sizeof(saved_ip));
    lib_test_assert(saved_ip == 0x100u + sizeof(fill) - 1u && ram[0x3000u] == 0x34u);
    /* Protected-mode 80 x 25 text clear in one REP STOSD. */
    static const lib_u8 text_fill[] = {
        0xb8,16,0,0,0,0x8e,0xc0,0xb8,0x20,7,0x20,7,
        0xbf,0,0x20,0,0,0xb9,0xe8,3,0,0,0xf3,0xab,0xf4
    };
    x86_core_whp_test_integration_protected_entry(ram);
    lib_memory_copy(ram + 0x40u, text_fill, sizeof(text_fill));
    test.filled = 0u;
    lib_test_assert(x86_core_base_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_TRANSFER && test.filled == 1000u);
    lib_test_assert(x86_core_whp_test_integration_run_once(test.executor) == X86_CORE_BASE_EXIT_HALT_MASKED);
    test.moving = LIB_FALSE;
    x86_core_whp_test_integration_check_scalar_ports(&test);
    x86_core_whp_test_integration_check_port_events(&test);
    test.copying = LIB_TRUE;
    test.pending = LIB_FALSE;
    x86_core_whp_test_integration_check_copy(&test);
    lib_test_assert(x86_core_base_executor_destroy(test.executor) == LIB_STATUS_OK);
    x86_core_whp_test_integration_check_reset_and_wake();
    x86_core_whp_test_integration_check_high_memory();
    x86_core_whp_test_integration_check_cpu_window(LIB_FALSE);
    x86_core_whp_test_integration_check_cpu_window(LIB_TRUE);
    x86_core_whp_test_integration_check_tracked_window();
    x86_core_base_machine_port_map_destroy(test.ports);
    x86_core_base_machine_memory_map_destroy(map);
    x86_core_whp_test_integration_check_parity();
    return 0;
}
