#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/yield_interface.h"
#include "x86-core-base/machine/port_words_interface.h"
#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct x86_core_whp_test_integration_receiver {
    x86_core_base_machine_context *machine;
    lib_u64 elapsed;
    lib_u32 writes;
    lib_u32 reads;
    lib_u32 stored;
    lib_bool burst_enabled, burst_used;
    lib_bool reject;
    lib_bool refresh;
    lib_bool hold;
    lib_bool yield_before_entry;
    lib_bool cancel_input;
    lib_bool reset_on_output;
    lib_u64 scheduled;
    lib_u32 edges;
    lib_u8 destination[5];
    lib_u32 released;
    lib_u32 acknowledged;
    lib_bool pending;
    lib_bool dma;
    lib_bool copied;
    lib_base_sync_event *entered;
    lib_status status;
    x86_core_base_machine_run_result result;
} x86_core_whp_test_integration_receiver;

static lib_status x86_core_whp_test_integration_input(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(port == 0x80u && tick == test->elapsed);
    *value = 0xa530u + ++test->reads;
    if (test->cancel_input && test->reads == 1u) {
        lib_test_assert(x86_core_base_machine_signal_nmi(test->machine));
        lib_test_assert(x86_core_base_machine_request_stop(test->machine) == LIB_STATUS_OK);
    }
    return LIB_STATUS_OK;
}

static lib_bool x86_core_whp_test_integration_input_words(void *owner, lib_u8 *data, lib_u32 count)
{
    x86_core_whp_test_integration_receiver *test = owner;
    if (!test->burst_enabled || count != 256u) return LIB_FALSE;
    lib_test_assert(!test->reads && !test->burst_used);
    test->burst_used = LIB_TRUE;
    for (lib_u32 i = 0u; i < count; ++i) {
        lib_u32 value;
        lib_test_assert(x86_core_whp_test_integration_input(owner, 0x80u, test->elapsed, &value) == LIB_STATUS_OK);
        lib_memory_copy(data + 2u * i, &value, 2u);
    }
    return LIB_TRUE;
}

static lib_status x86_core_whp_test_integration_query_destination(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)address;
    (void)bytes;
    return access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ? LIB_STATUS_OK :
        LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_whp_test_integration_read_destination(void *owner, lib_u32 address, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    (void)owner;
    (void)address;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_whp_test_integration_write_destination(void *owner, lib_u32 address, lib_uptr source,
    lib_uptr bytes)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_u16 value = 0u;
    lib_test_assert(address == 0x1000u + test->stored &&
        bytes <= sizeof(test->destination) - test->stored);
    /* Neither a second port read nor a DMA grant can precede writeback. */
    lib_test_assert(test->reads == (test->stored + 1u) / 2u + 1u);
    lib_test_assert(x86_core_base_machine_dma_memory_cycle(test->machine, 0x600u, 1u, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &value, LIB_NULL, LIB_NULL, LIB_NULL) ==
        LIB_STATUS_INVALID_ARGUMENT);
    if (test->reject && test->stored == 1u) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(test->destination + test->stored, (const void *)source, bytes);
    test->stored += (lib_u32)bytes;
    if (test->stored == sizeof(test->destination)) test->dma = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_output(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(port == 0x80u && bytes == 1u && (lib_u8)value == 0x42u);
    lib_test_assert(x86_core_base_machine_destroy(test->machine) == LIB_STATUS_INVALID_STATE);
    ++test->writes;
    if (test->reset_on_output) {
        test->reset_on_output = LIB_FALSE;
        test->scheduled = test->elapsed + 1u;
        x86_core_base_machine_signal_processor_reset(test->machine);
        /* Force one VP service interval past both device deadlines. */
        lib_base_sync_sleep_milliseconds(2u);
    }
    if (test->entered != LIB_NULL)
        lib_test_assert(lib_base_sync_event_signal(test->entered) == LIB_STATUS_OK);
    if (test->writes == 5u) test->dma = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_whp_test_integration_pending(void *owner)
{
    return ((x86_core_whp_test_integration_receiver *)owner)->pending;
}

static lib_u8 x86_core_whp_test_integration_acknowledge(void *owner)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(test->pending);
    test->pending = LIB_FALSE;
    ++test->acknowledged;
    return 0x20u;
}

static lib_u64 x86_core_whp_test_integration_dma_ticks(void *owner, lib_u64 ticks)
{
    return ((x86_core_whp_test_integration_receiver *)owner)->dma ? ticks : 0u;
}

static lib_bool x86_core_whp_test_integration_refresh_request(void *owner, lib_u8 *address)
{
    *address = 0x42u;
    return ((x86_core_whp_test_integration_receiver *)owner)->refresh;
}

static void x86_core_whp_test_integration_refresh_complete(void *owner)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(test->refresh);
    test->refresh = LIB_FALSE;
}

