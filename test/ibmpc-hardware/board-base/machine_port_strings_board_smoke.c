#include "lib/types/file_interface.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
typedef struct ibmpc_hardware_test_board_base_port_strings_board_probe {
    lib_u32 input;
    lib_u32 reads;
    lib_u32 writes;
    lib_u32 last_write;
} ibmpc_hardware_test_board_base_port_strings_board_probe;

static lib_status ibmpc_hardware_test_board_base_port_strings_board_read(void *opaque, lib_u16 port, lib_u64 tick,
    lib_u32 *value)
{
    (void)tick;
    ibmpc_hardware_test_board_base_port_strings_board_probe *probe = (ibmpc_hardware_test_board_base_port_strings_board_probe *)opaque;

    if (port != 0x00e0u) return LIB_STATUS_INVALID_ARGUMENT;
    ++probe->reads;
    *value = probe->input;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_test_board_base_port_strings_board_write(void *opaque, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_test_board_base_port_strings_board_probe *probe = (ibmpc_hardware_test_board_base_port_strings_board_probe *)opaque;

    (void)access_bytes;
    if (port != 0x00e0u) return LIB_STATUS_INVALID_ARGUMENT;
    ++probe->writes;
    probe->last_write = value;
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_port_strings_board_prepare(x86_core_base_machine_context **out_machine,
    ibmpc_hardware_test_board_base_port_strings_board_probe *probe,
    ibmpc_hardware_board_base_state **out_board)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const x86_core_base_machine_port_provider provider = {
        ibmpc_hardware_test_board_base_port_strings_board_read, ibmpc_hardware_test_board_base_port_strings_board_write
    };
    const x86_core_base_cpu_debug_register_patch patch = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = {
            [X86_CORE_BASE_CPU_DEBUG_DS] = 0x2000u,
            [X86_CORE_BASE_CPU_DEBUG_ES] = 0x3000u,
            [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
            [X86_CORE_BASE_CPU_DEBUG_EDX] = 0x778800e0u,
            [X86_CORE_BASE_CPU_DEBUG_ESI] = 0x10u,
            [X86_CORE_BASE_CPU_DEBUG_EDI] = 0x20u,
            [X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11220003u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF
        }
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, out_board) != LIB_STATUS_OK;

    if (!failed)
        failed = x86_core_base_machine_install_port_provider(machine, 0x00e0u,
            0x00e0u, &provider, probe) != LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_patch_registers(machine, &patch) != LIB_STATUS_OK;
    if (failed) {
        x86_core_base_machine_destroy(machine);
        if (out_board != LIB_NULL) *out_board = LIB_NULL;
        return 0;
    }
    *out_machine = machine;
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_port_strings_board_irq(lib_bool input, lib_bool repeat)
{
    static const lib_u8 ins[] = {0x6cu,0x90u};
    static const lib_u8 outs[] = {0x6eu,0x90u};
    static const lib_u8 rep_ins[] = {0xf3u,0x6cu,0x90u};
    static const lib_u8 rep_outs[] = {0xf3u,0x6eu,0x90u};
    static const lib_u8 hlt = 0xf4u;
    const lib_u8 *code = repeat ? (input ? rep_ins : rep_outs) :
        (input ? ins : outs);
    lib_u8 bytes = repeat ? 3u : 2u;
    const lib_u8 source[] = {0x5au,0x6bu,0x7cu};
    ibmpc_hardware_test_board_base_port_strings_board_probe probe = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u16 offset = 0x100u, segment = 0u, frame_ip = 0xffffu;
    lib_u8 observed = 0u;
    lib_i32 failed = !ibmpc_hardware_test_board_base_port_strings_board_prepare(&machine, &probe, &board);

    probe.input = source[0];
    if (!failed)
        failed = x86_core_base_machine_memory_write(machine, 0x20010u, source,
            sizeof(source)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x80u, &offset,
                sizeof(offset)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x82u, &segment,
                sizeof(segment)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x100u, &hlt,
                sizeof(hlt)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0u, code, bytes) != LIB_STATUS_OK;
    if (!failed) {
        ibmpc_hardware_test_board_base_pic_program_vector(board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&irq, board->shared_pic_master,
            board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(irq);
        failed = x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){repeat ? 4u : 2u,0u}, &result) !=
            LIB_STATUS_OK || result.reason !=
            X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_memory(machine,
                after.ss.base + (lib_u16)after.esp, &frame_ip,
                sizeof(frame_ip)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_memory(machine,
                input ? 0x30020u : 0x20010u, &observed,
                sizeof(observed)) != LIB_STATUS_OK;
        ibmpc_hardware_board_base_pic_irq_source_deassert(irq);
    }
    if (!failed)
        failed = after.eip != 0x101u || frame_ip != (repeat ? 0u : 1u) ||
            after.esi != (input ? 0x10u : 0x11u) ||
            after.edi != (input ? 0x21u : 0x20u) ||
            after.ecx != (repeat ? 0x11220002u : 0x11220003u) ||
            after.eflags != 0u ||
            probe.reads != (input ? 1u : 0u) ||
            probe.writes != (input ? 0u : 1u) ||
            (!input && probe.last_write != source[0]) ||
            observed != source[0] ||
            !(ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0bu) &
                IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u)) ||
            (ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0au) &
                IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u));
    x86_core_base_machine_destroy(machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_port_strings_board_protected(lib_bool input, lib_bool repeat)
{
    static const lib_u8 pointer[] = {0x27u,0,0,0x03u,0,0};
    static const lib_u8 bootstrap[] = {
        0x0fu,0x01u,0x16u,0,1u, 0xb8u,1u,0, 0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0,0x8eu,0xd8u, 0xb8u,0x18u,0,0x8eu,0xc0u,
        0xb8u,0x20u,0,0x8eu,0xd0u, 0xbcu,0,0x80u,
        0xeau,0,0,8u,0
    };
    static const lib_u8 ins[] = {0x6cu}, outs[] = {0x6eu};
    static const lib_u8 rep_ins[] = {0xf3u,0x6cu};
    static const lib_u8 rep_outs[] = {0xf3u,0x6eu};
    const lib_u8 *code = repeat ? (input ? rep_ins : rep_outs) :
        (input ? ins : outs);
    lib_u8 bytes = repeat ? 2u : 1u;
    lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0, 0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0,
        0xffu,0xffu,0,0x40u,0,0x92u,0,0,
        0xffu,0xffu,0,0x50u,0,0x92u,0,0
    };
    const lib_u8 source[] = {0x5au,0x6bu};
    const lib_u8 destination[] = {0xa5u,0xb6u};
    ibmpc_hardware_test_board_base_port_strings_board_probe probe = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_debug_register_patch entry = {0};
    x86_core_base_cpu_debug_register_patch patch = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_machine_run_result result = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_port_strings_board_prepare(&machine, &probe, LIB_NULL);

    gdt[input ? 24u : 16u] = repeat ? 0x10u : 0x0fu;
    gdt[input ? 25u : 17u] = 0u;
    if (!failed) {
        entry.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP);
        failed = x86_core_base_machine_debug_patch_registers(machine, &entry) !=
            LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x100u, pointer,
                sizeof(pointer)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x300u, gdt,
                sizeof(gdt)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0u, bootstrap,
                sizeof(bootstrap)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x2000u, code,
                bytes) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){11u,0u},
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 11u;
    }
    if (!failed) {
        patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
        patch.values[X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11220003u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EDX] = 0x00e0u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ESI] = 0x10u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EDI] = 0x10u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF;
        probe.input = source[0];
        failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
            LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x3010u, source,
                sizeof(source)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x4010u, destination,
                sizeof(destination)) != LIB_STATUS_OK;
    }
    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(
            machine, (x86_core_base_machine_run_budget){repeat ? 2u : 1u,0u},
            &result), &result) ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
    }
    if (!failed)
        failed = diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
            after.eip != 0u ||
            after.ecx != (repeat ? 0x11220002u : 0x11220003u) ||
            after.esi != (repeat && !input ? 0x11u : 0x10u) ||
            after.edi != (repeat && input ? 0x11u : 0x10u) ||
            after.eflags != X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF ||
            probe.reads != (repeat && input ? 1u : 0u) ||
            probe.writes != (repeat && !input ? 1u : 0u) ||
            (repeat && !input && probe.last_write != source[0]);
    x86_core_base_machine_destroy(machine);
    return !failed;
}

