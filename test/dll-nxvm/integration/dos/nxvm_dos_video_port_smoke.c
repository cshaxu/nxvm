#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <ctype.h>
#include <stdio.h>

#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define DLL_NXVM_TEST_INTEGRATION_DOS_DOS_VIDEO_PROBE_INSTRUCTION_BUDGET 1500000u
#define DLL_NXVM_TEST_INTEGRATION_DOS_DOS_VIDEO_DISPLAY_OBSERVATION_QUANTUM 256u
#define DLL_NXVM_TEST_INTEGRATION_DOS_DOS_VIDEO_TEXT_CELLS (80u * 25u)

static lib_i32 dll_nxvm_test_integration_dos_dos_video_has_prompt(const ibmpc_hardware_chips_video_snapshot *snapshot)
{
    lib_size cell;

    if (snapshot == LIB_NULL) return 0;
    for (cell = 0u; cell + 3u < DLL_NXVM_TEST_INTEGRATION_DOS_DOS_VIDEO_TEXT_CELLS; ++cell) {
        if (isalpha(snapshot->characters[cell]) &&
            snapshot->characters[cell + 1u] == ':' &&
            snapshot->characters[cell + 2u] == '\\' &&
            snapshot->characters[cell + 3u] == '>') return 1;
    }
    return 0;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_instance *session;
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result = {0};
    x86_core_base_machine_observation observation;
    ibmpc_hardware_chips_video_snapshot snapshot;
    lib_u32 eax;
    lib_u8 opcode[2];
    lib_u8 functions[256] = {0};
    lib_u64 instruction;
    lib_u32 int10_count = 0u;
    lib_u32 f2_count = 0u;
    lib_i32 prompt_seen = 0;
    lib_i32 failed = 0;

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (!ibmpc_machine_test_runtime_support_session_active(session)) goto fail;
    (void)ibmpc_machine_test_runtime_support_session_reset(session);
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    for (instruction = 0u; instruction < DLL_NXVM_TEST_INTEGRATION_DOS_DOS_VIDEO_PROBE_INSTRUCTION_BUDGET;
         ++instruction) {
        if (x86_core_base_machine_capture_observation(view.core, &observation) !=
                LIB_STATUS_OK || x86_core_base_machine_memory_read(view.core,
                observation.cpu.cs_base + observation.cpu.eip, opcode,
                sizeof(opcode)) != LIB_STATUS_OK) {
            failed = 1;
            break;
        }
        if (opcode[0] == 0xcdu && opcode[1] == 0x10u) {
            ++int10_count;
            if (x86_core_base_machine_debug_read_register(view.core,
                    X86_CORE_BASE_CPU_DEBUG_EAX, &eax) != LIB_STATUS_OK) {
                failed = 1;
                break;
            }
            functions[(eax >> 8u) & 0xffu] = 1u;
        }
        if (opcode[0] == 0xcdu && opcode[1] == 0xf2u) {
            ++f2_count;
        }
        if (x86_core_base_machine_run(view.core, budget, &result) != LIB_STATUS_OK ||
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) {
            failed = 1;
            break;
        }
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_bool advanced = LIB_FALSE;

            if (ibmpc_machine_test_runtime_support_session_advance_wait(session, &result, &advanced) != LIB_STATUS_OK ||
                !advanced) {
                failed = 1;
                break;
            }
        }
        /* The prompt is persistent.  Preserve per-instruction INT observation,
         * but avoid copying a complete display frame after every instruction. */
        if ((instruction % DLL_NXVM_TEST_INTEGRATION_DOS_DOS_VIDEO_DISPLAY_OBSERVATION_QUANTUM == 0u ||
             instruction + 1u == DLL_NXVM_TEST_INTEGRATION_DOS_DOS_VIDEO_PROBE_INSTRUCTION_BUDGET) &&
            ibmpc_hardware_board_base_capture_display_snapshot(view.board, &snapshot) ==
                LIB_STATUS_OK && dll_nxvm_test_integration_dos_dos_video_has_prompt(&snapshot)) {
            prompt_seen = 1;
            break;
        }
    }
    if (failed || !prompt_seen || int10_count == 0u || f2_count != 0u) goto fail;
    printf("NXVM:VIDEO:DOS:OK INT10=%u F2=%u AH=", int10_count, f2_count);
    for (instruction = 0u; instruction < 256u; ++instruction) {
        if (functions[instruction]) printf("%02X", (lib_u32)instruction);
    }
    printf("\n");
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 0;

fail:
    fprintf(stderr,
        "NXVM:VIDEO:DOS:FAIL INT10=%u F2=%u PROMPT=%d STOP=%d\n",
        int10_count, f2_count, prompt_seen, (lib_i32)result.reason);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 1;
}
