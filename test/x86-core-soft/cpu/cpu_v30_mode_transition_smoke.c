#include "lib/types/memory_interface.h"
#include "support/cpu_v30_memory_fixture.h"
#include "lib/types/file_interface.h"

typedef enum x86_core_soft_test_cpu_v30_mode_operation {
    X86_CORE_SOFT_TEST_CPU_V30_MODE_BRKEM, X86_CORE_SOFT_TEST_CPU_V30_MODE_CALLN, X86_CORE_SOFT_TEST_CPU_V30_MODE_RETEM,
    X86_CORE_SOFT_TEST_CPU_V30_MODE_RETI, X86_CORE_SOFT_TEST_CPU_V30_MODE_POP_PSW, X86_CORE_SOFT_TEST_CPU_V30_MODE_NOP
} x86_core_soft_test_cpu_v30_mode_operation;

typedef struct x86_core_soft_test_cpu_v30_mode_case {
    x86_core_soft_test_cpu_v30_mode_operation operation;
    lib_u16 pc, sp, flags, restored, target, segment;
    lib_u8 vector, alias;
} x86_core_soft_test_cpu_v30_mode_case;

static void x86_core_soft_test_cpu_v30_mode_code(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture, lib_u32 base, lib_u16 pc,
    const lib_u8 *code, lib_u8 length)
{
    for (lib_u8 byte = 0u; byte < 16u; ++byte)
        fixture->memory[base+(lib_u16)(pc+byte)] = 0x00u;
    for (lib_u8 byte = 0u; byte < length; ++byte)
        fixture->memory[base+(lib_u16)(pc+byte)] = code[byte];
}

static void x86_core_soft_test_cpu_v30_mode_clear_probes(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture)
{
    lib_memory_set(&fixture->record_count,0,
        sizeof(*fixture)-lib_offsetof(x86_core_soft_test_cpu_support_v30_memory_fixture,record_count));
    fixture->bus.instruction_count = fixture->bus.faults = fixture->bus.delivered_exceptions = 0u;
    fixture->bus.execution.prefetch_valid = LIB_FALSE;
    fixture->bus.execution.prefetch_expected_valid = LIB_FALSE;
    fixture->bus.execution.prefetch_reservation_valid = LIB_FALSE;
}

static lib_u16 x86_core_soft_test_cpu_v30_mode_planned_word(const x86_core_soft_test_cpu_support_v30_memory_fixture *fixture,
    const x86_core_soft_test_cpu_support_v30_memory_plan *plan, lib_u32 address)
{
    lib_u16 value = 0u;
    for (lib_u8 byte = 0u; byte < 2u; ++byte) {
        lib_u8 part = fixture->memory[address+byte];
        for (lib_u8 index = 0u; index < plan->count; ++index) {
            const x86_core_soft_test_cpu_support_v30_memory_expected_transfer *transfer = &plan->transfers[index];
            if (transfer->write && address+byte >= transfer->address &&
                address+byte-transfer->address < transfer->bytes)
                part = (lib_u8)(transfer->value >> (8u*(address+byte-transfer->address)));
        }
        value |= (lib_u16)part << (8u*byte);
    }
    return value;
}

