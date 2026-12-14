#include "x86-core-base/machine/memory_map_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/test.h"
#include "lib/types/win32/memory.h"
#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/port_map_interface.h"

typedef struct fixture {
    x86_core_executor *executor;
    x86_core_port_map *ports;
    base_sync_event *entered;
    base_sync_event *release;
    lib_u8 *ram;
    lib_u32 string_bytes;
    lib_u32 reject_at;
    lib_u32 accesses;
    lib_u32 acknowledgements;
    lib_bool pending;
    lib_u32 writes;
    lib_u32 completions;
    lib_status status;
    x86_core_exit reason;
} fixture;

static lib_status transfer(void *owner, lib_u16 port, lib_u8 width,
    lib_bool write, lib_u32 *value)
{
    fixture *test = owner;
    if (write) return x86_core_port_map_write(test->ports, port, width, *value);
    lib_test_assert(width == 1u);
    return x86_core_port_map_read(test->ports, port, width, 7u, value);
}

static lib_status read_port(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    fixture *test = owner;
    lib_test_assert(test->completions == 1u && port == 0x81u && tick == 7u);
    *value = 0x1234u;
    return LIB_STATUS_OK;
}

static lib_status write_port(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    fixture *test = owner;
    if (port == 0x83u) {
        lib_test_assert(width == 1u && value == 42u + test->string_bytes);
        if (test->string_bytes == test->reject_at) return LIB_STATUS_LIMIT_EXCEEDED;
        ++test->string_bytes;
        return LIB_STATUS_OK;
    }
    if (port == 0x82u) {
        lib_test_assert(base_sync_event_signal(test->entered) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_wait(test->release, 5000u) == BASE_SYNC_WAIT_SIGNALED);
        return LIB_STATUS_OK;
    }
    lib_test_assert(port == 0x80u && width == 2u && value == 42u);
    return ++test->writes == 1u ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
}

static void complete(void *owner, lib_u16 port, lib_u8 width, lib_bool write)
{
    fixture *test = owner;
    if (port == 0x83u) {
        lib_test_assert(width == 1u && write && test->string_bytes == test->completions + 1u);
        test->ram[0x700u + test->string_bytes] = (lib_u8)(42u + test->string_bytes);
        ++test->completions;
        return;
    }
    lib_test_assert(port == 0x80u + test->completions);
    lib_test_assert(width == (port == 0x80u ? 2u : 1u));
    lib_test_assert(write == (port != 0x81u));
    ++test->completions;
}

static lib_status memory(void *owner, lib_u32 address, lib_u8 bytes,
    lib_bool write, lib_u8 *data)
{
    fixture *test = owner;
    if (address >= 0x700u && address < 0x703u) {
        lib_test_assert(bytes == 1u && !write);
        *data = test->ram[address];
        return LIB_STATUS_OK;
    }
    lib_test_assert(address == 0x2000u && bytes == 2u);
    ++test->accesses;
    if (test->accesses == 3u) return LIB_STATUS_LIMIT_EXCEEDED;
    if (write) {
        lib_test_assert(test->accesses == 2u && data[0] == 43u && data[1] == 1u);
    } else {
        lib_test_assert(test->accesses == 1u);
        data[0] = 42u;
        data[1] = 1u;
    }
    return LIB_STATUS_OK;
}

static lib_bool pending(void *owner)
{
    return ((fixture *)owner)->pending;
}

static lib_status acknowledge(void *owner, lib_u8 *vector)
{
    fixture *test = owner;
    lib_test_assert(test->pending);
    test->pending = LIB_FALSE;
    ++test->acknowledgements;
    *vector = 0x20u;
    return LIB_STATUS_OK;
}

static void run(void *owner, const base_sync_task *task)
{
    fixture *test = owner;
    (void)task;
    do {
        test->status = x86_core_executor_run(test->executor, &test->reason);
    } while (test->status == LIB_STATUS_OK && test->reason == X86_CORE_EXIT_TRANSFER);
}

static x86_core_exit run_once(x86_core_executor *executor)
{
    x86_core_exit reason;
    lib_test_assert(x86_core_executor_run(executor, &reason) == LIB_STATUS_OK);
    return reason;
}

