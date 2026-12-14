#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-nxvm/machine/machine_private.h"
#include "x86-nxvm/machine/waiting.h"
#include "test/x86-nxvm/setup/session_ini.h"

#define VM_WINDOWS31_INT13_TRACE_BUDGET 2000000u

lib_i32 main(lib_i32 argc, char **argv)
{
    const x86_core_machine_run_budget budget = {1u, 0u};
    integration_ini_session ini_session;
    x86_core_machine_run_result result;
    x86_core_cpu_state cpu_state = {0};
    x86_nxvm_machine *session = LIB_NULL;
    lib_u16 int13[2] = {0};
    lib_u32 int13_linear = 0u;
    lib_u32 instruction;
    lib_u8 active_ah = 0u;
    lib_u8 active_dl = 0u;
    lib_u8 opcode;
    lib_u32 read_count = 0u;
    lib_u32 hdd_calls = 0u;
    lib_u32 hdd_returns = 0u;
    lib_i32 geometry_ok = 0;
    lib_i32 int13_ready = 0;
    lib_i32 active = 0;
    lib_i32 passed = 0;

    if (argc != 3 || integration_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    for (instruction = 0u; instruction < VM_WINDOWS31_INT13_TRACE_BUDGET; ++instruction) {
        lib_i32 returning = 0;

        if (x86_core_machine_get_cpu_state(session->x86_core_machine, &cpu_state) !=
                LIB_STATUS_OK) break;
        if (!int13_ready && x86_core_machine_memory_read(session->x86_core_machine,
                0x004cu, int13, sizeof(int13)) == LIB_STATUS_OK &&
            int13[0] != 0u && int13[1] != 0u) {
            int13_linear = (lib_u32)int13[1] * 16u + int13[0];
            int13_ready = 1;
        }
        if (int13_ready && !active && cpu_state.cs_base + cpu_state.eip ==
            int13_linear) {
            lib_u32 eax, edx;

            if (x86_core_machine_debug_read_register(session->x86_core_machine,
                    X86_CORE_CPU_DEBUG_EAX, &eax) != LIB_STATUS_OK ||
                x86_core_machine_debug_read_register(session->x86_core_machine,
                    X86_CORE_CPU_DEBUG_EDX, &edx) != LIB_STATUS_OK) break;
            active_ah = (lib_u8)(eax >> 8u);
            active_dl = (lib_u8)edx;
            active = active_dl >= 0x80u;
            if (active) ++hdd_calls;
        }
        if (active) {
            if (x86_core_machine_memory_read(session->x86_core_machine,
                    cpu_state.cs_base + cpu_state.eip, &opcode,
                    sizeof(opcode)) != LIB_STATUS_OK) {
                break;
            }
            returning = opcode == 0xcfu;
        }
        if (x86_core_machine_run(session->x86_core_machine, budget, &result) !=
                LIB_STATUS_OK || result.reason == X86_CORE_MACHINE_STOP_FAULT) {
            break;
        }
        if (result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_bool advanced = LIB_FALSE;

            if (x86_nxvm_machine_waiting_advance(session, &result, &advanced) != LIB_STATUS_OK ||
                !advanced) break;
        }
        if (active && returning) {
            lib_u32 eax, ecx, edx, eflags;

            if (x86_core_machine_debug_read_register(session->x86_core_machine,
                    X86_CORE_CPU_DEBUG_EAX, &eax) != LIB_STATUS_OK ||
                x86_core_machine_debug_read_register(session->x86_core_machine,
                    X86_CORE_CPU_DEBUG_ECX, &ecx) != LIB_STATUS_OK ||
                x86_core_machine_debug_read_register(session->x86_core_machine,
                    X86_CORE_CPU_DEBUG_EDX, &edx) != LIB_STATUS_OK ||
                x86_core_machine_debug_read_register(session->x86_core_machine,
                    X86_CORE_CPU_DEBUG_EFLAGS, &eflags) != LIB_STATUS_OK) break;
            ++hdd_returns;
            printf("NXVM:INT13 ah=%02X dl=%02X cf=%u ax=%04X "
                "cx=%04X dx=%04X\n", active_ah, active_dl,
                eflags & 1u, (lib_u16)eax,
                (lib_u16)ecx, (lib_u16)edx);
            if (active_ah == 0x08u && (eflags & 1u) == 0u &&
                ((lib_u16)ecx & 0x003fu) != 0u &&
                (lib_u8)(edx >> 8u) != 0u) {
                geometry_ok = 1;
            }
            if (active_ah == 0x02u && (eflags & 1u) == 0u) {
                ++read_count;
            }
            active = 0;
            if (geometry_ok && read_count >= 2u) {
                passed = 1;
                break;
            }
        }
    }
    if (passed) {
        printf("NXVM:INT13:OK reads=%u\n", read_count);
    } else {
        (void)x86_core_machine_get_cpu_state(session->x86_core_machine, &cpu_state);
        fprintf(stderr,
            "NXVM:INT13:FAIL ready=%d calls=%u returns=%u geometry=%d reads=%u\n",
            int13_ready, hdd_calls, hdd_returns, geometry_ok, read_count);
        fprintf(stderr, "NXVM:INT13:VECTOR=%04X:%04X linear=%05X pc=%05X\n",
            int13[1], int13[0], int13_linear,
            cpu_state.cs_base + cpu_state.eip);
    }

    integration_ini_session_close(&ini_session);
    return passed ? 0 : 1;
}
