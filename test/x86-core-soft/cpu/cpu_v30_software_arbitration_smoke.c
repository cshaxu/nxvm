#include "lib/types/memory_interface.h"
#include "support/cpu_v30_memory_fixture.h"
#include "lib/types/file_interface.h"

typedef enum x86_core_soft_test_cpu_v30_software_operation {
    X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRK3, X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRK, X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRKV,
    X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_DIVIDE, X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX, X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRKEM,
    X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN, X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_OVERFLOW_CLEAR, X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX_VALID
} x86_core_soft_test_cpu_v30_software_operation;

typedef struct x86_core_soft_test_cpu_v30_software_case {
    x86_core_soft_test_cpu_v30_software_operation operation;
    lib_u16 pc, sp, flags;
    lib_u8 events;
} x86_core_soft_test_cpu_v30_software_case;

static lib_u8 x86_core_soft_test_cpu_v30_software_vector(x86_core_soft_test_cpu_v30_software_operation operation)
{
    static const lib_u8 vectors[]={3u,0x31u,4u,0u,5u,0x81u,0x82u,4u,5u};
    return vectors[operation];
}

static lib_u16 x86_core_soft_test_cpu_v30_software_target(lib_u8 vector)
{
    return (lib_u16)(0x400u+4u*vector);
}

static lib_u8 x86_core_soft_test_cpu_v30_software_prepare(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture, const x86_core_soft_test_cpu_v30_software_case *item)
{
    static const x86_core_soft_cpu_bus_provider provider={
        .read_memory=x86_core_soft_test_cpu_support_v30_memory_read,.write_memory=x86_core_soft_test_cpu_support_v30_memory_write,
        .interrupt_pending=x86_core_soft_test_cpu_support_bus_pending,.acknowledge_interrupt=x86_core_soft_test_cpu_support_bus_acknowledge
    };
    x86_core_soft_test_cpu_support_v30_memory_restart(fixture);
    if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN) {
        lib_memory_copy(fixture->memory+0x80100u,(const lib_u8[]){0x0fu,0xffu,0x80u},3u);
        x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,0x200u,0x100u);
        x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,0x202u,0x9000u);
        x86_core_soft_cpu_execution_refresh(&fixture->bus.execution);
        if (fixture->bus.execution.stop_requested || !fixture->bus.execution.nec_md_write_enabled ||
            (fixture->bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD)) return 0u;
    }
    fixture->bus.execution.bus=&provider;
    x86_core_soft_cpu_registers *cpu=&fixture->bus.cpu;
    cpu->data.cs.selector=0x8000u;
    cpu->data.cs.base=0x80000u;
    cpu->data.eip=item->pc;
    cpu->data.eax=0x12340001u;
    cpu->data.ebx=0x23450000u;
    cpu->data.esp=0x34560000u | item->sp;
    cpu->data.eflags=2u | item->flags |
        (item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN ? 0u : X86_CORE_SOFT_CPU_NEC_PSW_MD);
    if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRKV) cpu->data.flags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_OVERFLOW_CLEAR) cpu->data.flags &= ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    for (lib_i16 byte=-12; byte < 2; ++byte)
        fixture->memory[0x20000u+(lib_u16)(item->sp+byte)]=0xa5u;
    x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,0x10500u,0u);
    x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,0x10502u,item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX_VALID ? 2u : 0u);
    static const lib_u8 vectors[]={0u,1u,2u,3u,4u,5u,0x30u,0x31u,0x81u,0x82u};
    for (lib_u8 index=0u; index < sizeof(vectors); ++index) {
        const lib_u16 target=x86_core_soft_test_cpu_v30_software_target(vectors[index]);
        x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,4u*vectors[index],target);
        x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,4u*vectors[index]+2u,0x9000u);
        fixture->memory[0x90000u+target]=0x90u;
        fixture->memory[0x90001u+target]=0xcfu;
    }
    if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRKEM)
        fixture->memory[0x90000u+x86_core_soft_test_cpu_v30_software_target(0x81u)]=0x00u;
    const lib_u8 code[][4]={{0xccu},{0xcdu,0x31u},{0xceu},{0xf6u,0xf3u},
        {0x62u,0x06u,0x00u,0x05u},{0x0fu,0xffu,0x81u},{0xedu,0xedu,0x82u},
        {0xceu},{0x62u,0x06u,0x00u,0x05u}};
    static const lib_u8 lengths[]={1u,2u,1u,2u,4u,3u,3u,1u,4u};
    const lib_u8 length=lengths[item->operation];
    for (lib_u8 byte=0u; byte < 8u; ++byte)
        fixture->memory[0x80000u+(lib_u16)(item->pc+byte)]=0x90u;
    for (lib_u8 byte=0u; byte < length; ++byte)
        fixture->memory[0x80000u+(lib_u16)(item->pc+byte)]=code[item->operation][byte];
    if ((item->events & 1u) && !x86_core_soft_cpu_request_nmi(&fixture->bus.execution)) return 0u;
    fixture->bus.interrupt=(item->events & 2u) != 0u;
    x86_core_soft_test_cpu_support_v30_memory_clear_interrupt_trace(fixture);
    return length;
}