/* Reach write-enabled states by actual BRKEM/CALLN, not by setting the latch. */
static lib_i32 x86_core_soft_test_cpu_v30_mode_prepare(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture, const x86_core_soft_test_cpu_v30_mode_case *item)
{
    static const lib_u8 brkem[] = {0x0fu,0xffu,0x80u};
    static const lib_u8 calln[] = {0xedu,0xedu,0x81u};
    x86_core_soft_test_cpu_support_v30_memory_restart(fixture);
    if (item->operation != X86_CORE_SOFT_TEST_CPU_V30_MODE_BRKEM) {
        x86_core_soft_test_cpu_v30_mode_code(fixture,0x80000u,0x100u,brkem,sizeof(brkem));
        x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,0x200u,0x200u);
        x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,0x202u,0x9000u);
        x86_core_soft_cpu_execution_refresh(&fixture->bus.execution);
        if (fixture->bus.execution.stop_requested || !fixture->bus.execution.nec_md_write_enabled ||
            (fixture->bus.cpu.data.eflags & X86_CORE_SOFT_CPU_NEC_PSW_MD)) return 1;
        if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_RETI || item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_POP_PSW) {
            x86_core_soft_test_cpu_v30_mode_code(fixture,0x90000u,0x200u,calln,sizeof(calln));
            x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,0x204u,0x300u);
            x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,0x206u,0x8000u);
            x86_core_soft_cpu_execution_refresh(&fixture->bus.execution);
            if (fixture->bus.execution.stop_requested ||
                !(fixture->bus.cpu.data.eflags & X86_CORE_SOFT_CPU_NEC_PSW_MD)) return 1;
        }
    }
    fixture->bus.cpu.data.cs.selector = 0x8000u;
    fixture->bus.cpu.data.cs.base = 0x80000u;
    fixture->bus.cpu.data.eip = item->pc;
    fixture->bus.cpu.data.esp = 0x12340000u | item->sp;
    fixture->bus.cpu.data.ebp = 0x23456789u;
    fixture->bus.cpu.data.eax = 0x34569a78u;
    fixture->bus.cpu.data.eflags = 2u | item->flags |
        (item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_BRKEM || item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_RETI ||
         item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_POP_PSW ? X86_CORE_SOFT_CPU_NEC_PSW_MD : 0u);
    const lib_u32 stack_base = item->alias == 1u ? 0x80000u : item->alias == 2u ? 0u : 0x20000u;
    fixture->bus.cpu.data.ss.base = stack_base;
    fixture->bus.cpu.data.ss.selector = (lib_u16)(stack_base >> 4u);
    for (lib_i8 word = -3; word <= 3; ++word)
        x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,stack_base+(lib_u16)(item->sp+2*word),0xa55au);
    const lib_u16 words[] = {item->target,item->segment,item->restored};
    if (item->operation >= X86_CORE_SOFT_TEST_CPU_V30_MODE_RETEM && item->operation <= X86_CORE_SOFT_TEST_CPU_V30_MODE_POP_PSW) {
        for (lib_u8 word = 0u; word < 3u; ++word)
            x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,stack_base+(lib_u16)(item->sp+2u*word),words[word]);
        if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_POP_PSW)
            x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,stack_base+item->sp,item->restored);
    }
    x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,4u*item->vector,0x200u);
    x86_core_soft_test_cpu_support_v30_memory_store_word(fixture,4u*item->vector+2u,0x9000u);
    const lib_u8 code[][3] = {{0x0fu,0xffu,item->vector},{0xedu,0xedu,item->vector},
        {0xedu,0xfdu},{0xcfu},{0x9du},{0x00u}};
    const lib_u8 lengths[] = {3u,3u,2u,1u,1u,1u};
    x86_core_soft_test_cpu_v30_mode_code(fixture,0x80000u,item->pc,code[item->operation],lengths[item->operation]);
    x86_core_soft_test_cpu_v30_mode_clear_probes(fixture);
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_v30_mode_timing(const x86_core_soft_test_cpu_support_v30_memory_fixture *fixture, const x86_core_soft_test_cpu_v30_mode_case *item,
    const x86_core_soft_cpu_registers *before)
{
    static const lib_u32 keys[] = {0x00ff000fu,0x00ed00edu,0x00fd00edu,0xcfu,0x9du};
    static const lib_u8 rows[][2] = {{38u,50u},{38u,58u},{27u,39u},{27u,39u},{8u,12u}};
    lib_u64 clocks = 0u;
    lib_u32 key = X86_CORE_BASE_CPU_RETIREMENT_SOURCE_FORM_UNATTRIBUTED, inputs = 0u;
    x86_core_base_cpu_retirement_timing_origin origin = X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_UNATTRIBUTED;
    if (item->operation != X86_CORE_SOFT_TEST_CPU_V30_MODE_NOP) {
        const lib_bool odd = (before->data.sp & 1u) != 0u;
        key = keys[item->operation];
        clocks = rows[item->operation][odd];
        inputs = X86_CORE_BASE_CPU_TIMING_INPUT_MEMORY;
        if (item->operation != X86_CORE_SOFT_TEST_CPU_V30_MODE_POP_PSW) inputs |= X86_CORE_BASE_CPU_TIMING_INPUT_CONTROL |
            X86_CORE_BASE_CPU_TIMING_INPUT_BRANCH | X86_CORE_BASE_CPU_TIMING_INPUT_BRANCH_TAKEN;
        if (odd) inputs |= X86_CORE_BASE_CPU_TIMING_INPUT_ODD_WORD;
        origin = X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_NOMINAL_SOURCE;
    } else {
        clocks=4u;
        key=0x01000000u;
        inputs=X86_CORE_BASE_CPU_TIMING_INPUT_MODE;
        origin=X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_EMULATION_L2;
    }
    return x86_core_soft_test_cpu_support_v30_memory_check_nominal(fixture,clocks,key,inputs,origin);
}

