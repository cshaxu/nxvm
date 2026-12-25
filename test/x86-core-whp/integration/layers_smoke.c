#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/win32/clock_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include <winhvplatform.h>

/* Each program starts at 0000:0100 with CLI, CLD and ends in HLT.
 * No firmware, external input or wall-time assertion. */
enum x86_core_whp_test_integration_workload { X86_CORE_WHP_TEST_INTEGRATION_INTEGER, X86_CORE_WHP_TEST_INTEGRATION_SEQUENTIAL, X86_CORE_WHP_TEST_INTEGRATION_RANDOM_RAM, X86_CORE_WHP_TEST_INTEGRATION_PAGED, X86_CORE_WHP_TEST_INTEGRATION_LINEAR, X86_CORE_WHP_TEST_INTEGRATION_PORTS, X86_CORE_WHP_TEST_INTEGRATION_STRINGS, X86_CORE_WHP_TEST_INTEGRATION_MMIO, X86_CORE_WHP_TEST_INTEGRATION_REMAP, X86_CORE_WHP_TEST_INTEGRATION_IRQ, X86_CORE_WHP_TEST_INTEGRATION_LOAD_WORDS };
enum x86_core_whp_test_integration_layer { X86_CORE_WHP_TEST_INTEGRATION_RAW, X86_CORE_WHP_TEST_INTEGRATION_EXECUTOR, X86_CORE_WHP_TEST_INTEGRATION_MACHINE, X86_CORE_WHP_TEST_INTEGRATION_BOARD };

typedef struct x86_core_whp_test_integration_sample {
    x86_core_base_machine_memory_map *map;
    lib_u32 reads;
    lib_u32 writes;
    lib_u32 completed;
    lib_u32 stores;
    lib_u64 setup;
    lib_u64 elapsed;
    lib_u32 edges;
    lib_bool released;
    lib_bool armed;
    lib_bool pending;
    lib_u32 acknowledged;
} x86_core_whp_test_integration_sample;

static lib_u64 x86_core_whp_test_integration_counter(void)
{
    lib_win32_counter value;
    lib_test_assert(lib_win32_query_performance_counter(&value));
    return (lib_u64)value.QuadPart;
}

