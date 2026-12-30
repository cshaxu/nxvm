#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/text_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define DLL_NXVM_TEST_INTEGRATION_DOS_NO_MEDIA_PROBE_INSTRUCTION_BUDGET 100000u
#define DLL_NXVM_TEST_INTEGRATION_DOS_NO_MEDIA_TEXT_CELLS (80u * 25u)

static lib_i32 dll_nxvm_test_integration_dos_no_media_snapshot_has_text(
    const ibmpc_hardware_chips_video_snapshot *snapshot, const char *text)
{
    lib_size cell;
    lib_size character;
    lib_size length;

    if (snapshot == LIB_NULL || text == LIB_NULL) return 0;
    length = lib_text_length(text);
    for (cell = 0u; cell + length <= DLL_NXVM_TEST_INTEGRATION_DOS_NO_MEDIA_TEXT_CELLS; ++cell) {
        for (character = 0u; character < length; ++character) {
            if (snapshot->characters[cell + character] !=
                (lib_u8)text[character]) break;
        }
        if (character == length) return 1;
    }
    return 0;
}

static lib_status dll_nxvm_test_integration_dos_no_media_fixture(ibmpc_machine_test_backend_setup_ini_session *ini_session,
    void *opaque)
{
    (void)opaque;
    return ibmpc_machine_test_runtime_support_session_eject_all(ini_session->session);
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_instance *session;
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_observation observation;
    ibmpc_hardware_chips_video_snapshot snapshot;
    lib_u8 opcode[2];
    lib_u8 functions[256] = {0};
    lib_u16 cursor;
    lib_u64 instruction;
    lib_u32 int10_count = 0u;
    lib_u32 f2_count = 0u;
    lib_i32 key_wait_seen = 0;
    lib_i32 failed = 1;
    lib_u32 eax;

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(
            argv[1], argv[2], dll_nxvm_test_integration_dos_no_media_fixture, LIB_NULL,
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (session == LIB_NULL || !ibmpc_machine_test_runtime_support_session_active(session) ||
        ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL) goto fail;
    if (!ibmpc_machine_test_runtime_support_session_reset(session)) goto fail;
    for (instruction = 0u; instruction < DLL_NXVM_TEST_INTEGRATION_DOS_NO_MEDIA_PROBE_INSTRUCTION_BUDGET;
         ++instruction) {
        if (x86_core_base_machine_capture_observation(ibmpc_machine_test_runtime_support_session_observe(session).core,
                &observation) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_read(ibmpc_machine_test_runtime_support_session_observe(session).core,
                observation.cpu.cs_base + observation.cpu.eip, opcode,
                sizeof(opcode)) != LIB_STATUS_OK) {
            goto fail;
        }
        if (opcode[0] == 0xcdu && opcode[1] == 0x10u) {
            ++int10_count;
            if (x86_core_base_machine_debug_read_register(ibmpc_machine_test_runtime_support_session_observe(session).core,
                    X86_CORE_BASE_CPU_DEBUG_EAX, &eax) != LIB_STATUS_OK) {
                goto fail;
            }
            functions[(eax >> 8u) & 0xffu] = 1u;
        }
        if (opcode[0] == 0xcdu && opcode[1] == 0xf2u) ++f2_count;
        if (opcode[0] == 0xb4u && opcode[1] == 0x11u) key_wait_seen = 1;
        if (x86_core_base_machine_run(ibmpc_machine_test_runtime_support_session_observe(session).core, budget, &result) !=
            LIB_STATUS_OK || result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) {
            goto fail;
        }
        if (key_wait_seen) break;
    }
    if (x86_core_base_machine_memory_read(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x0450u, &cursor,
            sizeof(cursor)) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_capture_display_snapshot(ibmpc_machine_test_runtime_support_session_observe(session).board, &snapshot) !=
            LIB_STATUS_OK || cursor != 0x0600u || !snapshot.cursor_visible ||
        snapshot.cursor_x != 0u || snapshot.cursor_y != 6u ||
        int10_count == 0u || f2_count != 0u ||
        !key_wait_seen || !dll_nxvm_test_integration_dos_no_media_snapshot_has_text(&snapshot,
            "Invalid boot disk")) {
        goto fail;
    }
    failed = 0;
    printf("NXVM:VIDEO:ROM:OK INT10=%u F2=%u CURSOR=%04x AH=",
        int10_count, f2_count, cursor);
    for (instruction = 0u; instruction < 256u; ++instruction) {
        if (functions[instruction]) printf("%02X", (lib_u32)instruction);
    }
    printf("\n");

fail:
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return failed;
}