static lib_i32 x86_core_soft_test_cpu_v30_mode_check(const x86_core_soft_test_cpu_v30_mode_case *item, lib_bool deep)
{
    static x86_core_soft_test_cpu_support_v30_memory_fixture fixture;
    if (x86_core_soft_test_cpu_v30_mode_prepare(&fixture,item)) return 1;
    const x86_core_soft_cpu_registers before = fixture.bus.cpu;
    const lib_bool latch_before = fixture.bus.execution.nec_md_write_enabled;
    x86_core_soft_cpu_registers expected = before;
    x86_core_soft_test_cpu_support_v30_memory_plan plan = {0};
    const lib_bool call = item->operation <= X86_CORE_SOFT_TEST_CPU_V30_MODE_CALLN;
    const lib_bool returning = item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_RETEM || item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_RETI;
    const lib_u8 length = call ? 3u : item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_RETEM ? 2u : 1u;
    const lib_u16 next = (lib_u16)(item->pc+length);
    if (call) {
        const lib_u16 words[] = {(lib_u16)(before.data.flags | 0x7000u),0x8000u,next};
        for (lib_u8 word = 0u; word < 3u; ++word) {
            expected.data.sp -= 2u;
            x86_core_soft_test_cpu_support_v30_memory_plan_transfer(&plan,&fixture,before.data.ss.base+expected.data.sp,2u,LIB_TRUE,words[word]);
        }
        const lib_u16 target = x86_core_soft_test_cpu_v30_mode_planned_word(&fixture,&plan,4u*item->vector);
        const lib_u16 segment = x86_core_soft_test_cpu_v30_mode_planned_word(&fixture,&plan,4u*item->vector+2u);
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(&plan,&fixture,4u*item->vector,2u,LIB_FALSE,target);
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(&plan,&fixture,4u*item->vector+2u,2u,LIB_FALSE,segment);
        expected.data.cs.selector = segment;
        expected.data.cs.base = 16u*segment;
        expected.data.eip = target;
        if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_BRKEM) expected.data.flags &= ~X86_CORE_SOFT_CPU_NEC_PSW_MD;
        else expected.data.flags |= X86_CORE_SOFT_CPU_NEC_PSW_MD;
    } else if (returning) {
        lib_u16 words[3];
        for (lib_u8 word = 0u; word < 3u; ++word)
        {
            const lib_u32 address = before.data.ss.base+(lib_u16)(item->sp+2u*word);
            words[word] = x86_core_soft_test_cpu_v30_mode_planned_word(&fixture,&plan,address);
            x86_core_soft_test_cpu_support_v30_memory_plan_transfer(&plan,&fixture,address,2u,LIB_FALSE,words[word]);
        }
        expected.data.sp += 6u;
        expected.data.cs.selector = words[1];
        expected.data.cs.base = 16u*words[1];
        expected.data.eip = words[0];
        expected.data.eflags = 2u | (words[2] & 0x8fd5u);
    } else {
        expected.data.eip = next;
        if (item->operation == X86_CORE_SOFT_TEST_CPU_V30_MODE_POP_PSW) {
            const lib_u32 address = before.data.ss.base+item->sp;
            const lib_u16 flags = x86_core_soft_test_cpu_v30_mode_planned_word(&fixture,&plan,address);
            x86_core_soft_test_cpu_support_v30_memory_plan_transfer(&plan,&fixture,address,2u,LIB_FALSE,flags);
            expected.data.sp += 2u;
            expected.data.eflags = 2u | (flags & 0x8fd5u);
        }
    }
    lib_u32 observations = 0u;
    if (deep) {
        x86_core_soft_cpu_instruction_lexeme lexeme;
        if (!x86_core_soft_cpu_execution_preview_lexeme(&fixture.bus.execution,&lexeme) ||
            lexeme.byte_count != length || fixture.reads || fixture.writes || fixture.fetches ||
            fixture.phase_count || fixture.bus.faults || fixture.bus.instruction_count ||
            fixture.bus.execution.nec_md_write_enabled != latch_before ||
            lib_memory_compare(&fixture.bus.cpu,&before,sizeof(before))) return 1;
        observations = fixture.observations;
        fixture.record_count = fixture.observations = 0u;
    }
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    if (x86_core_soft_test_cpu_v30_mode_timing(&fixture,item,&before)) return 1;
    const lib_bool latch_after = item->operation != X86_CORE_SOFT_TEST_CPU_V30_MODE_RETEM;
    if (fixture.bus.execution.stop_requested || fixture.bus.faults || fixture.bus.delivered_exceptions ||
        fixture.bus.instruction_count != 1u || fixture.bus.execution.nec_md_write_enabled != latch_after ||
        lib_memory_compare(&fixture.bus.cpu,&expected,sizeof(expected)) ||
        x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_FALSE)) {
        lib_c_printf("V30:MODE-TRANSITION:RESULT op=%u pc=%04x sp=%04x flags=%04x restored=%04x got=%04x/%04x expected=%04x/%04x latch=%u\n",
            item->operation,item->pc,item->sp,item->flags,item->restored,fixture.bus.cpu.data.eip,
            fixture.bus.cpu.data.flags,expected.data.eip,expected.data.flags,fixture.bus.execution.nec_md_write_enabled);
        return 1;
    }
    const lib_u32 counts[] = {fixture.reads,fixture.writes,fixture.fetches,observations};
    if (deep) for (lib_u8 kind = 0u; kind < 4u; ++kind)
        for (lib_u32 part = 1u; part <= counts[kind]; ++part) {
            if (x86_core_soft_test_cpu_v30_mode_prepare(&fixture,item)) return 1;
            if (kind == 0u) fixture.fail_read = part;
            if (kind == 1u) fixture.fail_write = part;
            if (kind == 2u) fixture.fail_fetch = part;
            if (kind == 3u) {
                x86_core_soft_cpu_instruction_lexeme lexeme;
                fixture.fail_observe = part;
                if (x86_core_soft_cpu_execution_preview_lexeme(&fixture.bus.execution,&lexeme) ||
                    fixture.bus.execution.stop_requested || fixture.bus.faults) return 1;
            } else {
                x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
                if (!fixture.bus.execution.stop_requested || !fixture.bus.faults ||
                    fixture.bus.execution.timing_result.ticks ||
                    fixture.bus.execution.timing_result.retirement_origin != X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_UNATTRIBUTED) return 1;
            }
            if (fixture.bus.delivered_exceptions || fixture.bus.execution.nec_md_write_enabled != latch_before ||
                lib_memory_compare(&fixture.bus.cpu,&before,sizeof(before)) ||
                (kind < 2u ? x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_TRUE) :
                    fixture.reads || fixture.writes || fixture.phase_count)) return 1;
        }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_v30_mode_round_trip(lib_u8 source, lib_bool enabled,
    lib_u8 fail_kind, lib_u32 fail_part, lib_u32 *reads, lib_u32 *writes)
{
    const lib_bool nmi = source == 1u, intr = source == 2u, calln = source == 3u;
    static x86_core_soft_test_cpu_support_v30_memory_fixture fixture;
    static const x86_core_soft_cpu_bus_provider provider = {.read_memory=x86_core_soft_test_cpu_support_v30_memory_read,
        .write_memory=x86_core_soft_test_cpu_support_v30_memory_write,.interrupt_pending=x86_core_soft_test_cpu_support_bus_pending,
        .acknowledge_interrupt=x86_core_soft_test_cpu_support_bus_acknowledge};
    const x86_core_soft_test_cpu_v30_mode_case item = {.operation=X86_CORE_SOFT_TEST_CPU_V30_MODE_BRKEM,.pc=0x100u,.sp=0x701u,
        .flags=X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF | (enabled ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u),.vector=0x80u};
    if (x86_core_soft_test_cpu_v30_mode_prepare(&fixture,&item)) return 1;
    const x86_core_soft_cpu_registers initial = fixture.bus.cpu;
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    if (fixture.bus.execution.stop_requested) return 1;
    fixture.bus.execution.bus = &provider;
    const lib_u16 next = calln ? 0x203u : 0x201u;
    x86_core_soft_test_cpu_v30_mode_code(&fixture,0x90000u,0x200u,
        calln ? (const lib_u8[]){0xedu,0xedu,0x30u,0xedu,0xfdu} :
        (const lib_u8[]){0x00u,0xedu,0xfdu},calln ? 5u : 3u);
    const lib_u8 vector = nmi ? 2u : 0x30u;
    x86_core_soft_test_cpu_support_v30_memory_store_word(&fixture,4u*vector,0x300u);
    x86_core_soft_test_cpu_support_v30_memory_store_word(&fixture,4u*vector+2u,0xa000u);
    fixture.memory[0xa0300u] = 0xcfu;
    if (nmi && !x86_core_soft_cpu_request_nmi(&fixture.bus.execution)) return 1;
    fixture.bus.interrupt = intr;
    x86_core_soft_test_cpu_v30_mode_clear_probes(&fixture);
    const x86_core_soft_cpu_registers emulation = fixture.bus.cpu;
    const lib_bool delivered = nmi || (intr && enabled) || calln;
    x86_core_soft_test_cpu_support_v30_memory_plan plan = {0};
    if (delivered) {
        const lib_u16 frame[] = {(lib_u16)(emulation.data.flags | 0x7000u),0x9000u,next};
        for (lib_u8 word = 0u; word < 3u; ++word)
            x86_core_soft_test_cpu_support_v30_memory_plan_transfer(&plan,&fixture,
                0x20000u+(lib_u16)(emulation.data.sp-2u-2u*word),2u,LIB_TRUE,frame[word]);
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(&plan,&fixture,4u*vector,2u,LIB_FALSE,0x300u);
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(&plan,&fixture,4u*vector+2u,2u,LIB_FALSE,0xa000u);
    }
    if (fail_kind == 1u) fixture.fail_read = fail_part;
    if (fail_kind == 2u) fixture.fail_write = fail_part;
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    if (fail_part) {
        x86_core_soft_cpu_registers rollback = emulation;
        if (!calln) rollback.data.eip = next;
        return !fixture.bus.execution.stop_requested || !fixture.bus.faults ||
            fixture.bus.delivered_exceptions || !fixture.bus.execution.nec_md_write_enabled ||
            lib_memory_compare(&fixture.bus.cpu,&rollback,sizeof(rollback)) ||
            x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_TRUE);
    }
    *reads = fixture.reads;
    *writes = fixture.writes;
    if (fixture.bus.execution.stop_requested || !fixture.bus.execution.nec_md_write_enabled ||
        fixture.bus.cpu.data.bp != initial.data.bp || fixture.bus.cpu.data.ds.base != initial.data.ds.base ||
        fixture.bus.cpu.data.cs.selector != (delivered ? 0xa000u : 0x9000u) ||
        fixture.bus.cpu.data.eip != (delivered ? 0x300u : next) ||
        !!(fixture.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD) != delivered ||
        fixture.bus.acknowledgements != (lib_u32)(intr && enabled) ||
        fixture.bus.cpu.data.sp != (lib_u16)(item.sp-(delivered ? 12u : 6u)) ||
        fixture.bus.cpu.data.flags != (lib_u16)((emulation.data.flags |
            (delivered ? X86_CORE_SOFT_CPU_NEC_PSW_MD : 0u)) &
            (delivered && !calln ? ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF) : LIB_UINT16_MAX)) ||
        x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture,&plan,LIB_FALSE)) return 1;
    if (delivered) {
        x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
        if (fixture.bus.execution.stop_requested || fixture.bus.cpu.data.eip != next ||
            fixture.bus.cpu.data.cs.selector != 0x9000u ||
            (fixture.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD) ||
            fixture.bus.cpu.data.sp != (lib_u16)(item.sp-6u)) return 1;
    }
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    x86_core_soft_cpu_registers expected = initial;
    expected.data.eip += 3u;
    if (fixture.bus.execution.stop_requested || fixture.bus.execution.nec_md_write_enabled ||
        lib_memory_compare(&fixture.bus.cpu,&expected,sizeof(expected))) return 1;
    /* RETEM must lock MD again: a subsequent native POP PSW cannot clear it. */
    fixture.memory[0x80103u] = 0x9du;
    x86_core_soft_test_cpu_support_v30_memory_store_word(&fixture,0x20000u+fixture.bus.cpu.data.sp,0u);
    x86_core_soft_test_cpu_v30_mode_clear_probes(&fixture);
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    return fixture.bus.execution.stop_requested || fixture.bus.execution.nec_md_write_enabled ||
        fixture.bus.cpu.data.flags != 0x8002u;
}