static void x86_core_whp_test_integration_prepare(lib_u8 *ram, enum x86_core_whp_test_integration_workload work)
{
    static const lib_u8 programs[][96] = {
        /* EAX += 7 for 2^23 iterations. */
        {0xfa,0xfc,0x66,0x31,0xc0,0x66,0xb9,0,0,0x80,0,0x66,0x83,0xc0,7,0x66,
            0x49,0x75,0xf8,0x66,0xa3,0,8,0xf4},
        /* Increment 8192 words 128 times in sequential or permuted order.
         * The second index follows i = (109*i + 37) mod 8192. */
        {0xfa,0xfc,0xbb,0,0x40,0x66,0xb9,0,0,0x10,0,0xff,7,0x83,0xc3,2,0x81,
            0xe3,0xff,0x3f,0x81,0xcb,0,0x40,0x66,0x49,0x75,0xef,0xf4},
        {0xfa,0xfc,0xbb,0,0x40,0x66,0xb9,0,0,0x10,0,0xff,7,0x6b,0xdb,0x6d,
            0x83,0xc3,0x4a,0x81,0xe3,0xff,0x3f,0x81,0xcb,0,0x40,0x66,0x49,0x75,0xec,0xf4},
        /* LGDT, CR3, enable PE and PG, far jump to 32-bit CS, load DS.
         * Increment the dword at linear 4000h through a nonidentity PTE. */
        {0xfa,0xfc,0x0f,1,0x16,0x21,1,0x66,0xb8,0,0x10,0,0,0x0f,0x22,0xd8,
            0x0f,0x20,0xc0,0x66,0x0d,1,0,0,0x80,0x0f,0x22,0xc0,0xea,0x3f,1,8,0,
            23,0,0x27,1,0,0,0,0,0,0,0,0,0,0,0xff,0xff,0,0,0,0x9b,0xcf,0,
            0xff,0xff,0,0,0,0x93,0xcf,0,0x66,0xb8,16,0,0x8e,0xd8,0xb9,0,0,0x10,0,
            0xff,5,0,0x40,0,0,0x49,0x75,0xf7,0xf4},
        /* STOSW through plain RAM or the device overlay. */
        {0xfa,0xfc,0xbf,0,0x40,0xb8,0xba,0x5a,0xb9,0,16,0xab,0xe2,0xfd,0xf4},
        /* IN then OUT, or REP INSB followed by REP OUTSB. */
        {0xfa,0xfc,0xba,0x80,0,0xb9,0,8,0xec,0xee,0xe2,0xfc,0xf4},
        {0xfa,0xfc,0xba,0x80,0,0xbf,0,0x40,0xb9,0,8,0xf3,0x6c,0xbe,0,0x40,
            0xb9,0,8,0xf3,0x6e,0xf4}
    };
    /* B through D boot into masked HLT. NMI vector 2 enters the workload. */
    ram[9] = 1u;
    ram[0x80] = 0xf4u;
    if (work == X86_CORE_WHP_TEST_INTEGRATION_LOAD_WORDS) {
        /* LODSW from two overlay pages. Keep a guest copy of every value. */
        const lib_u8 read_words[] = {
            0xfa,0xfc,0xbe,0,0x40,0xbf,0,0x10,0xb9,0,16,0xad,0xab,0xe2,0xfc,0xf4
        };
        lib_memory_copy(ram + 0x100u, read_words, sizeof(read_words));
        return;
    }
    if (work == X86_CORE_WHP_TEST_INTEGRATION_IRQ) {
        /* STI, HLT, jump back to HLT. Vector 30h increments a byte and returns. */
        const lib_u8 wait[] = {0xfb,0xf4,0xeb,0xfd};
        const lib_u8 handler[] = {0xfe,6,0,8,0xcf};
        ram[0xc1] = 2u;
        lib_memory_copy(ram + 0x100u, wait, sizeof(wait));
        lib_memory_copy(ram + 0x200u, handler, sizeof(handler));
        return;
    }
    lib_memory_copy(ram + 0x100u, programs[work >= X86_CORE_WHP_TEST_INTEGRATION_MMIO ? X86_CORE_WHP_TEST_INTEGRATION_LINEAR : work], sizeof(programs[0]));
    if (work == X86_CORE_WHP_TEST_INTEGRATION_PAGED) {
        const lib_u32 directory = 0x2003u, code = 3u, data = 0x5003u;
        lib_memory_copy(ram + 0x1000u, &directory, 4u);
        lib_memory_copy(ram + 0x2000u, &code, 4u);
        lib_memory_copy(ram + 0x2010u, &data, 4u);
    }
}

static void x86_core_whp_test_integration_verify(const x86_core_whp_test_integration_sample *s, enum x86_core_whp_test_integration_workload work, const lib_u8 *ram)
{
    if (work == X86_CORE_WHP_TEST_INTEGRATION_IRQ) {
        lib_test_assert(ram[0x800] == 32u && s->acknowledged == 32u);
    } else if (work == X86_CORE_WHP_TEST_INTEGRATION_INTEGER || work == X86_CORE_WHP_TEST_INTEGRATION_PAGED) {
        lib_u32 result;
        lib_memory_copy(&result, ram + (work == X86_CORE_WHP_TEST_INTEGRATION_INTEGER ? 0x800u : 0x5000u), 4u);
        lib_test_assert(result == (work == X86_CORE_WHP_TEST_INTEGRATION_INTEGER ? 7u * 0x800000u : 0x100000u));
    } else if (work == X86_CORE_WHP_TEST_INTEGRATION_PORTS || work == X86_CORE_WHP_TEST_INTEGRATION_STRINGS) {
        lib_test_assert(s->reads == 2048u && s->writes == 2048u);
    } else if (work == X86_CORE_WHP_TEST_INTEGRATION_LOAD_WORDS) {
        lib_test_assert(s->reads == 4096u && s->stores == 0u);
        for (lib_u32 i = 0u; i < s->reads; ++i) {
            lib_u16 value;
            lib_memory_copy(&value, ram + 0x1000u + 2u * i, 2u);
            lib_test_assert(value == i);
        }
    } else if (work == X86_CORE_WHP_TEST_INTEGRATION_MMIO) {
        lib_test_assert(s->stores == 4096u);
    } else {
        const lib_u32 words = work == X86_CORE_WHP_TEST_INTEGRATION_LINEAR || work == X86_CORE_WHP_TEST_INTEGRATION_REMAP ? 4096u : 8192u;
        for (lib_u32 i = 0u; i < words; ++i) {
            lib_u16 word;
            lib_memory_copy(&word, ram + 0x4000u + 2u * i, 2u);
            lib_test_assert(word == (work == X86_CORE_WHP_TEST_INTEGRATION_LINEAR || work == X86_CORE_WHP_TEST_INTEGRATION_REMAP ? 0x5abau : 128u));
        }
    }
}