lib_i32 main(void)
{
#define IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(call) do { if (!(call)) { lib_c_printf("Failed: %s\n", #call); return 1; } } while (0)
    IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(ibmpc_hardware_test_board_base_port_strings_board_irq(LIB_TRUE, LIB_FALSE));
    IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(ibmpc_hardware_test_board_base_port_strings_board_irq(LIB_FALSE, LIB_FALSE));
    IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(ibmpc_hardware_test_board_base_port_strings_board_irq(LIB_TRUE, LIB_TRUE));
    IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(ibmpc_hardware_test_board_base_port_strings_board_irq(LIB_FALSE, LIB_TRUE));
    IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(ibmpc_hardware_test_board_base_port_strings_board_protected(LIB_TRUE, LIB_FALSE));
    IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(ibmpc_hardware_test_board_base_port_strings_board_protected(LIB_FALSE, LIB_FALSE));
    IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(ibmpc_hardware_test_board_base_port_strings_board_protected(LIB_TRUE, LIB_TRUE));
    IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK(ibmpc_hardware_test_board_base_port_strings_board_protected(LIB_FALSE, LIB_TRUE));
#undef IBMPC_HARDWARE_TEST_BOARD_BASE_CHECK
    lib_c_printf("PORT-STRINGS-BOARD:OK\n");
    return 0;
}
