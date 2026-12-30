#include "lib/types/scalar_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "support/instruction_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_boot_protected(ibmpc_hardware_test_board_base_support_instruction *state)
{
    static const lib_u8 pointer[] = {0x37u,0u,0u,0x03u,0u,0u};
    static const lib_u8 gdt[] = {0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0,
        0xffu,0xffu,0,0x40u,0,0x92u,0,0,
        0xffu,0xffu,0,0x50u,0,0x92u,0,0,
        0xffu,0xffu,0,0x50u,0,0x98u,0,0,
        0xffu,0xffu,0,0x50u,0,0x12u,0,0};
    static const lib_u8 boot[] = {0x0fu,1u,0x16u,0,1u,0xb8u,1u,0,
        0x0fu,1u,0xf0u,0xb8u,0x10u,0,0x8eu,0xd8u,0x8eu,0xc0u,
        0xb8u,0x18u,0,0x8eu,0xd0u,0xbcu,0,0x80u,0xeau,0,0,8u,0};
    x86_core_base_machine_run_result result;
    return x86_core_base_machine_memory_write(state->machine,0x100u,pointer,sizeof(pointer)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine,0x300u,gdt,sizeof(gdt)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine,0u,boot,sizeof(boot)) == LIB_STATUS_OK &&
        x86_core_base_machine_run(state->machine,(x86_core_base_machine_run_budget){10u,0u},&result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.executed == 10u;
}

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_limit(ibmpc_hardware_test_board_base_support_instruction *state,
    lib_u16 limit, lib_bool expdown)
{
    const lib_u8 encoded_limit[] = {(lib_u8)limit, (lib_u8)(limit >> 8)};
    const lib_u8 access = expdown ? 0x96u : 0x92u;
    const x86_core_base_cpu_debug_register_patch segment = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS),
        .values = { [X86_CORE_BASE_CPU_DEBUG_SS] = 0x18u }
    };
    return x86_core_base_machine_memory_write(state->machine, 0x318u, encoded_limit,
        sizeof(encoded_limit)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine, 0x31du, &access, 1u) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_patch_registers(state->machine, &segment) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_gprs_same_except_esp(const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return before->eax == after->eax &&
        before->ecx == after->ecx &&
        before->edx == after->edx &&
        before->ebx == after->ebx &&
        before->ebp == after->ebp &&
        before->esi == after->esi &&
        before->edi == after->edi;
}