static lib_status x86_core_whp_test_integration_input(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    x86_core_whp_test_integration_sample *s = owner;
    (void)tick;
    lib_test_assert(port == 0x80u);
    *value = (lib_u8)++s->reads;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_output(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    x86_core_whp_test_integration_sample *s = owner;
    lib_test_assert(port == 0x80u && width == 1u && s->reads > s->writes);
    ++s->writes;
    lib_test_assert((lib_u8)value == (lib_u8)s->writes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_transfer(void *owner, lib_u16 port, lib_u8 width,
    lib_bool write, lib_u32 *value)
{
    lib_test_assert(width == 1u);
    return write ? x86_core_whp_test_integration_output(owner, port, width, *value) : x86_core_whp_test_integration_input(owner, port, 0u, value);
}

static void x86_core_whp_test_integration_complete(void *owner, lib_u16 port, lib_u8 width, lib_bool write)
{
    x86_core_whp_test_integration_sample *s = owner;
    (void)write;
    lib_test_assert(port == 0x80u && width == 1u);
    ++s->completed;
    lib_test_assert(s->completed == s->reads + s->writes);
}

static lib_status x86_core_whp_test_integration_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)address;
    (void)bytes;
    return access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ ||
        access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_whp_test_integration_read_device(void *owner, lib_u32 address, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    x86_core_whp_test_integration_sample *s = owner;
    lib_test_assert(!observe_only && bytes == 2u && address == 0x4000u + 2u * s->reads);
    const lib_u16 value = (lib_u16)s->reads;
    lib_memory_copy(lib_uptr_to_pointer(destination), &value, 2u);
    ++s->reads;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_store(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    x86_core_whp_test_integration_sample *s = owner;
    lib_u16 value;
    lib_test_assert(address == 0x4000u + 2u * s->stores && bytes == 2u);
    lib_memory_copy(&value, lib_uptr_to_pointer(source), 2u);
    lib_test_assert(value == 0x5abau);
    ++s->stores;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_memory_device_route x86_core_whp_test_integration_overlay = {
    0x4000u, 8192u, {x86_core_whp_test_integration_read_device, x86_core_whp_test_integration_store, x86_core_whp_test_integration_query}, X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL
};

static lib_status x86_core_whp_test_integration_memory(void *owner, lib_u32 address, lib_u8 bytes,
    lib_bool write, lib_u8 *data)
{
    x86_core_whp_test_integration_sample *s = owner;
    if (!write) return x86_core_base_machine_memory_read_physical(s->map, address,
        lib_pointer_to_uptr(data), bytes, LIB_TRUE);
    return x86_core_base_machine_memory_write_physical(s->map, address,
        lib_pointer_to_uptr(data), bytes, LIB_TRUE);
}

/* One entry only. A device exit here is a failed fixture. */
static lib_u64 x86_core_whp_test_integration_raw(x86_core_whp_test_integration_sample *s, lib_u8 *ram)
{
    const lib_u64 setup = x86_core_whp_test_integration_counter();
    WHV_PARTITION_HANDLE partition;
    const lib_u32 count = 1u;
    const WHV_REGISTER_NAME names[] = {WHvX64RegisterCs, WHvX64RegisterRip};
    WHV_REGISTER_VALUE values[2] = {0};
    WHV_RUN_VP_EXIT_CONTEXT event;
    values[0].Segment.Limit = 0xffffu;
    values[0].Segment.Attributes = 0x9bu;
    values[1].Reg64 = 0x100u;
    lib_test_assert(SUCCEEDED(WHvCreatePartition(&partition)));
    lib_test_assert(SUCCEEDED(WHvSetPartitionProperty(partition,
        WHvPartitionPropertyCodeProcessorCount, &count, sizeof(count))));
    lib_test_assert(SUCCEEDED(WHvSetupPartition(partition)));
    lib_test_assert(SUCCEEDED(WHvMapGpaRange(partition, ram, 0u, 65536u,
        WHvMapGpaRangeFlagRead | WHvMapGpaRangeFlagWrite | WHvMapGpaRangeFlagExecute)));
    lib_test_assert(SUCCEEDED(WHvCreateVirtualProcessor(partition, 0u, 0u)));
    lib_test_assert(SUCCEEDED(WHvSetVirtualProcessorRegisters(partition, 0u, names, 2u, values)));
    s->setup = x86_core_whp_test_integration_counter() - setup;
    const lib_u64 start = x86_core_whp_test_integration_counter();
    lib_test_assert(SUCCEEDED(WHvRunVirtualProcessor(partition, 0u, &event, sizeof(event))));
    const lib_u64 elapsed = x86_core_whp_test_integration_counter() - start;
    lib_test_assert(event.ExitReason == WHvRunVpExitReasonX64Halt);
    lib_test_assert(SUCCEEDED(WHvDeleteVirtualProcessor(partition, 0u)));
    lib_test_assert(SUCCEEDED(WHvDeletePartition(partition)));
    return elapsed;
}

static lib_u64 x86_core_whp_test_integration_execute(x86_core_whp_test_integration_sample *s, enum x86_core_whp_test_integration_workload work)
{
    x86_core_base_executor *vp;
    const x86_core_base_plan plan = {.memory = s->map, .ip = 0x80u, .owner = s,
        .ticks_per_second = 10000000u, .ports = {x86_core_whp_test_integration_transfer, x86_core_whp_test_integration_complete}, .devices.memory = x86_core_whp_test_integration_memory};
    x86_core_base_run_result result;
    const lib_u64 setup = x86_core_whp_test_integration_counter();
    lib_test_assert(x86_core_base_executor_create(&plan, &vp) == LIB_STATUS_OK);
    do {
        lib_test_assert(x86_core_base_executor_run(vp, 1000u, &result) == LIB_STATUS_OK);
    } while (result.reason == X86_CORE_BASE_EXIT_CANCELLED);
    lib_test_assert(result.reason == X86_CORE_BASE_EXIT_HALT_MASKED);
    s->setup = x86_core_whp_test_integration_counter() - setup;
    const lib_u64 start = x86_core_whp_test_integration_counter();
    lib_test_assert(x86_core_base_executor_signal_nmi(vp) == LIB_STATUS_OK);
    do {
        lib_test_assert(x86_core_base_executor_run(vp, 1000u, &result) == LIB_STATUS_OK);
    } while (result.reason == X86_CORE_BASE_EXIT_TRANSFER || result.reason == X86_CORE_BASE_EXIT_CANCELLED);
    const lib_u64 elapsed = x86_core_whp_test_integration_counter() - start;
    lib_test_assert(result.reason == X86_CORE_BASE_EXIT_HALT_MASKED);
    if (work == X86_CORE_WHP_TEST_INTEGRATION_PORTS || work == X86_CORE_WHP_TEST_INTEGRATION_STRINGS) lib_test_assert(s->completed == 4096u);
    lib_test_assert(x86_core_base_executor_destroy(vp) == LIB_STATUS_OK);
    return elapsed;
}

static void x86_core_whp_test_integration_release(void *owner)
{
    ((x86_core_whp_test_integration_sample *)owner)->released = LIB_TRUE;
}

static void x86_core_whp_test_integration_deadline(void *owner, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out)
{
    (void)owner;
    out->source_ticks = 2500u - now % 2500u;
}

static void x86_core_whp_test_integration_advance(void *owner, lib_u64 ticks, lib_u64 due)
{
    x86_core_whp_test_integration_sample *s = owner;
    s->elapsed += ticks;
    lib_test_assert(s->elapsed == due);
    if (due % 2500u == 0u) {
        ++s->edges;
        if (s->armed) s->pending = LIB_TRUE;
    }
}

static lib_bool x86_core_whp_test_integration_pending(void *owner)
{
    return ((x86_core_whp_test_integration_sample *)owner)->pending;
}

static lib_u8 x86_core_whp_test_integration_acknowledge(void *owner)
{
    x86_core_whp_test_integration_sample *s = owner;
    lib_test_assert(s->pending);
    s->pending = LIB_FALSE;
    ++s->acknowledged;
    return 0x30u;
}

static lib_u64 x86_core_whp_test_integration_run_machine(x86_core_whp_test_integration_sample *s, enum x86_core_whp_test_integration_workload work, lib_bool board, lib_u8 *ram)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE,
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 10000000u}
    };
    const x86_core_base_machine_attachment attachment = {
        .context = s, .finalize_devices = x86_core_whp_test_integration_release, .deadline = x86_core_whp_test_integration_deadline,
        .after_internal_advance = x86_core_whp_test_integration_advance,
        .interrupt_pending = x86_core_whp_test_integration_pending, .interrupt_acknowledge = x86_core_whp_test_integration_acknowledge
    };
    const x86_core_base_machine_port_provider ports = {.read = x86_core_whp_test_integration_input, .write = x86_core_whp_test_integration_output};
    const lib_u8 jump[] = {0xea,0x80,0,0,0};
    lib_u8 image[4096] = {0};
    lib_memory_copy(image + 0xff0u, jump, sizeof(jump));
    x86_core_base_machine_context *machine;
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &machine) == LIB_STATUS_OK);
    if (board)
        lib_test_assert(x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    if (work == X86_CORE_WHP_TEST_INTEGRATION_PORTS || work == X86_CORE_WHP_TEST_INTEGRATION_STRINGS)
        lib_test_assert(x86_core_base_machine_install_port_provider(machine, 0x80u, 0x80u,
            &ports, s) == LIB_STATUS_OK);
    if (work == X86_CORE_WHP_TEST_INTEGRATION_MMIO || work == X86_CORE_WHP_TEST_INTEGRATION_LOAD_WORDS || work == X86_CORE_WHP_TEST_INTEGRATION_REMAP)
        lib_test_assert(x86_core_base_machine_install_memory_device_routes(machine, &x86_core_whp_test_integration_overlay,
            1u, LIB_NULL, LIB_NULL, s) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
        0xf0000u, 0xfffff000u, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0u, ram, 0x3000u) == LIB_STATUS_OK);
    x86_core_base_machine_run_result result;
    const lib_u64 setup = x86_core_whp_test_integration_counter();
    lib_test_assert(x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){.ticks = 100000000u}, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    s->setup = x86_core_whp_test_integration_counter() - setup;
    const lib_u64 prior = s->elapsed;
    s->edges = 0u;
    const lib_u64 start = x86_core_whp_test_integration_counter();
    if (work == X86_CORE_WHP_TEST_INTEGRATION_REMAP)
        lib_test_assert(x86_core_base_machine_set_memory_device_range(machine, s, 0u, 0u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_signal_nmi(machine));
    lib_test_assert(x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){.ticks = 100000000u}, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    if (board) lib_test_assert(s->elapsed == prior + result.ticks);
    if (work == X86_CORE_WHP_TEST_INTEGRATION_IRQ) {
        for (lib_u32 i = 0u; i < 32u; ++i) {
            lib_u8 advanced;
            s->armed = LIB_TRUE;
            lib_test_assert(x86_core_base_machine_advance_to_next_deadline(machine, &advanced) ==
                LIB_STATUS_OK && advanced && s->pending);
            s->armed = LIB_FALSE;
            lib_test_assert(x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){.ticks = 100000000u}, &result) == LIB_STATUS_OK);
            lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
                s->acknowledged == i + 1u);
        }
    }
    const lib_u64 elapsed = x86_core_whp_test_integration_counter() - start;
    if (work == X86_CORE_WHP_TEST_INTEGRATION_LOAD_WORDS)
        lib_test_assert(x86_core_base_machine_memory_read(machine, 0u, ram, 0x3000u) == LIB_STATUS_OK);
    else if (work != X86_CORE_WHP_TEST_INTEGRATION_MMIO)
        lib_test_assert(x86_core_base_machine_memory_read(machine, 0u, ram, 0x8000u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK && s->released == board);
    return elapsed;
}