static void expect_rejection(x86_core_executor *executor)
{
    x86_core_exit reason;
    lib_test_assert(x86_core_executor_run(executor, &reason) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(x86_core_executor_run(executor, &reason) == LIB_STATUS_INVALID_STATE);
}

int main(void)
{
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
    /* STI shadow ends after NOP. Vector 20h stores a marker, then IRET. */
    static const lib_u8 enable[] = {0xbc,0,0x08,0xfb,0x90,0xf4};
    /* No interrupt pending on entry. An IRQ after HLT must resume at INC. */
    static const lib_u8 sleep[] = {0xbc,0,8,0xfb,0x90,0xf4,0xfe,6,0,4,0xf4};
    static const lib_u8 handler[] = {0xc6,0x06,0,0x04,0x55,0xcf};
    /* REP OUTSB must consume one byte per transfer and observe intervening writes. */
    static const lib_u8 string_io[] = {0xba,0x83,0,0xbe,0,7,0xb9,3,0,0xf3,0x6e,0xf4};
    static const lib_u8 handoff[] = {0xe6,0x82,0xeb,0xfe};
    x86_core_memory_map *map = x86_core_memory_map_create(8192u,
        (x86_core_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    lib_test_assert(map != LIB_NULL);
    x86_core_region region = x86_core_memory_map_storage(map);
    lib_u8 *ram = (lib_u8 *)region.backing;
    lib_test_assert(region.bytes == 8192u && x86_core_region_valid(&region));
    region.bytes = 4096u;
    fixture test = {.ram = ram};
    x86_core_plan plan = {&region, 1u, 0u, 0u, &test, {transfer, complete},
        {memory, pending, acknowledge}};
    lib_u32 result[2];
    base_sync_task *worker;
    x86_core_exit reason;

    const x86_core_machine_port_route routes[] = {
        {.address = 0x80u, .write = write_port, .owner = &test},
        {.address = 0x81u, .read = read_port, .owner = &test},
        {.address = 0x82u, .write = write_port, .owner = &test},
        {.address = 0x83u, .write = write_port, .owner = &test}
    };

    test.ports = x86_core_port_map_create();
    lib_test_assert(test.ports != LIB_NULL);
    lib_test_assert(x86_core_port_map_install(test.ports, routes,
        sizeof(routes) / sizeof(routes[0])) == LIB_STATUS_OK);
    lib_memory_copy(ram, real, sizeof(real));
    lib_memory_copy(ram + 0x300, gdtr, sizeof(gdtr));
    lib_memory_copy(ram + 0x318, code, sizeof(code));
    lib_memory_copy(ram + 0x40, protected_code, sizeof(protected_code));
    plan.ports.complete = LIB_NULL;
    lib_test_assert(x86_core_executor_create(&plan, &test.executor) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(test.executor == LIB_NULL);
    plan.ports.complete = complete;
    plan.devices.interrupt_pending = LIB_NULL;
    lib_test_assert(x86_core_executor_create(&plan, &test.executor) == LIB_STATUS_INVALID_ARGUMENT);
    plan.devices.interrupt_pending = pending;
    lib_test_assert(x86_core_executor_create(&plan, &test.executor) == LIB_STATUS_OK);
    for (lib_u32 i = 0u; i < 2u; ++i) {
        reason = run_once(test.executor);
        lib_test_assert(reason == X86_CORE_EXIT_TRANSFER && test.completions == i + 1u);
    }
    reason = run_once(test.executor);
    lib_test_assert(reason == X86_CORE_EXIT_HALT && test.writes == 1u);
    lib_u32 fpu_value;
    lib_test_assert(x86_core_machine_memory_read_physical(map, 0x200u,
        lib_pointer_to_uptr(&fpu_value), sizeof(fpu_value), LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(fpu_value == 2u);
    lib_memory_copy(result, ram + 0x200, sizeof(result));
    lib_test_assert(result[0] == 2u && result[1] == 0x12345634u);

    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    expect_rejection(test.executor);
    lib_test_assert(test.writes == 2u && test.completions == 2u);

    /* Withdraw a live mapping between runs. The same instruction stream
     * must now reach the device without touching the old backing. */
    x86_core_region window = {0x2000u, 4096u, lib_pointer_to_uptr(ram + 4096u), LIB_TRUE};
    lib_memory_copy(ram, mmio, sizeof(mmio));
    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_executor_map(test.executor, &window) == LIB_STATUS_OK);
    ram[4096u] = 17u;
    lib_test_assert(run_once(test.executor) == X86_CORE_EXIT_HALT);
    lib_test_assert(test.accesses == 0u && ram[4096u] == 18u);
    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    window.backing = 0u;
    lib_test_assert(x86_core_executor_map(test.executor, &window) == LIB_STATUS_INVALID_ARGUMENT);
    window.writable = LIB_FALSE;
    lib_test_assert(x86_core_executor_map(test.executor, &window) == LIB_STATUS_OK);
    for (lib_u32 i = 0u; i < 2u; ++i) {
        reason = run_once(test.executor);
        lib_test_assert(reason == X86_CORE_EXIT_TRANSFER && test.accesses == i + 1u);
    }
    reason = run_once(test.executor);
    lib_test_assert(reason == X86_CORE_EXIT_HALT);
    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    expect_rejection(test.executor);
    lib_test_assert(test.accesses == 3u && ram[4096u] == 18u);

    lib_memory_copy(ram, enable, sizeof(enable));
    lib_memory_copy(ram + 0x100, handler, sizeof(handler));
    ram[0x81] = 1u;
    test.pending = LIB_TRUE;
    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    reason = run_once(test.executor);
    lib_test_assert(reason == X86_CORE_EXIT_INTERRUPT_WINDOW && test.acknowledgements == 0u);
    reason = run_once(test.executor);
    lib_test_assert(reason == X86_CORE_EXIT_HALT && test.acknowledgements == 1u);
    lib_test_assert(ram[0x400] == 0x55u);

    lib_memory_copy(ram, sleep, sizeof(sleep));
    ram[0x400] = 0u;
    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    reason = run_once(test.executor);
    lib_test_assert(reason == X86_CORE_EXIT_HALT && ram[0x400] == 0u);
    test.pending = LIB_TRUE;
    reason = run_once(test.executor);
    lib_test_assert(reason == X86_CORE_EXIT_HALT && test.acknowledgements == 2u);
    lib_test_assert(ram[0x400] == 0x56u);

    lib_memory_copy(ram, alias, sizeof(alias));
    region.address = 0x100000u;
    ram[0x500] = 0x5au;
    ram[0x1500] = 0xabu;
    for (lib_u32 page = 0u; page < 2u; ++page) {
        region.backing = lib_pointer_to_uptr(ram + page * 4096u);
        lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
        lib_test_assert(x86_core_executor_map(test.executor, &region) == LIB_STATUS_OK);
        reason = run_once(test.executor);
        lib_test_assert(reason == X86_CORE_EXIT_HALT && ram[0x600] == ram[page * 4096u + 0x500]);
    }

    lib_memory_copy(ram, handoff, sizeof(handoff));
    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &test.entered) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &test.release) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_create(run, &test, &worker) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(test.entered, 5000u) == BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(x86_core_executor_cancel(test.executor) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_signal(test.release) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_destroy(worker) == LIB_STATUS_OK);
    lib_test_assert(test.status == LIB_STATUS_OK && test.reason == X86_CORE_EXIT_CANCELLED);
    lib_test_assert(test.completions == 3u);

    /* Re-enter the compute-only loop and kick a running VP. */
    lib_test_assert(base_sync_task_create(run, &test, &worker) == LIB_STATUS_OK);
    base_sync_sleep_milliseconds(10u);
    lib_test_assert(x86_core_executor_cancel(test.executor) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_destroy(worker) == LIB_STATUS_OK);
    lib_test_assert(test.status == LIB_STATUS_OK && test.reason == X86_CORE_EXIT_CANCELLED);
    lib_test_assert(test.completions == 3u);
    base_sync_event_destroy(test.release);
    base_sync_event_destroy(test.entered);

    lib_memory_copy(ram, string_io, sizeof(string_io));
    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    test.completions = 0u;
    test.reject_at = 3u;
    ram[0x700] = 42u;
    reason = run_once(test.executor);
    lib_test_assert(reason == X86_CORE_EXIT_TRANSFER && test.string_bytes == 3u);
    reason = run_once(test.executor);
    lib_test_assert(reason == X86_CORE_EXIT_HALT && test.completions == 3u);

    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    test.completions = 0u;
    test.string_bytes = 0u;
    test.reject_at = 1u;
    expect_rejection(test.executor);
    lib_test_assert(test.string_bytes == 1u && test.completions == 1u);

    lib_test_assert(x86_core_executor_destroy(test.executor) == LIB_STATUS_OK);
    x86_core_port_map_destroy(test.ports);
    x86_core_memory_map_destroy(map);
    return 0;
}