static lib_i32 x86_core_soft_test_cpu_v30_mode_guards(void)
{
    static x86_core_soft_test_cpu_support_v30_memory_fixture fixture;
    const x86_core_soft_test_cpu_v30_mode_case item = {.operation=X86_CORE_SOFT_TEST_CPU_V30_MODE_CALLN,.pc=0x100u,.sp=0x700u,.vector=0x81u};
    if (x86_core_soft_test_cpu_v30_mode_prepare(&fixture,&item)) return 1;
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    const x86_core_soft_cpu_registers before = fixture.bus.cpu;
    x86_core_soft_test_cpu_v30_mode_code(&fixture,fixture.bus.cpu.data.cs.base,(lib_u16)fixture.bus.cpu.data.eip,
        (const lib_u8[]){0x0fu,0xffu,0x80u},3u);
    x86_core_soft_test_cpu_v30_mode_clear_probes(&fixture);
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    if (!fixture.bus.execution.stop_requested || !fixture.bus.execution.nec_md_write_enabled ||
        fixture.bus.delivered_exceptions || fixture.reads || fixture.writes ||
        lib_memory_compare(&fixture.bus.cpu,&before,sizeof(before))) return 1;
    static const lib_u8 reserved[] = {0x08u,0x10u,0x18u,0x20u,0x28u,0x30u,
        0x38u,0xcbu,0xd9u,0xddu,0xfdu};
    for (lib_u8 index = 0u; index < sizeof(reserved); ++index) {
        const x86_core_soft_test_cpu_v30_mode_case nop = {.operation=X86_CORE_SOFT_TEST_CPU_V30_MODE_NOP,.pc=0x100u,.sp=0x700u};
        if (x86_core_soft_test_cpu_v30_mode_prepare(&fixture,&nop)) return 1;
        fixture.memory[0x80100u] = reserved[index];
        const x86_core_soft_cpu_registers unchanged = fixture.bus.cpu;
        x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
        if (!fixture.bus.execution.stop_requested || fixture.bus.delivered_exceptions ||
            fixture.reads || fixture.writes || !fixture.bus.execution.nec_md_write_enabled ||
            lib_memory_compare(&fixture.bus.cpu,&unchanged,sizeof(unchanged))) return 1;
    }
    for (lib_u16 suffix = 0u; suffix < 256u; ++suffix) {
        if (suffix == 0xedu || suffix == 0xfdu) continue;
        const x86_core_soft_test_cpu_v30_mode_case nop = {.operation=X86_CORE_SOFT_TEST_CPU_V30_MODE_NOP,.pc=0xffffu,.sp=0x701u};
        if (x86_core_soft_test_cpu_v30_mode_prepare(&fixture,&nop)) return 1;
        x86_core_soft_test_cpu_v30_mode_code(&fixture,0x80000u,0xffffu,
            (const lib_u8[]){0xedu,(lib_u8)suffix},2u);
        const x86_core_soft_cpu_registers unchanged = fixture.bus.cpu;
        x86_core_soft_cpu_instruction_lexeme lexeme;
        if (x86_core_soft_cpu_execution_preview_lexeme(&fixture.bus.execution,&lexeme)) return 1;
        x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
        if (!fixture.bus.execution.stop_requested || fixture.bus.delivered_exceptions ||
            fixture.reads || fixture.writes || !fixture.bus.execution.nec_md_write_enabled ||
            lib_memory_compare(&fixture.bus.cpu,&unchanged,sizeof(unchanged))) return 1;
    }
    for (lib_u8 native = 0u; native < 2u; ++native) {
        if (x86_core_soft_test_cpu_v30_mode_prepare(&fixture,&item)) return 1;
        if (native) x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
        x86_core_soft_cpu_state_reset(&fixture.bus.execution);
        if (fixture.bus.execution.nec_md_write_enabled ||
            !(fixture.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD)) return 1;
    }
    /* Context initialization, like reset, cannot inherit an old invocation. */
    fixture.bus.execution.nec_md_write_enabled = LIB_TRUE;
    x86_core_soft_cpu_execution_context_initialize(&fixture.bus.execution,
        &fixture.bus.cpu,&fixture.bus.instructions,&x86_core_soft_test_cpu_support_bus_provider,&fixture.bus);
    if (fixture.bus.execution.nec_md_write_enabled) return 1;
    return 0;
}