static lib_bool x86_core_whp_test_integration_hold(void *owner)
{
    x86_core_whp_test_integration_receiver *test = owner;
    if (test->yield_before_entry) {
        test->yield_before_entry = LIB_FALSE;
        x86_core_base_machine_yield_budget(test->machine);
    }
    return test->hold;
}

static lib_bool x86_core_whp_test_integration_dma_request(void *owner)
{
    return ((x86_core_whp_test_integration_receiver *)owner)->dma;
}

static void x86_core_whp_test_integration_dma_advance(void *owner, lib_u64 ticks)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_u16 value = 0x5au;
    if (!test->dma || ticks == 0u) return;
    lib_test_assert(!test->copied);
    lib_test_assert(x86_core_base_machine_dma_memory_cycle(test->machine, 0x600u, 1u, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &value, LIB_NULL, LIB_NULL, LIB_NULL) ==
        LIB_STATUS_OK);
    test->dma = LIB_FALSE;
    test->copied = LIB_TRUE;
}

static void x86_core_whp_test_integration_deadline(void *owner, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out)
{
    x86_core_whp_test_integration_receiver *test = owner;
    if (test->scheduled > now) out->source_ticks = test->scheduled - now;
}

static void x86_core_whp_test_integration_advance(void *owner, lib_u64 ticks, lib_u64 due)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(ticks != 0u && test->elapsed + ticks == due);
    if (test->scheduled != 0u) {
        lib_test_assert(due == test->scheduled);
        if (++test->edges == 1u) {
            ++test->scheduled;
            test->dma = LIB_TRUE;
        } else {
            lib_test_assert(test->edges == 2u && test->copied);
            test->scheduled = 0u;
            test->pending = LIB_TRUE;
        }
    }
    test->elapsed = due;
}

static void x86_core_whp_test_integration_reset(void *owner)
{
    ((x86_core_whp_test_integration_receiver *)owner)->elapsed = 0u;
}

static void x86_core_whp_test_integration_release(void *owner)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(x86_core_base_machine_destroy(test->machine) == LIB_STATUS_INVALID_STATE);
    ++test->released;
}

static void x86_core_whp_test_integration_run_loop(void *owner, const lib_base_sync_task *task)
{
    x86_core_whp_test_integration_receiver *test = owner;
    (void)task;
    test->status = x86_core_base_machine_run(test->machine,
        (x86_core_base_machine_run_budget){.ticks = 250000000u}, &test->result);
}

