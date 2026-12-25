#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct app_runos_test_integration_machine_wake_irq {
    lib_bool pending;
    lib_u32 acknowledgements;
} app_runos_test_integration_machine_wake_irq;

static lib_bool app_runos_test_integration_machine_pending(void *context)
{
    const app_runos_test_integration_machine_wake_irq *irq = context;
    return irq->pending;
}

static lib_u8 app_runos_test_integration_machine_acknowledge(void *context)
{
    app_runos_test_integration_machine_wake_irq *irq = context;
    lib_test_assert(irq->pending);
    irq->pending = LIB_FALSE;
    ++irq->acknowledgements;
    return 0x30u;
}

static lib_u64 app_runos_test_integration_machine_check_halt(x86_core_base_machine_context *machine, lib_u32 pc, lib_u8 nmi, lib_u8 irq)
{
    const x86_core_base_machine_run_budget budget = {.ticks = 1000000000u};
    x86_core_base_machine_run_result result;
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(result.linear_pc == pc);
    lib_u8 counts[2];
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x500u, counts, sizeof(counts)) ==
        LIB_STATUS_OK);
    lib_test_assert(counts[0] == nmi && counts[1] == irq);
    return result.ticks;
}

void app_runos_test_integration_machine_check_wake(x86_core_base_machine_context *machine)
{
    static const lib_u8 guest[] = {
        0xbc, 0x00, 0x80,      /* SP = 8000h */
        0xbb, 0x00, 0x05,      /* BX = 0500h */
        0x31, 0xc0, 0x89, 0x07, /* Clear both event counters. */
        0xfa, 0xf4,            /* CLI, HLT */
        0xfb, 0xf4,            /* STI, HLT */
        0xf4,                  /* HLT after IRQ return */
        [0x10] = 0xfe, 0x07, 0xcf,       /* INC byte [BX], IRET */
        [0x14] = 0xfe, 0x47, 0x01, 0xcf  /* INC byte [BX+1], IRET */
    };
    static const lib_u8 nmi_vector[] = {0x10, 0x10, 0, 0};
    static const lib_u8 irq_vector[] = {0x14, 0x10, 0, 0};
    app_runos_test_integration_machine_wake_irq *irq = lib_allocate_zero(1u, sizeof(*irq));
    lib_test_assert(irq != LIB_NULL);
    const x86_core_base_machine_attachment attachment = {
        .context = irq, .finalize_devices = lib_release,
        .interrupt_pending = app_runos_test_integration_machine_pending, .interrupt_acknowledge = app_runos_test_integration_machine_acknowledge
    };
    lib_test_assert(x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x1000u, guest, sizeof(guest)) ==
        LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 8u, nmi_vector, sizeof(nmi_vector)) ==
        LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0xc0u, irq_vector, sizeof(irq_vector)) ==
        LIB_STATUS_OK);

    app_runos_test_integration_machine_check_halt(machine, 0x100cu, 0u, 0u);
    irq->pending = LIB_TRUE;
    lib_test_assert(app_runos_test_integration_machine_check_halt(machine, 0x100cu, 0u, 0u) == 0u);
    lib_test_assert(irq->acknowledgements == 0u);

    /* Isolate the NMI before asserting the interrupt at an enabled halt. */
    irq->pending = LIB_FALSE;
    lib_test_assert(x86_core_base_machine_signal_nmi(machine));
    app_runos_test_integration_machine_check_halt(machine, 0x100eu, 1u, 0u);
    lib_test_assert(irq->acknowledgements == 0u);
    irq->pending = LIB_TRUE;
    app_runos_test_integration_machine_check_halt(machine, 0x100fu, 1u, 1u);
    lib_test_assert(irq->acknowledgements == 1u);
}