static void x86_core_soft_test_cpu_v30_software_entry(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture, x86_core_soft_cpu_registers *expected,
    x86_core_soft_test_cpu_support_v30_memory_plan *plan, lib_u8 vector, lib_bool mode_call)
{
    const lib_u16 words[]={(lib_u16)(expected->data.flags | 0x7000u),
        expected->data.cs.selector,(lib_u16)expected->data.eip};
    for (lib_u8 word=0u; word < 3u; ++word)
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,fixture,expected->data.ss.base+
            (lib_u16)(expected->data.sp-2u*(word+1u)),2u,LIB_TRUE,words[word]);
    x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,fixture,4u*vector,2u,LIB_FALSE,x86_core_soft_test_cpu_v30_software_target(vector));
    x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,fixture,4u*vector+2u,2u,LIB_FALSE,0x9000u);
    expected->data.sp-=6u;
    expected->data.cs.selector=0x9000u;
    expected->data.cs.base=0x90000u;
    expected->data.eip=x86_core_soft_test_cpu_v30_software_target(vector);
    if (!mode_call) expected->data.flags &= ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF);
    expected->data.flags |= X86_CORE_SOFT_CPU_NEC_PSW_MD;
    if (vector == 0x81u) expected->data.flags &= ~X86_CORE_SOFT_CPU_NEC_PSW_MD;
}

static void x86_core_soft_test_cpu_v30_software_operands(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture,
    const x86_core_soft_test_cpu_v30_software_case *item, x86_core_soft_test_cpu_support_v30_memory_plan *plan)
{
    if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX || item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX_VALID) {
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,fixture,0x10500u,2u,LIB_FALSE,0u);
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,fixture,0x10502u,2u,LIB_FALSE,
            item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX_VALID ? 2u : 0u);
    }
}

static lib_i32 x86_core_soft_test_cpu_v30_software_nominal(const x86_core_soft_test_cpu_support_v30_memory_fixture *fixture,
    const x86_core_soft_test_cpu_v30_software_case *item, lib_u8 winner)
{
    static const lib_u8 clocks[] = {38u,38u,40u,45u,56u,38u,38u,3u,18u};
    static const lib_u32 keys[] = {0xccu,0xcdu,0xceu,
        0xcf6u,0x162u,0xff000fu,0xed00edu,0xceu,0x162u};
    lib_u64 ticks = clocks[item->operation];
    lib_u32 inputs = 0u;
    x86_core_base_cpu_retirement_timing_origin origin = X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_UNATTRIBUTED;
    if (ticks) {
        const lib_bool taken = item->operation <= X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN;
        inputs = X86_CORE_BASE_CPU_TIMING_INPUT_CONTROL | X86_CORE_BASE_CPU_TIMING_INPUT_BRANCH;
        if (taken) inputs |= X86_CORE_BASE_CPU_TIMING_INPUT_BRANCH_TAKEN;
        if (item->operation != X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_OVERFLOW_CLEAR) inputs |= X86_CORE_BASE_CPU_TIMING_INPUT_MEMORY;
        if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_DIVIDE) inputs |= X86_CORE_BASE_CPU_TIMING_INPUT_SIZE;
        if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX || item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX_VALID)
            inputs |= X86_CORE_BASE_CPU_TIMING_INPUT_MODRM | X86_CORE_BASE_CPU_TIMING_INPUT_EFFECTIVE_ADDRESS;
        if (taken && (item->sp & 1u)) {
            ticks += item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN || item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX ? 20u : 12u;
            inputs |= X86_CORE_BASE_CPU_TIMING_INPUT_ODD_WORD;
        }
        origin = item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_DIVIDE || item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX ||
            item->operation >= X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_OVERFLOW_CLEAR ?
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_L2_CONTROL_MODEL : X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_NOMINAL_SOURCE;
    }
    return x86_core_soft_test_cpu_support_v30_timing_check(&fixture->bus.execution,(x86_core_soft_cpu_timing_result){
        .ticks=ticks,.key_id=keys[item->operation],.form_id=keys[item->operation],
        .formula_inputs=inputs,.retirement_origin=origin,
        .event_ticks=winner ? (winner==0x30u ? 49u : 38u)+12u*(item->sp & 1u) : 0u},
        4u*fixture->fetches);
}