static void x86_core_whp_test_integration_check_reset(x86_core_base_machine_service_reset reset_kind, lib_u32 page)
{
    x86_core_whp_test_integration_receiver test = {0};
    x86_core_base_machine_executor_config config = {
        .transaction_contract.refresh_cycle_source_ticks = 8u,
        .memory_bytes = 8192u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .address_decode = {0u, LIB_UINT32_MAX, 0x100000u},
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 25000000u}
    };
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &test.machine) ==
        LIB_STATUS_UNSUPPORTED && test.machine == LIB_NULL);
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_DEFAULT;
    config.retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    config.required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE;
    config.service_reset = reset_kind;
    config.protected_data_reload_policy = X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT;
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &test.machine) == LIB_STATUS_OK);
    x86_core_base_machine_context *machine = test.machine;
    const x86_core_base_machine_attachment attachment = {
        .context = &test, .finalize_devices = x86_core_whp_test_integration_release, .reset_clocks = x86_core_whp_test_integration_reset,
        .deadline = x86_core_whp_test_integration_deadline, .after_internal_advance = x86_core_whp_test_integration_advance,
        .refresh_request = x86_core_whp_test_integration_refresh_request, .refresh_complete = x86_core_whp_test_integration_refresh_complete,
        .cpu_hold_asserted = x86_core_whp_test_integration_hold,
        .dma_ticks = x86_core_whp_test_integration_dma_ticks, .dma_request = x86_core_whp_test_integration_dma_request, .dma_advance = x86_core_whp_test_integration_dma_advance,
        .interrupt_pending = x86_core_whp_test_integration_pending, .interrupt_acknowledge = x86_core_whp_test_integration_acknowledge
    };
    const x86_core_base_machine_port_provider provider = {.read = x86_core_whp_test_integration_input, .write = x86_core_whp_test_integration_output};
    lib_test_assert(x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_install_port_provider(machine, 0x80u, 0x80u,
        &provider, &test) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bind_port_words(machine, 0x80u, &test,
        x86_core_whp_test_integration_input_words) == LIB_STATUS_OK);
    const x86_core_base_machine_memory_device_route destination = {
        0x1000u, 5u, {x86_core_whp_test_integration_read_destination, x86_core_whp_test_integration_write_destination, x86_core_whp_test_integration_query_destination},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL
    };
    lib_test_assert(x86_core_base_machine_install_memory_device_routes(machine, &destination,
        1u, LIB_NULL, LIB_NULL, &test) == LIB_STATUS_OK);
    lib_u8 image[4096] = {0};
    const lib_u8 jump[] = {0xea, 0x00, 0x01, 0x00, 0x00};
    const lib_u8 code[] = {0xfa, 0xb0, 0x42, 0xe6, 0x80, 0xf4};
    lib_memory_copy(image + 0xff0u, jump, sizeof(jump));
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(
        machine, 0xf0000u, page, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    x86_core_base_machine_run_result result;
    const x86_core_base_machine_run_budget budget = {.ticks = 25000000u};
    for (lib_u32 pass = 1u; pass <= 2u; ++pass) {
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, code,
            sizeof(code)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){.instructions = 1u}, &result) == LIB_STATUS_UNSUPPORTED);
        test.refresh = LIB_TRUE;
        test.hold = LIB_TRUE;
        for (lib_u32 slice = 1u; slice <= 3u; ++slice) {
            lib_test_assert(x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){.ticks = 4u}, &result) == LIB_STATUS_OK);
            lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.ticks == 4u &&
                test.elapsed == slice * 4u && test.refresh == (slice == 1u) &&
                test.writes == pass - 1u);
        }
        test.hold = LIB_FALSE;
        /* A device yields after the budget starts but before VP entry. */
        test.yield_before_entry = LIB_TRUE;
        lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
        lib_test_assert(!test.yield_before_entry && result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
            result.ticks == 0u && test.elapsed == 12u && test.writes == pass - 1u);
        lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
        lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.linear_pc == 0x106u && test.writes == pass && test.elapsed == result.ticks + 12u &&
            result.executed == 0u && result.elapsed_ticks == test.elapsed);
        lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
        lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.ticks == 0u && result.elapsed_ticks == test.elapsed && test.writes == pass);
    }
    /* The 130th read matches the comparison. Cross two continuation
     * boundaries and verify that the terminating input retired once. */
    const lib_u8 poll[] = {0xfa, 0xb9,0,1, 0xe4,0x80, 0x3c,0xb2, 0xe0,0xfa,
        0xa2,0,5, 0x89,0x0e,1,5, 0xf4};
    lib_u8 after[3];
    test.reads = 0u;
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, poll, sizeof(poll)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT && test.reads == 130u);
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x500u, after, sizeof(after)) == LIB_STATUS_OK);
    lib_test_assert(after[0] == 0xb2u && after[1] == 126u && after[2] == 0u);

    /* A full sector with a 32-bit count and destination in real mode. */
    const lib_u8 sector_code[] = {
        0xfa,0xfc, 0xba,0x80,0, 0x66,0xbf,0,6,0,0, 0x66,0xb9,0,1,0,0,
        0x67,0xf3,0x6d, 0x66,0x89,0x3e,0,5, 0x66,0x89,0x0e,4,5, 0xf4
    };
    lib_u16 sector[256];
    lib_u32 registers[2];
    test.reads = 0u;
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, sector_code,
        sizeof(sector_code)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        test.reads == 256u);
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x500u, registers,
        sizeof(registers)) == LIB_STATUS_OK);
    lib_test_assert(registers[0] == 0x800u && registers[1] == 0u);
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x600u, sector,
        sizeof(sector)) == LIB_STATUS_OK);
    for (lib_u32 i = 0u; i < 256u; ++i) lib_test_assert(sector[i] == 0xa531u + i);

    /* Follow the burst with a separate IN DX. Only the first input is
     * a sector. Check the last word, AL and the final memory order. */
    const lib_u8 paired[] = {
        0xfa,0xfc, 0xba,0x80,0, 0x66,0xbf,0,6,0,0, 0x66,0xb9,0,1,0,0,
        0x67,0xf3,0x6d, 0xec, 0xa2,0,5, 0xf4
    };
    test.reads = 0u;
    test.burst_enabled = LIB_TRUE;
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, paired, sizeof(paired)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        test.burst_used && test.reads == 257u);
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x500u, after, 1u) == LIB_STATUS_OK);
    lib_test_assert(after[0] == 0x31u);
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x600u, sector, sizeof(sector)) == LIB_STATUS_OK);
    for (lib_u32 i = 0u; i < 256u; ++i) lib_test_assert(sector[i] == 0xa531u + i);
    test.burst_enabled = LIB_FALSE;

    /* REP INSB and INSW store three values and save DI and CX after writeback. */
    for (lib_u8 width = 1u; width <= 2u; ++width) {
        const lib_u8 ins[] = {
            0xfa,0xfc, 0xba,0x80,0, 0xbf,0x00,0x04, 0xb9,3,0,
            0xf3,(lib_u8)(0x6bu + width), 0x89,0x3e,0x00,0x05,
            0x89,0x0e,0x02,0x05, 0xf4
        };
        lib_u8 bytes[6];
        lib_u16 progress[2];
        test.reads = 0u;
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, ins,
            sizeof(ins)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
        lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            test.reads == 3u);
        lib_test_assert(x86_core_base_machine_memory_read(machine, 0x400u, bytes,
            sizeof(bytes)) == LIB_STATUS_OK);
        for (lib_u32 i = 0u; i < 3u; ++i) {
            lib_test_assert(bytes[i * width] == 0x31u + i);
            if (width == 2u) lib_test_assert(bytes[i * width + 1u] == 0xa5u);
        }
        lib_test_assert(x86_core_base_machine_memory_read(machine, 0x500u, progress,
            sizeof(progress)) == LIB_STATUS_OK);
        lib_test_assert(progress[0] == 0x400u + width * 3u && progress[1] == 0u);
    }
    /* First word straddles ordinary RAM and an overlay. Reject the second
     * operand once, then restart only by explicit reset with a fresh VP. */
    for (lib_u32 pass = 0u; pass < 2u; ++pass) {
        const lib_u8 split[] = {0xfa,0xfc, 0xba,0x80,0, 0xbf,0xff,0x0f, 0xb9,3,0,
            0xf3,0x6d, 0xf4};
        lib_u8 first;
        test.reads = 0u;
        test.stored = 0u;
        test.reject = pass == 0u;
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, split,
            sizeof(split)) == LIB_STATUS_OK);
        lib_status status = x86_core_base_machine_run(machine, budget, &result);
        if (test.reject) {
            lib_test_assert(status == LIB_STATUS_IO_ERROR &&
                result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT && !test.copied);
            lib_test_assert(x86_core_base_machine_run(machine, budget, &result) ==
                LIB_STATUS_INTERNAL_ERROR);
            lib_test_assert(test.reads == 2u && test.stored == 1u);
        } else {
            lib_test_assert(status == LIB_STATUS_OK && test.reads == 3u &&
                result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
                test.copied && test.stored == 5u);
            lib_test_assert(test.destination[1] == 0x32u && test.destination[2] == 0xa5u &&
                test.destination[3] == 0x33u && test.destination[4] == 0xa5u);
            test.copied = LIB_FALSE;
        }
        lib_test_assert(x86_core_base_machine_memory_inspect(machine, 0xfffu, &first, 1u) ==
            LIB_STATUS_OK && first == 0x31u && test.destination[0] == 0xa5u);
    }
    /* Three OUTSB transfers. DMA writes 0600 after the third completion.
     * IF is clear through the first HLT. NMI resumes at STI. The IRQ can
     * then enter and both handlers increment the byte written by DMA. */
    const lib_u8 sequence[] = {
        0xfa, 0xbc,0x00,0x09, 0xba,0x80,0x00, 0xbe,0x00,0x03,
        0xb9,0x03,0x00, 0xf3,0x6e, 0xf4, 0xfb,0x90,0xf4,0xf4
    };
    const lib_u8 handler[] = {0xfe,0x06,0x00,0x06,0xcf};
    const lib_u8 vector[] = {0x00,0x02,0x00,0x00};
    const lib_u8 data[] = {0x42,0x42,0x42};
    lib_u8 observed = 0u;
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, sequence,
        sizeof(sequence)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x200u, handler,
        sizeof(handler)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x300u, data,
        sizeof(data)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 8u, vector,
        sizeof(vector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x80u, vector,
        sizeof(vector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.linear_pc == 0x110u && test.writes == 5u && test.copied);
    test.pending = LIB_TRUE;
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.ticks == 0u && test.acknowledged == 0u);
    /* Withdraw the masked IRQ until the next HLT. A host timer exit
     * between STI and HLT must not change this test's interrupt order. */
    test.pending = LIB_FALSE;
    lib_test_assert(x86_core_base_machine_set_nmi_mask(machine, 1) == LIB_STATUS_OK &&
        !x86_core_base_machine_signal_nmi(machine));
    lib_test_assert(x86_core_base_machine_set_nmi_mask(machine, 0) == LIB_STATUS_OK &&
        x86_core_base_machine_signal_nmi(machine));
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.linear_pc == 0x113u);
    lib_test_assert(test.acknowledged == 0u);
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x600u, &observed,
        sizeof(observed)) == LIB_STATUS_OK && observed == 0x5bu);
    test.pending = LIB_TRUE;
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(test.acknowledged == 1u && result.linear_pc == 0x114u);
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x600u, &observed,
        sizeof(observed)) == LIB_STATUS_OK && observed == 0x5cu);
    lib_test_assert(x86_core_base_machine_request_stop(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED && test.elapsed == 0u);
    /* OUT announces real execution, then the guest spins without I/O.
     * Only the stop request overlaps the owner. Join before inspecting. */
    const lib_u8 loop[] = {0xfa,0xb0,0x42,0xe6,0x80,0xeb,0xfe};
    lib_base_sync_task *worker;
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, loop,
        sizeof(loop)) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &test.entered) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(x86_core_whp_test_integration_run_loop, &test, &worker) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(test.entered, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_base_sync_sleep_milliseconds(10u);
    lib_test_assert(x86_core_base_machine_request_stop(machine) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_destroy(worker) == LIB_STATUS_OK);
    lib_base_sync_event_destroy(test.entered);
    test.entered = LIB_NULL;
    lib_test_assert(test.status == LIB_STATUS_OK &&
        test.result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED && test.writes == 6u);
    x86_core_base_machine_lifecycle lifecycle;
    lib_test_assert(x86_core_base_machine_get_lifecycle(machine, &lifecycle) == LIB_STATUS_OK &&
        lifecycle == X86_CORE_BASE_MACHINE_STOPPED && test.elapsed == 0u);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, code,
        sizeof(code)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT && test.writes == 7u);
    /* Reset from the OUT callback repeats the reset vector, not the
     * device reset. Both near deadlines must publish before the next VP. */
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, code,
        sizeof(code)) == LIB_STATUS_OK);
    test.reset_on_output = LIB_TRUE;
    test.copied = LIB_FALSE;
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        test.writes == 9u && test.edges == 2u && test.pending && test.acknowledged == 1u &&
        result.ticks == test.elapsed && test.elapsed > 2u);
    test.pending = LIB_FALSE;
    /* Cancellation and NMI coincide in the same accepted input operand.
     * The owner completes the native exit and resets before re-entry. */
    const lib_u8 cancel[] = {0xfa,0xfc, 0xba,0x80,0, 0xbf,0,4, 0xb9,3,0, 0xf3,0x6c,0xf4};
    test.cancel_input = LIB_TRUE;
    test.reads = 0u;
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, cancel,
        sizeof(cancel)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED && test.elapsed == 0u);
    lib_test_assert(test.reads >= 1u && test.reads <= 3u);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, code,
        sizeof(code)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT && test.writes == 10u);
    /* Yield an active VP without resetting or replaying its OUT. */
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, loop,
        sizeof(loop)) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &test.entered) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(x86_core_whp_test_integration_run_loop, &test, &worker) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(test.entered, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    x86_core_base_machine_yield_budget(machine);
    lib_test_assert(lib_base_sync_task_destroy(worker) == LIB_STATUS_OK);
    lib_base_sync_event_destroy(test.entered);
    test.entered = LIB_NULL;
    lib_test_assert(test.status == LIB_STATUS_OK && test.writes == 11u &&
        test.result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        test.result.ticks < 250000000u && test.result.linear_pc == 0x105u);
    const lib_u8 halt = 0xf4u;
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x105u, &halt, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT && test.writes == 11u);
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK && test.released == 1u);
}