static const x86_core_base_cpu_debug_segment_snapshot *ibmpc_hardware_test_board_base_legacy_sreg_stack_target(const x86_core_base_cpu_debug_cpu_snapshot *cpu,
    lib_u8 target)
{
    if (target == 0u)
        return &cpu->es;
    if (target == 1u)
        return &cpu->ss;
    return &cpu->ds;
}

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_non_target_sregs_same(const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after, lib_u8 target)
{
    return (target == 0u || lib_memory_compare(&before->es, &after->es,
        sizeof(before->es)) == 0) &&
        lib_memory_compare(&before->cs, &after->cs,
        sizeof(before->cs)) == 0 &&
        (target == 1u || lib_memory_compare(&before->ss, &after->ss,
        sizeof(before->ss)) == 0) &&
        (target == 2u || lib_memory_compare(&before->ds, &after->ds,
        sizeof(before->ds)) == 0) &&
        lib_memory_compare(&before->fs, &after->fs,
        sizeof(before->fs)) == 0 &&
        lib_memory_compare(&before->gs, &after->gs,
        sizeof(before->gs)) == 0;
}

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_real_cache(const x86_core_base_cpu_debug_segment_snapshot *sreg, lib_u16 selector)
{
    return sreg->selector == selector &&
        sreg->base == (lib_u32)selector << 4u && sreg->limit == 0xffffu &&
        !sreg->executable && sreg->writable &&
        !sreg->big && !sreg->expdown;
}

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_test_protected_ss_null(void)
{
    ibmpc_hardware_test_board_base_support_instruction state; x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic; x86_core_base_cpu_debug_cpu_snapshot before,after;
    lib_u16 selector=0u; lib_i32 failed=!ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,&state);
    if(!failed) failed|=!ibmpc_hardware_test_board_base_legacy_sreg_stack_boot_protected(&state);
    if(!failed) {
        failed|=x86_core_base_machine_memory_write(state.machine,0xc000u,&selector,2u)!=LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine,0x2000u,(lib_u8[]){0x17u},1u)!=LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){1u,0u},&result), &result) ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine,&diagnostic)!=LIB_STATUS_OK ||
            diagnostic.first_fault.valid || !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) || after.eip!=0u ||
            after.esp!=before.esp || after.eflags!=before.eflags ||
            !ibmpc_hardware_test_board_base_legacy_sreg_stack_gprs_same_except_esp(&before, &after) ||
            !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
    }
    x86_core_base_machine_destroy(state.machine); return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_test_protected_rejects(void)
{
    static const lib_u8 opcodes[] = {0x07u,0x17u,0x1fu};
    static const lib_u16 selectors[] = {0x28u,0x23u,0x30u};
    lib_u8 target,kind;
    for(target=0u;target!=3u;++target) for(kind=0u;kind!=3u;++kind) {
        ibmpc_hardware_test_board_base_support_instruction state; x86_core_base_machine_run_result result;
        x86_core_base_cpu_diagnostic diagnostic; x86_core_base_cpu_debug_cpu_snapshot before,after;
        lib_u16 selector=selectors[kind], observed=0u;
        lib_i32 failed=!ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,&state);
        if(!failed) failed|=!ibmpc_hardware_test_board_base_legacy_sreg_stack_boot_protected(&state);
        if(!failed) {
            failed|=x86_core_base_machine_memory_write(state.machine,0xc000u,&selector,2u)!=LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine,0x2000u,&opcodes[target],1u)!=LIB_STATUS_OK ||
                x86_core_base_machine_debug_capture_cpu_snapshot(state.machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
                !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(state.machine,
                    (x86_core_base_machine_run_budget){1u,0u},&result), &result) ||
                x86_core_base_machine_debug_capture_cpu_snapshot(state.machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                x86_core_base_machine_get_cpu_diagnostic(state.machine,&diagnostic)!=LIB_STATUS_OK ||
                diagnostic.first_fault.valid || !diagnostic.last_delivered_exception.valid ||
                !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) || after.eip!=0u ||
                after.esp!=before.esp || after.eax!=before.eax || after.ecx!=before.ecx ||
                after.edx!=before.edx || after.ebx!=before.ebx || after.ebp!=before.ebp ||
                after.esi!=before.esi || after.edi!=before.edi || after.eflags!=before.eflags ||
                !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after) ||
                x86_core_base_machine_memory_inspect(state.machine,0xc000u,(void *)lib_pointer_to_uptr(&(observed)),2u)!=LIB_STATUS_OK || observed!=selector;
        }
        x86_core_base_machine_destroy(state.machine);if(failed)return 0;
    }return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_test_protected_stack_limits(void)
{
    static const lib_u8 opcodes[] = {0x06u,0x07u};
    lib_u8 form;
    for(form=0u;form!=2u;++form) {
        ibmpc_hardware_test_board_base_support_instruction state; x86_core_base_machine_run_result result;
        x86_core_base_cpu_diagnostic diagnostic; x86_core_base_cpu_debug_cpu_snapshot before,after;
        lib_u16 image=0xbe5au; lib_u32 candidate=form==0u?0xbffeu:0xc000u;
        lib_i32 failed=!ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,&state);
        if(!failed) failed|=!ibmpc_hardware_test_board_base_legacy_sreg_stack_boot_protected(&state);
        if(!failed) {
            failed |= !ibmpc_hardware_test_board_base_legacy_sreg_stack_limit(&state,
                form == 0u ? 0xffffu : 0x7fffu, form == 0u) ||
                x86_core_base_machine_memory_write(state.machine,candidate,&image,2u)!=LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine,0x2000u,&opcodes[form],1u)!=LIB_STATUS_OK ||
                x86_core_base_machine_debug_capture_cpu_snapshot(state.machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
                !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(state.machine,
                    (x86_core_base_machine_run_budget){1u,0u},&result), &result) ||
                x86_core_base_machine_debug_capture_cpu_snapshot(state.machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                x86_core_base_machine_get_cpu_diagnostic(state.machine,&diagnostic)!=LIB_STATUS_OK ||
                diagnostic.first_fault.valid || !diagnostic.last_delivered_exception.valid ||
                !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
                after.eip!=0u || after.esp!=before.esp ||
                after.eflags!=before.eflags || lib_memory_compare(&before.es,&after.es,sizeof(before.es))!=0 ||
                !ibmpc_hardware_test_board_base_legacy_sreg_stack_gprs_same_except_esp(&before, &after) ||
                !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after) ||
                x86_core_base_machine_memory_inspect(state.machine,candidate,(void *)lib_pointer_to_uptr(&(image)),2u)!=LIB_STATUS_OK || image!=0xbe5au;
        }
        x86_core_base_machine_destroy(state.machine);if(failed)return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_legacy_sreg_stack_test_irq(void)
{
    static const lib_u8 codes[][3]={{0x17u,0x90u},{0x07u,0x90u},{0x1fu,0x90u},{0x06u,0x90u}};
    static const lib_u8 frame[] = {2u,1u,1u,1u}; static const lib_u8 halt=0xf4u;
    lib_u8 form;
    for(form=0u;form!=4u;++form) {
        ibmpc_hardware_test_board_base_support_instruction state; ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
        x86_core_base_machine_run_result result; x86_core_base_cpu_debug_cpu_snapshot before,after;
        lib_u16 off=0x100u,seg=0u,ip=0u,sel=0u,image=0u;
        lib_i32 failed=!ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,&state);
        if(!failed) {
            const x86_core_base_cpu_debug_register_patch registers = {
                .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
                .values = { [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
                    [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 0x202u }
            };
            failed |= x86_core_base_machine_debug_patch_registers(state.machine, &registers) != LIB_STATUS_OK;
            if(!failed && form!=3u) failed|=x86_core_base_machine_memory_write(state.machine,0x8000u,&sel,2u)!=LIB_STATUS_OK;
            if(!failed) failed|=x86_core_base_machine_memory_write(state.machine,0u,codes[form],2u)!=LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine,0x80u,&off,2u)!=LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine,0x82u,&seg,2u)!=LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine,0x100u,&halt,1u)!=LIB_STATUS_OK;
        }
        if(!failed) {
            lib_memory_set(&source,0,sizeof(source));
            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
        }
        if(!failed) {
            ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
            ibmpc_hardware_test_board_base_pic_bind_source(&source,state.board->shared_pic_master,state.board->shared_pic_slave,0u);
            ibmpc_hardware_board_base_pic_irq_source_assert(source);
            failed|=x86_core_base_machine_run(state.machine,(x86_core_base_machine_run_budget){3u,0u},&result)!=LIB_STATUS_OK ||
                result.reason!=X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
                x86_core_base_machine_debug_capture_cpu_snapshot(state.machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_read(state.machine,after.ss.base+(lib_u16)after.esp,(void *)lib_pointer_to_uptr(&(ip)),2u)!=LIB_STATUS_OK ||
                after.eip!=0x101u || ip!=frame[form] || !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) ||
                (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u) ||
                !ibmpc_hardware_test_board_base_legacy_sreg_stack_gprs_same_except_esp(&before, &after) ||
                (form==3u && (after.esp!=0x7ff8u ||
                !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after) ||
                x86_core_base_machine_memory_read(state.machine,
                0x7ffeu,(void *)lib_pointer_to_uptr(&(image)),2u)!=LIB_STATUS_OK ||
                image!=before.es.selector)) ||
                (form!=3u && (after.esp!=0x7ffcu ||
                !ibmpc_hardware_test_board_base_legacy_sreg_stack_non_target_sregs_same(&before,&after,
                form==0u?1u:form==1u?0u:2u) ||
                !ibmpc_hardware_test_board_base_legacy_sreg_stack_real_cache(ibmpc_hardware_test_board_base_legacy_sreg_stack_target(&after,
                form==0u?1u:form==1u?0u:2u), 0u)));
            ibmpc_hardware_board_base_pic_irq_source_deassert(source);
        }
        x86_core_base_machine_destroy(state.machine);if(failed)return 0;
    }return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_legacy_sreg_stack_test_protected_ss_null()) {
        lib_c_printf("LEGACY-SREG-STACK-BOARD stage=ss-null\n"); return 1;
    }
    if (!ibmpc_hardware_test_board_base_legacy_sreg_stack_test_protected_rejects()) {
        lib_c_printf("LEGACY-SREG-STACK-BOARD stage=rejects\n"); return 1;
    }
    if (!ibmpc_hardware_test_board_base_legacy_sreg_stack_test_protected_stack_limits()) {
        lib_c_printf("LEGACY-SREG-STACK-BOARD stage=stack-limits\n"); return 1;
    }
    if (!ibmpc_hardware_test_board_base_legacy_sreg_stack_test_irq()) {
        lib_c_printf("LEGACY-SREG-STACK-BOARD stage=irq\n"); return 1;
    }
    lib_c_printf("LEGACY-SREG-STACK-BOARD:OK\n");
    return 0;
}