lib_i32 main(void)
{
    static const lib_u16 pcs[] = {0x100u,1u,0xfffeu,0xffffu};
    static const lib_u16 stacks[] = {0x700u,0x701u,0u,1u,0xffffu};
    static const lib_u16 targets[] = {0u,1u,0x8000u,0xffffu};
    static const lib_u16 bits[] = {X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF,
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF};
    lib_u32 cases = 0u;
    for (lib_u8 operation = X86_CORE_SOFT_TEST_CPU_V30_MODE_BRKEM; operation <= X86_CORE_SOFT_TEST_CPU_V30_MODE_CALLN; ++operation)
        for (lib_u16 flags = 0u; flags < 256u; ++flags) {
            lib_u16 psw = 0u;
            for (lib_u8 bit = 0u; bit < sizeof(bits)/sizeof(bits[0]); ++bit)
                if (flags & (1u << bit)) psw |= bits[bit];
            for (lib_u16 vector = 0u; vector < 256u; ++vector) {
                const x86_core_soft_test_cpu_v30_mode_case item = {.operation=(x86_core_soft_test_cpu_v30_mode_operation)operation,
                    .pc=0x100u,.sp=0x701u,.flags=psw,.vector=(lib_u8)vector};
                if (x86_core_soft_test_cpu_v30_mode_check(&item,LIB_FALSE)) return 1;
                ++cases;
            }
        }
    for (lib_u8 operation = X86_CORE_SOFT_TEST_CPU_V30_MODE_RETEM; operation <= X86_CORE_SOFT_TEST_CPU_V30_MODE_POP_PSW; ++operation)
        for (lib_u32 flags = 0u; flags < 65536u; ++flags) {
            const x86_core_soft_test_cpu_v30_mode_case item = {.operation=(x86_core_soft_test_cpu_v30_mode_operation)operation,
                .pc=0x100u,.sp=0x701u,.restored=(lib_u16)flags,.target=0x300u,.segment=0x9000u};
            if (x86_core_soft_test_cpu_v30_mode_check(&item,LIB_FALSE)) return 1;
            ++cases;
        }
    for (lib_u8 operation = X86_CORE_SOFT_TEST_CPU_V30_MODE_BRKEM; operation <= X86_CORE_SOFT_TEST_CPU_V30_MODE_NOP; ++operation)
        for (lib_u8 pc = 0u; pc < sizeof(pcs)/sizeof(pcs[0]); ++pc)
            for (lib_u8 stack = 0u; stack < sizeof(stacks)/sizeof(stacks[0]); ++stack)
                for (lib_u8 value = 0u; value < sizeof(targets)/sizeof(targets[0]); ++value) {
                    const x86_core_soft_test_cpu_v30_mode_case item = {.operation=(x86_core_soft_test_cpu_v30_mode_operation)operation,
                        .pc=pcs[pc],.sp=stacks[stack],.flags=0x0ed5u,
                        .restored=targets[value] | 0x0ed5u,.target=targets[value],
                        .segment=targets[3u-value],.vector=(lib_u8)targets[value]};
                    if (x86_core_soft_test_cpu_v30_mode_check(&item,LIB_TRUE)) return 1;
                    ++cases;
                }
    for (lib_u8 alias = 1u; alias <= 2u; ++alias)
        for (lib_u8 operation = X86_CORE_SOFT_TEST_CPU_V30_MODE_BRKEM; operation <= X86_CORE_SOFT_TEST_CPU_V30_MODE_NOP; ++operation)
            for (lib_u8 odd = 0u; odd < 2u; ++odd) {
                const lib_u16 offset = operation <= X86_CORE_SOFT_TEST_CPU_V30_MODE_CALLN ? 6u : 1u;
                const x86_core_soft_test_cpu_v30_mode_case item = {.operation=(x86_core_soft_test_cpu_v30_mode_operation)operation,
                    .pc=0x101u,.sp=(lib_u16)((alias == 1u ? 0x101u : 0x200u)+offset+odd),
                    .flags=0x0ed5u,.restored=0x8ed5u,.target=0x300u,.segment=0x9000u,
                    .vector=0x80u,.alias=alias};
                if (x86_core_soft_test_cpu_v30_mode_check(&item,LIB_TRUE)) return 1;
                ++cases;
            }
    for (lib_u8 source = 0u; source < 4u; ++source)
        for (lib_u8 enabled = 0u; enabled < 2u; ++enabled) {
            lib_u32 reads = 0u, writes = 0u;
            if (x86_core_soft_test_cpu_v30_mode_round_trip(source,enabled != 0u,0u,0u,&reads,&writes)) return 1;
            for (lib_u8 kind = 1u; kind <= 2u; ++kind)
                for (lib_u32 part = 1u; part <= (kind == 1u ? reads : writes); ++part)
                    if (x86_core_soft_test_cpu_v30_mode_round_trip(source,enabled != 0u,kind,part,&reads,&writes)) return 1;
            ++cases;
        }
    if (x86_core_soft_test_cpu_v30_mode_guards()) return 1;
    lib_c_printf("V30:MODE-TRANSITION:OK cases=%u\n",cases);
    lib_c_printf("V30:NOMINAL-SOFTWARE-CONTROL:OK\n");
    return 0;
}