static void x86_core_whp_test_integration_measure(enum x86_core_whp_test_integration_layer x86_core_whp_test_integration_layer, enum x86_core_whp_test_integration_workload work)
{
    x86_core_whp_test_integration_sample s = {0};
    lib_u8 image[65536] = {0};
    lib_u8 *ram = image;
    if (x86_core_whp_test_integration_layer <= X86_CORE_WHP_TEST_INTEGRATION_EXECUTOR) {
        s.map = x86_core_base_machine_memory_map_create(sizeof(image),
            (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, LIB_NULL, LIB_NULL);
        lib_test_assert(s.map != LIB_NULL);
        if (work == X86_CORE_WHP_TEST_INTEGRATION_MMIO || work == X86_CORE_WHP_TEST_INTEGRATION_LOAD_WORDS)
            lib_test_assert(x86_core_base_machine_memory_map_install(s.map, &x86_core_whp_test_integration_overlay, 1u,
                LIB_NULL, LIB_NULL, &s) == LIB_STATUS_OK);
        x86_core_base_machine_memory_freeze_mappings(s.map);
        ram = lib_uptr_to_pointer(x86_core_base_machine_memory_map_storage(s.map).backing);
    }
    x86_core_whp_test_integration_prepare(ram, work);
    const lib_u64 elapsed = x86_core_whp_test_integration_layer == X86_CORE_WHP_TEST_INTEGRATION_RAW ? x86_core_whp_test_integration_raw(&s, ram) :
        x86_core_whp_test_integration_layer == X86_CORE_WHP_TEST_INTEGRATION_EXECUTOR ? x86_core_whp_test_integration_execute(&s, work) : x86_core_whp_test_integration_run_machine(&s, work, x86_core_whp_test_integration_layer == X86_CORE_WHP_TEST_INTEGRATION_BOARD, ram);
    x86_core_whp_test_integration_verify(&s, work, ram);
    if (s.map != LIB_NULL) x86_core_base_machine_memory_map_destroy(s.map);
    lib_c_printf("%u,%u,%llu,%llu,%u,%u,%u,%u\n", (lib_u32)work, (lib_u32)x86_core_whp_test_integration_layer,
        s.setup, elapsed, s.reads, s.writes, s.stores, s.edges);
}

int main(void)
{
    lib_win32_counter frequency;
    lib_test_assert(lib_win32_query_performance_frequency(&frequency));
    lib_c_printf("frequency,%llu\n", (lib_u64)frequency.QuadPart);
    for (lib_u32 block = 0u; block < 5u; ++block) {
        for (lib_u32 work = X86_CORE_WHP_TEST_INTEGRATION_INTEGER; work <= X86_CORE_WHP_TEST_INTEGRATION_LOAD_WORDS; ++work) {
            for (lib_u32 i = X86_CORE_WHP_TEST_INTEGRATION_RAW; i <= X86_CORE_WHP_TEST_INTEGRATION_BOARD; ++i) {
                const lib_u32 x86_core_whp_test_integration_layer = block % 2u == 0u ? i : X86_CORE_WHP_TEST_INTEGRATION_BOARD - i;
                if ((x86_core_whp_test_integration_layer == X86_CORE_WHP_TEST_INTEGRATION_RAW && work > X86_CORE_WHP_TEST_INTEGRATION_LINEAR) || (work == X86_CORE_WHP_TEST_INTEGRATION_REMAP && x86_core_whp_test_integration_layer < X86_CORE_WHP_TEST_INTEGRATION_MACHINE) ||
                    (work == X86_CORE_WHP_TEST_INTEGRATION_IRQ && x86_core_whp_test_integration_layer != X86_CORE_WHP_TEST_INTEGRATION_BOARD)) continue;
                x86_core_whp_test_integration_measure(x86_core_whp_test_integration_layer, work);
            }
        }
    }
    return 0;
}