typedef struct x86_core_whp_test_integration_power_probe {
    x86_core_base_machine_context *machine;
    lib_u32 writes, polls, commits, cancels;
    lib_bool ready, fail;
} x86_core_whp_test_integration_power_probe;

static lib_status x86_core_whp_test_integration_power_output(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    x86_core_whp_test_integration_power_probe *test = owner;
    lib_test_assert(port == 0x80u && bytes == 1u && (lib_u8)value == test->writes + 1u);
    if (++test->writes == 1u) return x86_core_base_machine_set_stop_clock(test->machine, LIB_TRUE);
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_power_poll(void *owner, x86_core_base_cpu_special_cycle cycle, lib_bool *ready)
{
    x86_core_whp_test_integration_power_probe *test = owner;
    lib_test_assert(cycle == X86_CORE_BASE_CPU_SPECIAL_STOP_GRANT);
    ++test->polls;
    *ready = test->ready;
    return test->fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static void x86_core_whp_test_integration_power_complete(void *owner, x86_core_base_cpu_special_cycle cycle, lib_bool commit)
{
    x86_core_whp_test_integration_power_probe *test = owner;
    lib_test_assert(cycle == X86_CORE_BASE_CPU_SPECIAL_STOP_GRANT);
    if (commit) ++test->commits;
    else ++test->cancels;
}

static void x86_core_whp_test_integration_power_finalize(void *owner)
{
    const x86_core_whp_test_integration_power_probe *test = owner;
    lib_test_assert(test->commits == 3u && test->cancels == 3u);
}

static void x86_core_whp_test_integration_check_stop_clock(void)
{
    x86_core_whp_test_integration_power_probe test = {0};
    x86_core_base_machine_executor_config config = {
        .memory_bytes = 8192u,
        .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 33000000u},
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
            X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK | X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL,
        .service_poll_ticks = 498u
    };
    const x86_core_base_machine_attachment attachment = {
        .context = &test, .finalize_devices = x86_core_whp_test_integration_power_finalize,
        .special_cycle = x86_core_whp_test_integration_power_poll, .complete_special_cycle = x86_core_whp_test_integration_power_complete
    };
    const x86_core_base_machine_port_provider provider = {.write = x86_core_whp_test_integration_power_output};
    config.service_reset = X86_CORE_BASE_MACHINE_SERVICE_RESET_32;
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &test.machine) == LIB_STATUS_OK);
    x86_core_base_machine_context *machine = test.machine;
    lib_test_assert(x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_install_port_provider(machine, 0x80u, 0x80u,
        &provider, &test) == LIB_STATUS_OK);
    lib_u8 image[4096] = {0};
    const lib_u8 code[] = {0xb0, 1, 0xe6, 0x80, 0xb0, 2, 0xe6, 0x80, 0xf4};
    lib_memory_copy(image + 0xff0u, code, sizeof(code));
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(
        machine, 0xf0000u, 0xfffff000u, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    const x86_core_base_machine_run_budget budget = {.ticks = 33000000u};
    x86_core_base_machine_run_result result;
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        test.writes == 1u && test.polls == 1u && !test.commits);
    lib_test_assert(x86_core_base_machine_set_clock_running(machine, LIB_FALSE) == LIB_STATUS_INVALID_STATE);
    test.ready = LIB_TRUE;
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.ticks == 2u && test.polls == 2u && test.commits == 1u && test.writes == 1u);
    lib_test_assert(x86_core_base_machine_set_clock_running(machine, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_set_clock_running(machine, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_set_stop_clock(machine, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){.ticks = 20u},
        &result) == LIB_STATUS_OK && result.ticks == 20u && test.writes == 1u);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT && test.writes == 2u);
    /* The physical wake path releases STPCLK and requests a processor
     * reset. Re-enter at the vector with RAM intact, not at the old HLT. */
    const lib_u8 marker = 0x5au;
    lib_u8 observed = 0u;
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x500u, &marker, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_set_stop_clock(machine, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.ticks == 2u && test.commits == 2u);
    lib_test_assert(x86_core_base_machine_set_stop_clock(machine, LIB_FALSE) == LIB_STATUS_OK);
    test.writes = 0u;
    x86_core_base_machine_signal_processor_reset(machine);
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        test.writes == 1u && test.commits == 3u);
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x500u, &observed, 1u) == LIB_STATUS_OK &&
        observed == marker);
    /* A held cycle must cancel once on reset, failed poll or destruction. */
    test.ready = LIB_FALSE;
    for (lib_u32 pass = 0u; pass < 3u; ++pass) {
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(test.cancels == pass);
        test.writes = 0u;
        test.fail = pass == 1u;
        lib_status status = x86_core_base_machine_run(machine, budget, &result);
        lib_test_assert(test.writes == 1u && test.polls == 5u + pass);
        if (test.fail)
            lib_test_assert(status == LIB_STATUS_IO_ERROR && result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT &&
                test.cancels == 2u);
        else
            lib_test_assert(status == LIB_STATUS_OK && result.reason ==
                X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT && test.cancels == pass);
    }
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
}