static lib_i32 x86_core_soft_test_cpu_v30_software_check(const x86_core_soft_test_cpu_v30_software_case *item)
{
    static x86_core_soft_test_cpu_support_v30_memory_fixture fixture;
    const lib_u8 length=x86_core_soft_test_cpu_v30_software_prepare(&fixture,item);
    if (!length) return 1;
    x86_core_soft_cpu_registers expected=fixture.bus.cpu;
    expected.data.eip=(lib_u16)(item->pc+length);
    x86_core_soft_test_cpu_support_v30_memory_plan plan={0};
    x86_core_soft_test_cpu_v30_software_operands(&fixture,item,&plan);
    const lib_bool taken=item->operation <= X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN;
    const lib_bool mode_call=item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRKEM || item->operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN;
    const lib_u8 vector=x86_core_soft_test_cpu_v30_software_vector(item->operation);
    lib_u8 winner=0u;
    if (taken) x86_core_soft_test_cpu_v30_software_entry(&fixture,&expected,&plan,vector,mode_call);
    else {
        if (item->flags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF) expected.data.dr6 |= 0x4000u;
        winner=item->events & 1u ? 2u :
            (item->events & 2u) && (item->flags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) ? 0x30u :
            item->flags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF ? 1u : 0u;
        if (winner) x86_core_soft_test_cpu_v30_software_entry(&fixture,&expected,&plan,winner,LIB_FALSE);
    }
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    if (x86_core_soft_test_cpu_v30_software_nominal(&fixture,item,winner)) return 1;
    if (fixture.bus.execution.stop_requested || fixture.bus.faults ||
        fixture.bus.execution.nmi_pending != ((item->events & 1u) && winner != 2u) ||
        fixture.bus.interrupt != ((item->events & 2u) && winner != 0x30u) ||
        fixture.bus.acknowledgements != (lib_u32)(winner == 0x30u) ||
        fixture.bus.execution.instruction_software_entry != taken ||
        x86_core_soft_test_cpu_support_v30_memory_check_completion(&fixture,LIB_TRUE,LIB_FALSE) ||
        fixture.bus.execution.debug_trap_pending ||
        lib_memory_compare(&fixture.bus.cpu,&expected,sizeof(expected)) ||
        x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_FALSE)) {
        lib_c_printf("V30:SOFTWARE-ARBITRATION:ENTRY op=%u flags=%04x events=%u pc=%x/%x sp=%x/%x flags=%x/%x\n",
            item->operation,item->flags,item->events,fixture.bus.cpu.data.eip,expected.data.eip,
            fixture.bus.cpu.data.sp,expected.data.sp,fixture.bus.cpu.data.flags,expected.data.flags);
        return 1;
    }
    if (!taken) return 0;
    /* A real handler instruction, not a second refresh of the old completion,
     * reopens asynchronous admission; mode calls preserve IE/BRK. */
    x86_core_soft_test_cpu_support_v30_memory_clear_interrupt_trace(&fixture);
    plan=(x86_core_soft_test_cpu_support_v30_memory_plan){0};
    ++expected.data.eip;
    if (expected.data.flags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF) expected.data.dr6 |= 0x4000u;
    winner=item->events & 1u ? 2u :
        (item->events & 2u) && (expected.data.flags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) ? 0x30u :
        expected.data.flags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF ? 1u : 0u;
    if (winner) x86_core_soft_test_cpu_v30_software_entry(&fixture,&expected,&plan,winner,LIB_FALSE);
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    if (fixture.bus.execution.stop_requested || fixture.bus.faults ||
        fixture.bus.execution.nmi_pending ||
        fixture.bus.interrupt != ((item->events & 2u) && winner != 0x30u) ||
        fixture.bus.acknowledgements != (lib_u32)(winner == 0x30u) ||
        fixture.bus.execution.instruction_software_entry ||
        x86_core_soft_test_cpu_support_v30_memory_check_completion(&fixture,LIB_TRUE,LIB_FALSE) ||
        fixture.bus.execution.debug_trap_pending ||
        lib_memory_compare(&fixture.bus.cpu,&expected,sizeof(expected)) ||
        x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_FALSE)) {
        lib_c_printf("V30:SOFTWARE-ARBITRATION:FOLLOW op=%u flags=%04x events=%u winner=%u pc=%x/%x sp=%x/%x\n",
            item->operation,item->flags,item->events,winner,fixture.bus.cpu.data.eip,expected.data.eip,
            fixture.bus.cpu.data.sp,expected.data.sp);
        return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_v30_software_refusals(void)
{
    static x86_core_soft_test_cpu_support_v30_memory_fixture fixture;
    for (lib_u8 operation=0u; operation <= X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN; ++operation)
        for (lib_u8 odd=0u; odd < 2u; ++odd) {
            const x86_core_soft_test_cpu_v30_software_case item={.operation=operation,.pc=0xffffu,.sp=odd ? 1u : 0u,
                .flags=X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF,.events=3u};
            const lib_u8 length=x86_core_soft_test_cpu_v30_software_prepare(&fixture,&item);
            if (!length) return 1;
            x86_core_soft_cpu_registers checkpoint=fixture.bus.cpu;
            x86_core_soft_test_cpu_support_v30_memory_plan plan={0};
            x86_core_soft_test_cpu_v30_software_operands(&fixture,&item,&plan);
            x86_core_soft_cpu_registers entered=checkpoint;
            entered.data.eip=(lib_u16)(item.pc+length);
            x86_core_soft_test_cpu_v30_software_entry(&fixture,&entered,&plan,x86_core_soft_test_cpu_v30_software_vector(operation),
                operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRKEM || operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN);
            x86_core_soft_cpu_instruction_lexeme lexeme;
            if (!x86_core_soft_cpu_execution_preview_lexeme(&fixture.bus.execution,&lexeme) ||
                lexeme.byte_count != length || fixture.reads || fixture.writes || fixture.fetches ||
                fixture.bus.acknowledgements || !fixture.bus.interrupt ||
                !fixture.bus.execution.nmi_pending ||
                lib_memory_compare(&fixture.bus.cpu,&checkpoint,sizeof(checkpoint))) return 1;
            const lib_u32 observations=fixture.observations;
            x86_core_soft_test_cpu_support_v30_memory_clear_interrupt_trace(&fixture);
            x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
            if (fixture.bus.execution.stop_requested || x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_FALSE)) return 1;
            const lib_u32 counts[]={fixture.reads,fixture.writes,fixture.fetches,observations};
            for (lib_u8 kind=0u; kind < sizeof(counts)/sizeof(counts[0]); ++kind)
                for (lib_u32 ordinal=1u; ordinal <= counts[kind]; ++ordinal) {
                    if (!x86_core_soft_test_cpu_v30_software_prepare(&fixture,&item)) return 1;
                    plan=(x86_core_soft_test_cpu_support_v30_memory_plan){0};
                    x86_core_soft_test_cpu_v30_software_operands(&fixture,&item,&plan);
                    entered=checkpoint;
                    entered.data.eip=(lib_u16)(item.pc+length);
                    x86_core_soft_test_cpu_v30_software_entry(&fixture,&entered,&plan,x86_core_soft_test_cpu_v30_software_vector(operation),
                        operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRKEM || operation == X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_CALLN);
                    if (kind == 3u) {
                        const lib_bool prior_entry=fixture.bus.execution.instruction_software_entry;
                        fixture.fail_observe=ordinal;
                        if (x86_core_soft_cpu_execution_preview_lexeme(&fixture.bus.execution,&lexeme) ||
                            fixture.bus.execution.stop_requested || fixture.bus.faults ||
                            fixture.bus.execution.instruction_software_entry != prior_entry ||
                            fixture.reads || fixture.writes || fixture.bus.acknowledgements ||
                            !fixture.bus.interrupt || !fixture.bus.execution.nmi_pending ||
                            lib_memory_compare(&fixture.bus.cpu,&checkpoint,sizeof(checkpoint))) {
                            lib_c_printf("V30:SOFTWARE-ARBITRATION:PREVIEW op=%u odd=%u ordinal=%u\n",
                                operation,odd,ordinal);
                            return 1;
                        }
                        continue;
                    }
                    if (kind == 0u) fixture.fail_read=ordinal;
                    else if (kind == 1u) fixture.fail_write=ordinal;
                    else fixture.fail_fetch=ordinal;
                    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
                    if (!fixture.bus.execution.stop_requested || fixture.bus.faults != 1u ||
                        fixture.bus.execution.timing_result.ticks ||
                        fixture.bus.execution.timing_result.retirement_origin != X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_UNATTRIBUTED ||
                        x86_core_soft_test_cpu_support_v30_memory_check_completion(&fixture,LIB_FALSE,LIB_FALSE) ||
                        fixture.bus.execution.instruction_software_entry ||
                        fixture.bus.acknowledgements || !fixture.bus.interrupt ||
                        !fixture.bus.execution.nmi_pending ||
                        lib_memory_compare(&fixture.bus.cpu,&checkpoint,sizeof(checkpoint)) ||
                        (kind < 2u && x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_TRUE))) {
                        lib_c_printf("V30:SOFTWARE-ARBITRATION:REFUSAL op=%u odd=%u kind=%u ordinal=%u pc=%x/%x flags=%x/%x fault=%u pending=%u/%u plan=%d\n",
                            operation,odd,kind,ordinal,fixture.bus.cpu.data.eip,checkpoint.data.eip,
                            fixture.bus.cpu.data.flags,checkpoint.data.flags,fixture.bus.faults,
                            fixture.bus.execution.nmi_pending,fixture.bus.interrupt,
                            x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_TRUE));
                        return 1;
                    }
                    if (kind == 2u && (fixture.reads || fixture.writes)) return 1;
                }
        }
    return 0;
}

