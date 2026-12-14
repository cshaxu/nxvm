#include "lib/types/test.h"
#include "lib/base/sync_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct receiver {
    x86_core_machine *machine;
    lib_u64 elapsed;
    lib_u32 writes;
    lib_u32 released;
    lib_u32 acknowledged;
    lib_bool pending;
    lib_bool dma;
    lib_bool copied;
    base_sync_event *entered;
    lib_status status;
    x86_core_machine_run_result result;
} receiver;

static lib_status output(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    receiver *test = owner;
    lib_test_assert(port == 0x80u && bytes == 1u && (lib_u8)value == 0x42u);
    lib_test_assert(x86_core_machine_destroy(test->machine) == LIB_STATUS_INVALID_STATE);
    ++test->writes;
    if (test->entered != LIB_NULL)
        lib_test_assert(base_sync_event_signal(test->entered) == LIB_STATUS_OK);
    if (test->writes == 5u) test->dma = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_bool pending(void *owner)
{
    return ((receiver *)owner)->pending;
}

static lib_u8 acknowledge(void *owner)
{
    receiver *test = owner;
    lib_test_assert(test->pending);
    test->pending = LIB_FALSE;
    ++test->acknowledged;
    return 0x20u;
}

static lib_u64 dma_ticks(void *owner, lib_u64 ticks)
{
    return ((receiver *)owner)->dma ? ticks : 0u;
}

static lib_bool dma_request(void *owner)
{
    return ((receiver *)owner)->dma;
}

static void dma_advance(void *owner, lib_u64 ticks)
{
    receiver *test = owner;
    lib_u16 value = 0x5au;
    if (!test->dma || ticks == 0u) return;
    lib_test_assert(!test->copied);
    lib_test_assert(x86_core_machine_dma_memory_cycle(test->machine, 0x600u, 1u, 2u,
        X86_CORE_MACHINE_MEMORY_ACCESS_WRITE, &value, LIB_NULL, LIB_NULL, LIB_NULL) ==
        LIB_STATUS_OK);
    test->dma = LIB_FALSE;
    test->copied = LIB_TRUE;
}

static void advance(void *owner, lib_u64 ticks, lib_u64 due)
{
    receiver *test = owner;
    lib_test_assert(ticks != 0u && test->elapsed + ticks == due);
    test->elapsed = due;
}

static void reset(void *owner)
{
    ((receiver *)owner)->elapsed = 0u;
}

static void release(void *owner)
{
    receiver *test = owner;
    lib_test_assert(x86_core_machine_destroy(test->machine) == LIB_STATUS_INVALID_STATE);
    ++test->released;
}

static void run_loop(void *owner, const base_sync_task *task)
{
    receiver *test = owner;
    (void)task;
    test->status = x86_core_machine_run(test->machine,
        (x86_core_machine_run_budget){.ticks = 250000000u}, &test->result);
}

int main(void)
{
    receiver test = {0};
    x86_core_machine_executor_config config = {
        .memory_bytes = 4096u, .cpu_profile = X86_CORE_CPU_PROFILE_80386,
        .address_decode = {0u, LIB_UINT32_MAX, 0x100000u},
        .time_axis = {X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 25000000u}
    };
    lib_test_assert(x86_core_machine_neutral_create(&config, &test.machine) ==
        LIB_STATUS_UNSUPPORTED && test.machine == LIB_NULL);
    config.cpu_profile = X86_CORE_CPU_PROFILE_DEFAULT;
    config.retirement_time_contract = X86_CORE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    config.required_capabilities = X86_CORE_MACHINE_CAP_HOST_SERVICE;
    config.ticks_per_instruction = 1u;
    lib_test_assert(x86_core_machine_neutral_create(&config, &test.machine) ==
        LIB_STATUS_UNSUPPORTED && test.machine == LIB_NULL);
    config.ticks_per_instruction = 0u;
    lib_test_assert(x86_core_machine_neutral_create(&config, &test.machine) == LIB_STATUS_OK);
    x86_core_machine *machine = test.machine;
    const x86_core_machine_attachment attachment = {
        .context = &test, .finalize_devices = release, .reset_clocks = reset,
        .after_internal_advance = advance,
        .dma_ticks = dma_ticks, .dma_request = dma_request, .dma_advance = dma_advance,
        .interrupt_pending = pending, .interrupt_acknowledge = acknowledge
    };
    const x86_core_machine_port_provider provider = {.write = output};
    lib_test_assert(x86_core_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_install_port_provider(machine, 0x80u, 0x80u,
        &provider, &test) == LIB_STATUS_OK);
    lib_u8 image[4096] = {0};
    const lib_u8 jump[] = {0xea, 0x00, 0x01, 0x00, 0x00};
    const lib_u8 code[] = {0xfa, 0xb0, 0x42, 0xe6, 0x80, 0xf4};
    lib_memory_copy(image + 0xff0u, jump, sizeof(jump));
    lib_test_assert(x86_core_machine_register_immutable_rom_mapping(machine,
        0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_register_immutable_rom_mapping_reset_window(
        machine, 0xf0000u, 0xfffff000u, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    x86_core_machine_run_result result;
    const x86_core_machine_run_budget budget = {.ticks = 25000000u};
    for (lib_u32 pass = 1u; pass <= 2u; ++pass) {
        lib_test_assert(x86_core_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_machine_memory_write(machine, 0x100u, code,
            sizeof(code)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_machine_run(machine,
            (x86_core_machine_run_budget){.instructions = 1u}, &result) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(x86_core_machine_run(machine, budget, &result) == LIB_STATUS_OK);
        lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.linear_pc == 0x106u && test.writes == pass && test.elapsed == result.ticks &&
            result.executed == 0u && result.elapsed_ticks == test.elapsed);
        lib_test_assert(x86_core_machine_run(machine, budget, &result) == LIB_STATUS_OK);
        lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
            result.ticks == 0u && result.elapsed_ticks == test.elapsed && test.writes == pass);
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
    lib_test_assert(x86_core_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_memory_write(machine, 0x100u, sequence,
        sizeof(sequence)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_memory_write(machine, 0x200u, handler,
        sizeof(handler)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_memory_write(machine, 0x300u, data,
        sizeof(data)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_memory_write(machine, 8u, vector,
        sizeof(vector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_memory_write(machine, 0x80u, vector,
        sizeof(vector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.linear_pc == 0x110u && test.writes == 5u && test.copied);
    test.pending = LIB_TRUE;
    lib_test_assert(x86_core_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.ticks == 0u && test.acknowledged == 0u);
    /* Withdraw the masked IRQ until the next HLT. A host timer exit
     * between STI and HLT must not change this test's interrupt order. */
    test.pending = LIB_FALSE;
    lib_test_assert(x86_core_machine_set_nmi_mask(machine, 1) == LIB_STATUS_OK &&
        !x86_core_machine_signal_nmi(machine));
    lib_test_assert(x86_core_machine_set_nmi_mask(machine, 0) == LIB_STATUS_OK &&
        x86_core_machine_signal_nmi(machine));
    lib_test_assert(x86_core_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.linear_pc == 0x113u);
    lib_test_assert(test.acknowledged == 0u);
    lib_test_assert(x86_core_machine_memory_read(machine, 0x600u, &observed,
        sizeof(observed)) == LIB_STATUS_OK && observed == 0x5bu);
    test.pending = LIB_TRUE;
    lib_test_assert(x86_core_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(test.acknowledged == 1u && result.linear_pc == 0x114u);
    lib_test_assert(x86_core_machine_memory_read(machine, 0x600u, &observed,
        sizeof(observed)) == LIB_STATUS_OK && observed == 0x5cu);
    lib_test_assert(x86_core_machine_request_stop(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_MACHINE_STOP_REQUESTED && test.elapsed == 0u);
    /* OUT announces real execution, then the guest spins without I/O.
     * Only the stop request overlaps the owner. Join before inspecting. */
    const lib_u8 loop[] = {0xfa,0xb0,0x42,0xe6,0x80,0xeb,0xfe};
    base_sync_task *worker;
    lib_test_assert(x86_core_machine_memory_write(machine, 0x100u, loop,
        sizeof(loop)) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &test.entered) ==
        LIB_STATUS_OK);
    lib_test_assert(base_sync_task_create(run_loop, &test, &worker) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(test.entered, 5000u) == BASE_SYNC_WAIT_SIGNALED);
    base_sync_sleep_milliseconds(10u);
    lib_test_assert(x86_core_machine_request_stop(machine) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_destroy(worker) == LIB_STATUS_OK);
    base_sync_event_destroy(test.entered);
    test.entered = LIB_NULL;
    lib_test_assert(test.status == LIB_STATUS_OK &&
        test.result.reason == X86_CORE_MACHINE_STOP_REQUESTED && test.writes == 6u);
    x86_core_machine_lifecycle lifecycle;
    lib_test_assert(x86_core_machine_get_lifecycle(machine, &lifecycle) == LIB_STATUS_OK &&
        lifecycle == X86_CORE_MACHINE_STOPPED && test.elapsed == 0u);
    lib_test_assert(x86_core_machine_memory_write(machine, 0x100u, code,
        sizeof(code)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT && test.writes == 7u);
    lib_test_assert(x86_core_machine_destroy(machine) == LIB_STATUS_OK && test.released == 1u);
    return 0;
}