static void x86_core_whp_test_integration_check_local_apic(void)
{
    x86_core_whp_test_integration_receiver test = {0};
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 8192u,
        .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE | X86_CORE_BASE_MACHINE_CAP_LOCAL_APIC
    };
    const x86_core_base_machine_attachment attachment = {
        .context = &test, .finalize_devices = x86_core_whp_test_integration_release, .reset_clocks = x86_core_whp_test_integration_reset,
        .interrupt_pending = x86_core_whp_test_integration_pending, .interrupt_acknowledge = x86_core_whp_test_integration_acknowledge
    };
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &test.machine) == LIB_STATUS_OK);
    x86_core_base_machine_context *machine = test.machine;
    lib_test_assert(x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    lib_u8 image[4096] = {0};
    const lib_u8 jump[] = {0xea, 0x00, 0x01, 0x00, 0x00};
    lib_memory_copy(image + 0xff0u, jump, sizeof(jump));
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(
        machine, 0xf0000u, 0xfffff000u, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    /* Before the guest enables the LAPIC, the legacy PIC must wake
     * a native STI/HLT once and resume at the following CLI. */
    const lib_u8 wait_irq[] = {
        0xfa,0x31,0xc0,0x8e,0xd0,0xbc,0x00,0x08,0x8e,0xd8,
        0xfb,0xf4,0xfa,
        /* CPUID.1: save EDX for APIC and machine-check feature checks. */
        0x66,0xb8,1,0,0,0,0x0f,0xa2,0x66,0x89,0x16,0x22,0x00,
        0xfe,0x06,0x20,0x00,0xf4, /* Publish completion last. */
        0xfe,0x06,0x21,0x00,0xcf
    };
    const lib_u8 vector[] = {0x1f,0x01,0,0};
    lib_u8 observed[2] = {0};
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x80u, vector, sizeof(vector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, wait_irq, sizeof(wait_irq)) == LIB_STATUS_OK);
    for (lib_u32 i = 0; i < 20u && !observed[0]; ++i) {
        x86_core_base_machine_run_result result;
        if (i == 5u) test.pending = LIB_TRUE;
        lib_test_assert(x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){.ticks = 1000u}, &result) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_read(machine, 0x20u, observed, sizeof(observed)) == LIB_STATUS_OK);
    }
    lib_test_assert(observed[0] == 1u && observed[1] == 1u && test.acknowledged == 1u);
    lib_u32 features;
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x22u, &features, sizeof(features)) == LIB_STATUS_OK);
    lib_test_assert((features & ((1u << 7) | (1u << 9) | (1u << 14))) == (1u << 9));

    /* 0100: enter flat protected mode. SVR=1FF, TPR=40. Wait for timer
     * IRR2[0], drop TPR and record ISR2 before and after EOI. Re-arm
     * masked, wait for expiry and record IRR2 again before CLI/HLT. Wake via NMI with IF clear. */
    static const lib_u8 program[] = {
        0xfa,0x0f,0x01,0x16,0x30,0x01,0x0f,0x20,0xc0,0x0c,0x01,0x0f,0x22,0xc0,
        0x66,0xea,0x3c,0x01,0x00,0x00,0x08,0x00,0x90,0x90,0x00,0x00,0x00,0x00,
        0x00,0x00,0x00,0x00,0xff,0xff,0x00,0x00,0x00,0x9b,0xcf,0x00,0xff,0xff,
        0x00,0x00,0x00,0x93,0xcf,0x00,0x17,0x00,0x18,0x01,0x00,0x00,0xff,0x07,
        0x00,0x08,0x00,0x00,0x66,0xb8,0x10,0x00,0x8e,0xd8,0x8e,0xc0,0x8e,0xd0,
        0xbc,0xf0,0x07,0x00,0x00,0x0f,0x01,0x1d,0x36,0x01,0x00,0x00,0xc7,0x05,
        0x00,0x0a,0x00,0x00,0x31,0x02,0x08,0x00,0xc7,0x05,0x04,0x0a,0x00,0x00,
        0x00,0x8e,0x00,0x00,0xc7,0x05,0x10,0x08,0x00,0x00,0x2a,0x02,0x08,0x00,
        0xc7,0x05,0x14,0x08,0x00,0x00,0x00,0x8e,0x00,0x00,0xbb,0x00,0x00,0xe0,
        0xfe,0x8b,0x83,0xf0,0x00,0x00,0x00,0xa3,0x20,0x00,0x00,0x00,0xc7,0x83,
        0xf0,0x00,0x00,0x00,0xff,0x01,0x00,0x00,0xc7,0x83,0x80,0x00,0x00,0x00,
        0x40,0x00,0x00,0x00,0xc7,0x83,0x20,0x03,0x00,0x00,0x40,0x00,0x00,0x00,
        0xc7,0x83,0xe0,0x03,0x00,0x00,0x0b,0x00,0x00,0x00,0xc7,0x83,0x80,0x03,
        0x00,0x00,0xa0,0x86,0x01,0x00,0xfb,0xf7,0x83,0x20,0x02,0x00,0x00,0x01,
        0x00,0x00,0x00,0x74,0xf4,0xa1,0x24,0x00,0x00,0x00,0xa3,0x2c,0x00,0x00,
        0x00,0xc7,0x83,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0x3d,0x24,
        0x00,0x00,0x00,0x00,0x74,0xf7,0x8b,0x83,0x20,0x01,0x00,0x00,0xa3,0x30,
        0x00,0x00,0x00,0xc7,0x83,0x20,0x03,0x00,0x00,0x40,0x00,0x01,0x00,0xc7,
        0x83,0x80,0x03,0x00,0x00,0x10,0x27,0x00,0x00,0x83,0xbb,0x90,0x03,0x00,
        0x00,0x00,0x75,0xf7,0x8b,0x83,0x20,0x02,0x00,0x00,0xa3,0x34,0x00,0x00,
        0x00,0xc6,0x05,0x38,0x00,0x00,0x00,0x42,0xfa,0xf4,0xc6,0x05,0x40,0x00,
        0x00,0x00,0x01,0xf4,0xff,0x05,0x3c,0x00,0x00,0x00,0xcf,0xff,0x05,0x24,
        0x00,0x00,0x00,0x8b,0x83,0x20,0x01,0x00,0x00,0xa3,0x28,0x00,0x00,0x00,
        0xc7,0x83,0xb0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xcf,
    };
    for (lib_u32 boot = 0; boot < 2u; ++boot) {
        lib_u32 state[9] = {0};
        lib_bool sent = LIB_FALSE;
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x20u, state,
            sizeof(state)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x100u, program,
            sizeof(program)) == LIB_STATUS_OK);
        /* First boot exercises isolated budgets. Second boot uses one
         * session across slices, then pauses and resumes at CLI/HLT. */
        if (boot)
            lib_test_assert(x86_core_base_machine_set_session_active(machine, LIB_TRUE) == LIB_STATUS_OK);
        for (lib_u32 i = 0; i < 100u && !state[8]; ++i) {
            if (state[6] && !sent) {
                if (boot) {
                    lib_test_assert(x86_core_base_machine_set_session_active(machine, LIB_FALSE) == LIB_STATUS_OK);
                    lib_test_assert(x86_core_base_machine_set_session_active(machine, LIB_TRUE) == LIB_STATUS_OK);
                }
                lib_test_assert(x86_core_base_machine_signal_nmi(machine));
                sent = LIB_TRUE;
            }
            x86_core_base_machine_run_result result;
            lib_test_assert(x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){.ticks = 1000u}, &result) == LIB_STATUS_OK);
            lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET);
            lib_test_assert(x86_core_base_machine_memory_read(machine, 0x20u, state,
                sizeof(state)) == LIB_STATUS_OK);
        }
        lib_test_assert(state[0] == 0xffu && state[1] == 1u && state[2] == 1u);
        lib_test_assert(!state[3] && !state[4] && !state[5] && state[6] == 0x42u);
        lib_test_assert(sent && state[7] == 1u && state[8] == 1u);
        lib_test_assert(x86_core_base_machine_set_session_active(machine, LIB_FALSE) == LIB_STATUS_OK);
    }
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(test.released == 1u);
}

int main(void)
{
    x86_core_whp_test_integration_check_local_apic();
    x86_core_whp_test_integration_check_stop_clock();
    x86_core_whp_test_integration_check_reset(X86_CORE_BASE_MACHINE_SERVICE_RESET_32, 0xfffff000u);
    x86_core_whp_test_integration_check_reset(X86_CORE_BASE_MACHINE_SERVICE_RESET_24, 0x00fff000u);
    return 0;
}