lib_i32 main(void)
{
    const x86_core_soft_test_cpu_v30_software_case witness={.operation=X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_BRK3,.pc=0x100u,.sp=0x701u,
        .flags=X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF,.events=3u};
    if (x86_core_soft_test_cpu_v30_software_check(&witness)) return 1;
    static const lib_u16 pcs[]={0x100u,0xfffeu,0xffffu};
    static const lib_u16 stacks[]={0u,1u,0x700u,0xffffu};
    lib_u32 cases=1u;
    for (lib_u8 operation=0u; operation <= X86_CORE_SOFT_TEST_CPU_V30_SOFTWARE_INDEX_VALID; ++operation)
        for (lib_u8 flags=0u; flags < 8u; ++flags)
            for (lib_u8 events=0u; events < 4u; ++events)
                for (lib_u8 pc=0u; pc < sizeof(pcs)/sizeof(pcs[0]); ++pc)
                    for (lib_u8 sp=0u; sp < sizeof(stacks)/sizeof(stacks[0]); ++sp) {
                        const x86_core_soft_test_cpu_v30_software_case item={.operation=operation,.pc=pcs[pc],.sp=stacks[sp],
                            .flags=(lib_u16)((flags & 1u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u) |
                                (flags & 2u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u) | (flags & 4u ? 0x8d5u : 0u)),
                            .events=events};
                        if (x86_core_soft_test_cpu_v30_software_check(&item)) return 1;
                        ++cases;
                    }
    if (x86_core_soft_test_cpu_v30_software_refusals()) return 1;
    lib_c_printf("V30:SOFTWARE-ARBITRATION:OK cases=%u\n",cases);
    lib_c_printf("V30:NOMINAL-SOFTWARE-CONTROL:OK\n");
    return 0;
}
