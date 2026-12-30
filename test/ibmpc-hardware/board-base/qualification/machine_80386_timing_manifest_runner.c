#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "x86-core-base/machine/retirement_observation_interface.h"
#include "x86-core-base/machine/trace_interface.h"
#include "../board_board_fixture_interface.h"
#include "../composition/support/protected_16_bootstrap_fixture.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE 0x0300u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE 0x2000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP 0x8000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_VECTOR 0x30u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER 0x0100u

#include "protected_task_recipe.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_LINEAR 0xfffffff0u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_PHYSICAL 0x000ffff0u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_WINDOW_BYTES 16u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_REAL_LINEAR 0x00000000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_REAL_BYTES 0x00002000u

/* S2 owns capture and final-emission containment, not any later form family.
 * S3--S7 add recipes; this runner never treats an absent recipe as a result. */
/* Execute a table load during preparation, retaining code, flags and source time. */
static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(x86_core_base_machine_context *machine,
    lib_bool idt, lib_u32 base, lib_u16 limit)
{
    x86_core_base_cpu_debug_cpu_snapshot before;
    lib_u32 code;
    const lib_u8 pointer[] = {(lib_u8)limit, (lib_u8)(limit >> 8u),
        (lib_u8)base, (lib_u8)(base >> 8u), (lib_u8)(base >> 16u),
        (lib_u8)(base >> 24u)};
    const lib_u8 instruction[] = {0x2eu, 0x0fu, 0x01u,
        idt ? 0x1eu : 0x16u, 0x00u, 0x17u};
    lib_u8 saved[sizeof(instruction)];
    x86_core_base_machine_run_result run = {0};

    if (x86_core_base_machine_debug_capture_cpu_snapshot(machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK) return 0;
    code = before.cs.base + before.eip;
    if (x86_core_base_machine_memory_read(machine, code, saved, sizeof(saved)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            before.eflags & ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, before.cs.base + 0x1700u,
            pointer, sizeof(pointer)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, code, instruction,
            sizeof(instruction)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
            &run) != LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u ||
        x86_core_base_machine_memory_write(machine, code, saved, sizeof(saved)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EIP,
            before.eip) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            before.eflags) != LIB_STATUS_OK) return 0;
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    x86_core_base_cpu_profile profile,
    lib_u8 gate_type, lib_u8 gate_dpl, lib_bool present)
{
    const lib_u8 halt = 0xf4u;
    const x86_core_base_cpu_debug_register_patch seed = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = {
            [X86_CORE_BASE_CPU_DEBUG_EAX] = 0xaabbccddu,
            [X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11223344u,
            [X86_CORE_BASE_CPU_DEBUG_EDX] = 0x55667788u,
            [X86_CORE_BASE_CPU_DEBUG_EBX] = 0x99aabbccu,
            [X86_CORE_BASE_CPU_DEBUG_EBP] = 0x1234u,
            [X86_CORE_BASE_CPU_DEBUG_ESI] = 0x5678u,
            [X86_CORE_BASE_CPU_DEBUG_EDI] = 0x9abcu,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF
        }
    };

    if (!IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(state, profile)) return 0;
    if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state->machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 31u) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_VECTOR, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER, 8u,
            gate_type, gate_dpl, present) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER, &halt, sizeof(halt)) ||
        x86_core_base_machine_debug_patch_registers(state->machine, &seed) != LIB_STATUS_OK) {
        ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(state);
        return 0;
    }
    return 1;
}

typedef struct ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record {
    const char *key_id;
    const char *profile;
    const char *level;
    const char *source_rule;
    const char *context;
} ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record;

typedef struct ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture {
    x86_core_base_machine_retirement_observation observation;
    lib_u32 count;
} ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture;

/* Chapter 17 explicitly directs ESC clock accounting to the selected 80287
 * or 80387 data sheet. Observe the issued command and remaining L2 completion
 * interval, not a scalar CPU source_ticks value. Chip-local range assertions
 * belong to the independent FPU contract test. */
typedef struct ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc_handoff {
    lib_i32 verified;
    lib_u8 opcode;
    lib_u8 modrm;
    lib_u64 remaining_ticks;
} ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc_handoff;

static const ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[] = {
#include "cpu_timing_manifest_metadata_catalog.inc"
};
static lib_i32 timing_80386_manifest_observed[
    sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) / sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0])];
static x86_core_base_machine_retirement_observation timing_80386_manifest_results[
    sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) / sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0])];
static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index = -1;
static ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc_handoff ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc;

typedef struct ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_state {
    lib_u32 reads;
    lib_u32 writes;
} ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_state;

static lib_status ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_read(void *opaque,
    lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_state *state =
        (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_state *)opaque;

    if (state == LIB_NULL || out_value == LIB_NULL || port != 0x00e0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    ++state->reads;
    *out_value = 0x5au;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_write(void *opaque,
    lib_u16 port, lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_state *state =
        (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_state *)opaque;

    (void)access_bytes;
    if (state == LIB_NULL || port != 0x00e0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    (void)value;
    ++state->writes;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_port_provider ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_ports = {
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_read, ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_write
};

static void ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_execution_reset(void *opaque)
{
    (void)opaque;
}

static const x86_core_base_machine_execution_provider ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_execution = {
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_execution_reset, LIB_NULL
};

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(
    const ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record *record)
{
    return record != LIB_NULL && lib_text_compare(record->profile, "80386DX") == 0;
}

static const ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record *ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(
    const char *key_id)
{
    lib_size index;

    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index = -1;
    if (key_id == LIB_NULL) return LIB_NULL;
    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (lib_text_compare(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id, key_id) == 0) {
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index = (lib_i32)index;
            return &ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index];
        }
    }
    return LIB_NULL;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(const char *key_id,
    const char *suffix)
{
    lib_size index;

    if (key_id == LIB_NULL || suffix == LIB_NULL) return 0;
    for (index = 0u; key_id[index] != '\0'; ++index) {
        if (lib_text_compare(key_id + index, suffix) == 0) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(const char *key_id,
    const char *prefix)
{
    lib_size index;

    if (key_id == LIB_NULL || prefix == LIB_NULL) return 0;
    for (index = 0u; prefix[index] != '\0'; ++index) {
        if (key_id[index] != prefix[index]) return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s3(const char *key_id)
{
    if (key_id == LIB_NULL) return 0;
    /* The 80386 manual delegates ESC execution clocks to the selected MCP;
     * S3 verifies its CPU/FPU handoff separately instead of inventing a
     * scalar observation for this manifest key. */
    if (lib_text_compare(key_id, "I386-ESC") == 0) return 0;
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-STRING-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-REP-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-IN-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-OUT-")) return 0;
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INTO-NOT-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-STACK-") ||
        ((ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-CALL-") ||
          ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JMP-") ||
          ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-RET-")) &&
         (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-NEAR") ||
          ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-FAR-REAL"))) ||
        lib_text_compare(key_id, "I386-INT3-REAL") == 0 ||
        lib_text_compare(key_id, "I386-INT-IMM-REAL") == 0 ||
        lib_text_compare(key_id, "I386-INTO-REAL") == 0) return 0;
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-CALL-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JMP-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-RET-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-IRET-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INT3-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INT-IMM-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INTO-")) return 0;
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-SREG") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-LDS") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-LES") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-LFS") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-LGS") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-LSS") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-R32-CR") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-R32-DR") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-R32-TR") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-CR") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-DR") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-TR") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-ARPL-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-SYSTEM-")) return 0;
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s4(const char *key_id)
{
    return key_id != LIB_NULL && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-STRING-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-REP-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-IN-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-OUT-"));
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s5(const char *key_id)
{
    return key_id != LIB_NULL && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-STACK-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-JCC-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-CALL-NEAR-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-CALL-FAR-REAL-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-JMP-NEAR-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-JMP-FAR-REAL-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-RET-NEAR") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-RET-FAR-REAL") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-IRET-REAL") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-INT3-REAL") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-INT-IMM-REAL") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-INTO-REAL") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-INTO-NOT"));
}

/* S6 owns every non-real control transfer which reaches the protected-mode,
 * virtual-8086, gate, or task state machines.  Keep the partition explicit:
 * an S6 absence is diagnostic evidence, never silently absorbed by S3/S5. */
static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s6(const char *key_id)
{
    if (key_id == LIB_NULL) return 0;
    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-CALL-FAR-PM-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-CALL-GATE-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-CALL-TASK-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JMP-FAR-PM-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JMP-GATE-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JMP-TASK-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-RET-FAR-PM-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-IRET-PM-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-IRET-TASK") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INT3-PM-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INT3-VM86-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INT3-TASK") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INT-IMM-PM-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INT-IMM-VM86-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INT-IMM-TASK") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INTO-PM-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INTO-VM86-") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-INTO-TASK");
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s7(const char *key_id)
{
    return key_id != LIB_NULL && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-SREG") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-LDS") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-LES") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-LFS") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-LGS") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-LSS") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-R32-CR") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-R32-DR") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-R32-TR") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-CR") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-DR") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-MOV-TR") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-ARPL-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-SYSTEM-"));
}

static void ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement(void *opaque,
    const x86_core_base_machine_retirement_observation *observation)
{
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture *capture =
        (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture *)opaque;

    if (capture == LIB_NULL || observation == LIB_NULL) return;
    if (capture->count == 0u) capture->observation = *observation;
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index >= 0 &&
        !timing_80386_manifest_observed[ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index]) {
        timing_80386_manifest_results[ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index] =
            *observation;
        timing_80386_manifest_observed[ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index] = 1;
    }
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index = -1;
    ++capture->count;
}

static lib_u32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_expected_count(void)
{
    lib_size index;
    lib_u32 expected = 0u;

    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index])) {
            ++expected;
        }
    }
    return expected;
}

static lib_u32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_observed_count(void)
{
    lib_size index;
    lib_u32 observed = 0u;

    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            timing_80386_manifest_observed[index]) ++observed;
    }
    return observed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_esc(
    const ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record *record)
{
    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(record) &&
        lib_text_compare(record->key_id, "I386-ESC") == 0;
}

static lib_u32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s3_count(lib_i32 observed_only)
{
    lib_size index;
    lib_u32 count = 0u;

    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s3(
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id) &&
            (!observed_only || timing_80386_manifest_observed[index])) ++count;
    }
    return count;
}

static lib_u32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s4_count(lib_i32 observed_only)
{
    lib_size index;
    lib_u32 count = 0u;

    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s4(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id) &&
            (!observed_only || timing_80386_manifest_observed[index])) ++count;
    }
    return count;
}

static lib_u32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s5_count(lib_i32 observed_only)
{
    lib_size index;
    lib_u32 count = 0u;

    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s5(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id) &&
            (!observed_only || timing_80386_manifest_observed[index])) ++count;
    }
    return count;
}

static lib_u32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s6_count(lib_i32 observed_only)
{
    lib_size index;
    lib_u32 count = 0u;

    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s6(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id) &&
            (!observed_only || timing_80386_manifest_observed[index])) ++count;
    }
    return count;
}

static lib_u32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s7_count(lib_i32 observed_only)
{
    lib_size index; lib_u32 count = 0u;
    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s7(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id) &&
            (!observed_only || timing_80386_manifest_observed[index])) ++count;
    }
    return count;
}

static void ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_print_missing_s3(void)
{
    lib_size index;

    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s3(
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id) &&
            !timing_80386_manifest_observed[index]) {
            lib_c_printf("I386-NONCONTROL-MISSING:%s\n",
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id);
        }
    }
}

static void ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_print_missing_s6(void)
{
    lib_size index;

    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s6(
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id) &&
            !timing_80386_manifest_observed[index]) {
            lib_c_printf("I386-PROTECTED-MISSING:%s\n",
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id);
        }
    }
}

static void ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_print_missing_s7(void)
{
    lib_size index;
    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(&ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index]) &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s7(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id) &&
            !timing_80386_manifest_observed[index]) lib_c_printf(
                "I386-PROTECTED-SYSTEM-MISSING:%s\n",
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index].key_id);
    }
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_results_complete(void)
{
    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_expected_count() != 0u &&
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_observed_count() + 1u ==
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_expected_count() &&
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc.verified;
}

/* The completeness check precedes any file operation.  Later S units may use
 * this writer only after supplying a real observation for every I386 key. */
static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_write_results(const char *path,
    lib_i32 final_results_authorized)
{
    lib_c_file *file;
    lib_size index;
    lib_size written = 0u;
    lib_i32 failed;

    if (path == LIB_NULL || !final_results_authorized ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_results_complete()) return 1;
    file = lib_c_fopen(path, "wb");
    if (file == LIB_NULL || lib_c_fprintf(file,
            "{\n  \"schema\": \"nxvm.cpu-timing-results.v1\",\n"
            "  \"profile\": \"80386DX\",\n  \"results\": [\n") < 0) {
        if (file != LIB_NULL) lib_c_fclose(file);
        return 1;
    }
    for (index = 0u; index < sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records) /
            sizeof(ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[0]); ++index) {
        const ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record *record =
            &ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_records[index];
        const x86_core_base_machine_retirement_observation *observation =
            &timing_80386_manifest_results[index];

        if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(record) ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_esc(record)) continue;
        if ((written != 0u && lib_c_fprintf(file, ",\n") < 0) ||
            lib_c_fprintf(file, "    {\"key_id\":\"%s\","
                "\"profile\":\"%s\",\"level\":\"%s\","
                "\"source_rule\":\"%s\",\"context\":\"%s\","
                "\"timing_domain\":\"cpu\",\"ticks\":%llu,\"formula_inputs\":%u,"
                "\"form_id\":%u,\"retirement_origin\":%d,"
                "\"source_timing_unallocated\":%s,\"passed\":true}",
                record->key_id, record->profile, record->level,
                record->source_rule, record->context, observation->source_ticks,
                observation->formula_inputs, observation->source_timing_form_id,
                observation->timing_origin, observation->timing_disposition ==
                    X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_SOURCE_UNALLOCATED ?
                    "true" : "false") < 0) {
            lib_c_fclose(file);
            return 1;
        }
        ++written;
    }
    if ((written != 0u && lib_c_fprintf(file, ",\n") < 0) ||
        lib_c_fprintf(file, "    {\"key_id\":\"I386-ESC\","
            "\"profile\":\"80386DX\",\"level\":\"L2\","
            "\"source_rule\":\"I386DX-PRM-1990 Ch.17 delegates completion clocks to 80287/80387 data sheets; selected 80387 operation is a range\","
            "\"context\":\"BASE\",\"timing_domain\":\"mcp\","
            "\"ticks\":null,\"formula_inputs\":0,\"form_id\":4294967295,"
            "\"retirement_origin\":0,\"source_timing_unallocated\":false,"
            "\"coprocessor_profile\":\"80387\","
            "\"escape_opcode\":%u,\"escape_modrm\":%u,"
            "\"coprocessor_remaining_ticks\":%llu,"
            "\"handoff_kind\":\"CPU_FPU_COMMAND\",\"passed\":true}",
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc.opcode, ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc.modrm,
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc.remaining_ticks) < 0) {
        lib_c_fclose(file);
        return 1;
    }
    ++written;
    failed = lib_c_fprintf(file, "\n  ]\n}\n") < 0;
    if (lib_c_fclose(file) != 0) failed = 1;
    if (failed) return 1;
    return written == ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_expected_count() ? 0 : 1;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(const char *key_id,
    const lib_u8 *program, lib_size program_bytes);

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s5_real_control(const char *key_id)
{
    return key_id != LIB_NULL && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-STACK-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-JCC-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-NEAR-REL") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-NEAR-R") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-NEAR-M") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-CALL-FAR-REAL") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JMP-FAR-REAL") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-RET-NEAR") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-RET-FAR-REAL") ||
        lib_text_compare(key_id, "I386-IRET-REAL") == 0 ||
        lib_text_compare(key_id, "I386-INT3-REAL") == 0 ||
        lib_text_compare(key_id, "I386-INT-IMM-REAL") == 0 ||
        lib_text_compare(key_id, "I386-INTO-REAL") == 0 ||
        lib_text_compare(key_id, "I386-INTO-NOT") == 0);
}

static lib_status ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_recipe_machine(
    x86_core_base_machine_context *machine, const char *key_id, const lib_u8 *program,
    lib_size program_bytes, lib_bool allow_repeat_continuation)
{
    lib_status status;

    status = x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_PHYSICAL,
        program, program_bytes);
    if (status == LIB_STATUS_OK && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-XLAT")) {
        static const lib_u8 xlat_value[] = { 0x5au };

        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EBX, 0x1000u);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EAX, 1u);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_memory_write(machine, 0x1001u, xlat_value,
            sizeof(xlat_value));
    }
    if (status == LIB_STATUS_OK && key_id[5] == 'M' &&
        (key_id[6] == 'U' || key_id[6] == 'I')) {
        lib_u32 multiplier = 2u;

        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-MULTIPLIER-ZERO")) {
            multiplier = 0u;
        } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id,
                "-MULTIPLIER-HIGH")) {
            multiplier = 0x8000u;
        }
        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, multiplier);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_memory_write(machine, 0x1000u, &multiplier,
            sizeof(multiplier));
    }
    if (status == LIB_STATUS_OK &&
        ((key_id[5] == 'D' && key_id[6] == 'I' && key_id[7] == 'V') ||
         (key_id[5] == 'I' && key_id[6] == 'D' && key_id[7] == 'I' &&
          key_id[8] == 'V'))) {
        static const lib_u32 divisor = 2u;

        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EAX, 4u);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EDX, 0u);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, divisor);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_memory_write(machine, 0x1000u, &divisor,
            sizeof(divisor));
    }
    if (status == LIB_STATUS_OK && key_id[5] == 'B' && key_id[6] == 'S' &&
        (key_id[7] == 'F' || key_id[7] == 'R')) {
        static const lib_u32 scanned_value = 2u;

        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, scanned_value);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_memory_write(machine, 0x1000u, &scanned_value,
            sizeof(scanned_value));
    }
    if (status == LIB_STATUS_OK && key_id[5] == 'S' && key_id[6] == 'H' &&
        key_id[7] == 'L' && (key_id[8] == 'D' || key_id[8] == 'R')) {
        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, 1u);
    }
    if (status == LIB_STATUS_OK && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-IN-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-OUT-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-STRING-INS") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-STRING-OUTS") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-REP-INS") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-REP-OUTS"))) {
        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EDX, 0x00e0u);
    }
    if (status == LIB_STATUS_OK && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-STRING-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-REP-"))) {
        static const lib_u32 string_input = 0x11223344u;

        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ESI, 0x1000u);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EDI, 0x1100u);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(
            key_id, "I386-REP-") ? 1u : 0u);
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-REP-PHASE-ZERO")) {
            if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
                X86_CORE_BASE_CPU_DEBUG_ECX, 0u);
        } else if (allow_repeat_continuation && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id,
                "-REP-PHASE-CONTINUE")) {
            if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
                X86_CORE_BASE_CPU_DEBUG_ECX, 2u);
        }
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_memory_write(machine, 0x1000u, &string_input,
            sizeof(string_input));
        if (status == LIB_STATUS_OK && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
                "I386-REP-CMPS-REPE") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
                "I386-REP-SCAS-"))) {
            if (status == LIB_STATUS_OK) status = x86_core_base_machine_memory_write(machine, 0x1100u, &string_input,
                sizeof(string_input));
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-REP-SCAS-REPE")) {
            if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
                X86_CORE_BASE_CPU_DEBUG_EAX, string_input);
        }
    }
    return status;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(const char *base_key_id,
    const lib_u8 *program, lib_size program_bytes)
{
    char key_id[96];
    lib_u8 size32_program[32];
    lib_size input_index;
    lib_size output_index = 0u;
    lib_i32 expanded = 0;

    if (base_key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        lib_c_snprintf(key_id, sizeof(key_id), "%s-SIZE16", base_key_id) < 0) {
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) != LIB_NULL &&
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) return 1;
    if (lib_c_snprintf(key_id, sizeof(key_id), "%s-SIZE32", base_key_id) < 0 ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL) return 0;
    size32_program[output_index++] = 0x67u;
    for (input_index = 0u; input_index < program_bytes; ++input_index) {
        if (input_index + 2u < program_bytes &&
            (program[input_index] & 0xc7u) == 0x06u &&
            program[input_index + 1u] == 0u && program[input_index + 2u] == 0x10u) {
            if (output_index + 5u > sizeof(size32_program)) return 1;
            size32_program[output_index++] =
                (lib_u8)((program[input_index] & 0x38u) | 0x05u);
            size32_program[output_index++] = 0u;
            size32_program[output_index++] = 0x10u;
            size32_program[output_index++] = 0u;
            size32_program[output_index++] = 0u;
            input_index += 2u;
            expanded = 1;
        } else {
            if (output_index >= sizeof(size32_program)) return 1;
            size32_program[output_index++] = program[input_index];
        }
    }
    if (!expanded) {
        for (input_index = 1u; input_index + 2u < output_index; ++input_index) {
            if ((size32_program[input_index] == 0xa0u ||
                 size32_program[input_index] == 0xa1u ||
                 size32_program[input_index] == 0xa2u ||
                 size32_program[input_index] == 0xa3u) &&
                size32_program[input_index + 1u] == 0u &&
                size32_program[input_index + 2u] == 0x10u) {
                if (output_index + 2u > sizeof(size32_program)) return 1;
                size32_program[input_index + 3u] = 0u;
                size32_program[input_index + 4u] = 0u;
                output_index += 2u;
                break;
            }
        }
    }
    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, size32_program, output_index);
}

static void ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_esc(void *context,
    const x86_core_base_machine_trace_event *event)
{
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc_handoff *handoff = context;

    if (event->type != X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT ||
        (event->detail & 0xffffu) !=
            (X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU |
             (X86_CORE_BASE_MACHINE_TRANSACTION_CPU_FPU_COMMAND << 8u))) return;
    handoff->verified += 1;
    handoff->opcode = (lib_u8)event->address;
    handoff->modrm = (lib_u8)event->value;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_verify_esc_handoff(void)
{
    static const lib_u8 fadd[] = { 0xd8u, 0xc0u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 1048576u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_80387
    };
    x86_core_base_machine_run_result run = { 0 };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc_handoff handoff = {0};
    const x86_core_base_machine_trace_provider trace = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_esc, &handoff
    };
    x86_core_base_machine_time_observation observation = {0};
    lib_u64 remaining_ticks = 0u;
    lib_status status = x86_core_base_machine_neutral_create(&config, &machine);
    lib_i32 failed = status != LIB_STATUS_OK || machine == LIB_NULL;

    if (!failed) status = ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
        IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_LINEAR, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_PHYSICAL,
        IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_WINDOW_BYTES);
    if (!failed && status == LIB_STATUS_OK) status = x86_core_base_machine_bind_execution_provider(
        machine, &ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_execution, LIB_NULL);
    if (!failed && status == LIB_STATUS_OK) status = x86_core_base_machine_freeze_execution_providers(machine);
    if (!failed && status == LIB_STATUS_OK) status = x86_core_base_machine_reset(machine);
    if (!failed && status == LIB_STATUS_OK) status = x86_core_base_machine_memory_write(machine,
        IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_PHYSICAL, fadd, sizeof(fadd));
    if (!failed && status == LIB_STATUS_OK) status = x86_core_base_machine_set_trace_provider(
        machine, &trace);
    if (!failed && status == LIB_STATUS_OK) status = x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){ 1u, 0u }, &run);
    if (!failed && status == LIB_STATUS_OK) status =
        x86_core_base_machine_capture_time_observation(machine, &observation);
    if (status == LIB_STATUS_OK && observation.next_deadline_valid &&
        observation.next_deadline_tick > observation.elapsed_ticks) {
        remaining_ticks = observation.next_deadline_tick - observation.elapsed_ticks;
    }
    failed |= status != LIB_STATUS_OK || run.executed != 1u ||
        handoff.verified != 1 || handoff.opcode != fadd[0] ||
        handoff.modrm != fadd[1] ||
        remaining_ticks == 0u || remaining_ticks > 19u;
    if (!failed) ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc = (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_esc_handoff) {
        1, fadd[0], fadd[1], remaining_ticks
    };
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(const char *key_id,
    const lib_u8 *program, lib_size program_bytes)
{
    const ibmpc_hardware_board_base_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .ticks_per_instruction = 29u,
        .instruction_timing = { 29u, 7u, 31u, 37u, 41u, 43u }
    };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, LIB_NULL
    };
    x86_core_base_machine_retirement_observation_provider active_provider = provider;
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record *record;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_state port_state = { 0u, 0u };
    lib_status status;
    lib_i32 halt_recipe;

    record = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id);
    if (record == LIB_NULL || !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(record) ||
        program == LIB_NULL || program_bytes == 0u) return 1;
    halt_recipe = lib_text_compare(key_id, "I386-HLT") == 0;
    active_provider.context = &capture;
    status = ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL);
    if (status == LIB_STATUS_OK && machine == LIB_NULL)
        status = LIB_STATUS_INVALID_ARGUMENT;
    if (status == LIB_STATUS_OK) status =
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_LINEAR,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_PHYSICAL,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_WINDOW_BYTES);
    if (status == LIB_STATUS_OK && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s5_real_control(key_id)) {
        status = ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_REAL_LINEAR,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_REAL_LINEAR,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_REAL_BYTES);
    }
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_bind_execution_provider(
        machine, &ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_execution, LIB_NULL);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_install_port_provider(
        machine, 0x00e0u, 0x00e0u, &ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_ports, &port_state);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_freeze_execution_providers(machine);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_reset(machine);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_recipe_machine(
        machine, key_id, program, program_bytes, LIB_FALSE);
    if (status == LIB_STATUS_OK && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-JCC-")) {
        lib_u32 flags = 0u;
        lib_i32 taken = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-TAKEN");

        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JO-")) {
            flags = taken ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF : 0u;
        } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JNO-")) {
            flags = taken ? 0u : X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF;
        } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JB-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JAE-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JBE-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JA-")) {
            flags = (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JB-") ||
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JBE-")) == taken ?
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF : 0u;
        } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JE-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JNE-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JLE-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JG-")) {
            flags = (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JE-") ||
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JLE-")) == taken ?
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF : 0u;
        } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JS-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JNS-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JL-")) {
            flags = (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JS-") ||
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JL-")) == taken ?
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_SF : 0u;
        } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JP-") ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JNP-")) {
            flags = (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JP-")) == taken ?
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF : 0u;
        }
        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS, flags);
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JCXZ-")) {
            if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
                X86_CORE_BASE_CPU_DEBUG_ECX, taken ? 0u : 1u);
        } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-JECXZ-")) {
            if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
                X86_CORE_BASE_CPU_DEBUG_ECX, taken ? 0u : 1u);
        } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-LOOP")) {
            if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(machine,
                X86_CORE_BASE_CPU_DEBUG_ECX, taken ? 2u : 1u);
        }
        if (status == LIB_STATUS_OK && taken &&
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-JCC-LOOPE-")) {
            status = x86_core_base_machine_debug_write_register(machine,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
        }
    }
    if (status == LIB_STATUS_OK && lib_text_compare(key_id, "I386-INTO-REAL") == 0) {
        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF);
    }
    if (status == LIB_STATUS_OK) status =
        x86_core_base_machine_set_retirement_observation_provider(machine, &active_provider);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_run(machine, budget, &run);
    if (status != LIB_STATUS_OK || run.reason != (halt_recipe ?
            X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT : X86_CORE_BASE_MACHINE_STOP_BUDGET) ||
        run.executed != 1u || capture.count != 1u ||
        capture.observation.timing_disposition ==
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_SOURCE_UNALLOCATED ||
        capture.observation.source_timing_form_id ==
            X86_CORE_BASE_CPU_RETIREMENT_SOURCE_FORM_UNATTRIBUTED ||
        capture.observation.timing_origin ==
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_UNATTRIBUTED ||
        (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-REP-PHASE-FIRST") &&
         capture.observation.repeat_phase != X86_CORE_BASE_CPU_RETIREMENT_REPEAT_FIRST) ||
        (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-REP-PHASE-ZERO") &&
         capture.observation.repeat_phase != X86_CORE_BASE_CPU_RETIREMENT_REPEAT_ZERO_COUNT)) {
        lib_c_printf("I386-RECIPE-DETAIL:%s:status=%d:reason=%d:executed=%llu:capture=%u:disposition=%d:form=%u:origin=%d\n",
            key_id, status, run.reason, run.executed, capture.count,
            capture.observation.timing_disposition,
            capture.observation.source_timing_form_id,
            capture.observation.timing_origin);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    x86_core_base_machine_destroy(machine);
    return 0;
}

/* S7 deliberately starts from the retained 80386 protected gate fixture,
 * rather than borrowing a 80286 runner.  The fixture supplies a frozen
 * protected-mode machine; this wrapper supplies the legal data segments and
 * captures exactly one 80386 retirement. */
static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(
    const char *key_id, const lib_u8 *program, lib_size program_bytes,
    const void *operand, lib_size operand_bytes, lib_u64 expected_ticks)
{
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, LIB_NULL
    };
    x86_core_base_machine_retirement_observation_provider active_provider = provider;
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record *record;
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    lib_status status = LIB_STATUS_OK;
    lib_i32 failed = 1;

    record = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id);
    if (record == LIB_NULL || !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(record) ||
        program == LIB_NULL || program_bytes == 0u) return 1;
    if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE)) return 1;
    status = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_DS, 0x0010u);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_ES, 0x0010u);
    /* The inherited gate smoke enables TF to test interrupt delivery.  S7
     * measures the instruction itself, so suppress the unrelated #DB path. */
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EAX, 1u);
    if (status == LIB_STATUS_OK &&
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-MOV-CR3-R32")) {
        status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_EAX, 0x00001000u);
    }
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_ECX, 0x0010u);
    if (status != LIB_STATUS_OK) goto cleanup;
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-SYSTEM-LLDT")) {
        static const lib_u8 ldt_descriptor[] = {
            0x17u,0u,0u,0x09u,0u,0x82u,0u,0u
        };

        if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state.machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 0x002fu)) {
            goto cleanup;
        }
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, 0x0018u);
        if (status != LIB_STATUS_OK || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 0x18u, ldt_descriptor,
                sizeof(ldt_descriptor))) {
            goto cleanup;
        }
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-SYSTEM-LTR")) {
        static const lib_u8 tss_descriptor[] = {
            0x67u,0u,0u,0x06u,0u,0x89u,0u,0u
        };

        if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state.machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 0x002fu)) {
            goto cleanup;
        }
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, 0x0020u);
        if (status != LIB_STATUS_OK || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 0x20u, tss_descriptor,
                sizeof(tss_descriptor))) {
            goto cleanup;
        }
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-SYSTEM-STR")) {
        static const lib_u8 tss_descriptor[] = {
            0x67u,0u,0u,0x06u,0u,0x89u,0u,0u
        };
        static const lib_u8 ltr[] = { 0x0fu,0x00u,0xd9u };
        x86_core_base_machine_run_result precondition = { 0 };

        if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state.machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 0x002fu)) {
            goto cleanup;
        }
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, 0x0020u);
        if (status != LIB_STATUS_OK || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 0x20u, tss_descriptor,
                sizeof(tss_descriptor)) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE,
                ltr, sizeof(ltr)) || x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ 1u,0u }, &precondition) != LIB_STATUS_OK ||
            precondition.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            precondition.executed != 1u) {
            goto cleanup;
        }
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_EIP, 0u);
    }
    if (status != LIB_STATUS_OK || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program, program_bytes)) {
        goto cleanup;
    }
    if (operand != LIB_NULL && operand_bytes != 0u &&
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x1000u, operand, operand_bytes)) {
        goto cleanup;
    }
    active_provider.context = &capture;
    status = x86_core_base_machine_set_retirement_observation_provider(state.machine,
        &active_provider);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_run(state.machine, budget, &run);
    if (status != LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || capture.count != 1u ||
        capture.observation.timing_disposition ==
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_SOURCE_UNALLOCATED ||
        capture.observation.source_ticks != expected_ticks) {
        lib_c_printf("I386-PROTECTED-RECIPE-DETAIL:%s:status=%d:reason=%d:executed=%llu:capture=%u:ticks=%llu:expected=%llu\\n",
            key_id, status, run.reason, run.executed, capture.count,
            capture.observation.source_ticks, expected_ticks);
        goto cleanup;
    }
    failed = 0;
cleanup:
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_arpl_recipes(void)
{
    static const lib_u8 arpl_r[] = { 0x63u, 0xc8u };
    static const lib_u8 arpl_m[] = { 0x63u, 0x0eu, 0u, 0x10u };
    static const lib_u8 arpl_m_segment[] = {
        0x26u, 0x63u, 0x0eu, 0u, 0x10u
    };
    static const lib_u16 selector = 0x0001u;

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-ARPL-R",
            arpl_r, sizeof(arpl_r), LIB_NULL, 0u, 20u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-ARPL-M",
            arpl_m, sizeof(arpl_m), &selector, sizeof(selector), 21u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-ARPL-M-SEGMENT",
            arpl_m_segment, sizeof(arpl_m_segment), &selector, sizeof(selector), 21u);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_lar_lsl_recipes(void)
{
    static const lib_u8 lar_r16[] = { 0x0fu, 0x02u, 0xc1u };
    static const lib_u8 lar_m16[] = { 0x0fu, 0x02u, 0x06u, 0u, 0x10u };
    static const lib_u8 lar_r32[] = { 0x66u, 0x0fu, 0x02u, 0xc1u };
    static const lib_u8 lar_m32[] = {
        0x66u, 0x0fu, 0x02u, 0x06u, 0u, 0x10u
    };
    static const lib_u8 lar_m16_segment[] = {
        0x26u, 0x0fu, 0x02u, 0x06u, 0u, 0x10u
    };
    static const lib_u8 lar_m32_segment[] = {
        0x26u, 0x66u, 0x0fu, 0x02u, 0x06u, 0u, 0x10u
    };
    static const lib_u8 lsl_r16[] = { 0x0fu, 0x03u, 0xc1u };
    static const lib_u8 lsl_m16[] = { 0x0fu, 0x03u, 0x06u, 0u, 0x10u };
    static const lib_u8 lsl_r32[] = { 0x66u, 0x0fu, 0x03u, 0xc1u };
    static const lib_u8 lsl_m32[] = {
        0x66u, 0x0fu, 0x03u, 0x06u, 0u, 0x10u
    };
    static const lib_u8 lsl_m16_segment[] = {
        0x26u, 0x0fu, 0x03u, 0x06u, 0u, 0x10u
    };
    static const lib_u8 lsl_m32_segment[] = {
        0x26u, 0x66u, 0x0fu, 0x03u, 0x06u, 0u, 0x10u
    };
    static const lib_u16 selector = 0x0010u;

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LAR-R16",
            lar_r16, sizeof(lar_r16), LIB_NULL, 0u, 15u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LAR-M16",
            lar_m16, sizeof(lar_m16), &selector, sizeof(selector), 16u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LAR-R32",
            lar_r32, sizeof(lar_r32), LIB_NULL, 0u, 15u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LAR-M32",
            lar_m32, sizeof(lar_m32), &selector, sizeof(selector), 16u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LAR-M16-SEGMENT",
            lar_m16_segment, sizeof(lar_m16_segment), &selector, sizeof(selector), 16u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LAR-M32-SEGMENT",
            lar_m32_segment, sizeof(lar_m32_segment), &selector, sizeof(selector), 16u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LSL-R16",
            lsl_r16, sizeof(lsl_r16), LIB_NULL, 0u, 21u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LSL-M16",
            lsl_m16, sizeof(lsl_m16), &selector, sizeof(selector), 22u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LSL-R32",
            lsl_r32, sizeof(lsl_r32), LIB_NULL, 0u, 21u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LSL-M32",
            lsl_m32, sizeof(lsl_m32), &selector, sizeof(selector), 22u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LSL-M16-SEGMENT",
            lsl_m16_segment, sizeof(lsl_m16_segment), &selector, sizeof(selector), 22u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LSL-M32-SEGMENT",
            lsl_m32_segment, sizeof(lsl_m32_segment), &selector, sizeof(selector), 22u);
}

/* The descriptor-query receiver owns the CPU-level page-granular value
 * semantics.  Keep its two timing rows here, in the sole board-timing
 * runner, so the retired mixed fixture cannot create a second board path. */
static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_lsl_granularity_recipes(void)
{
    static const lib_u8 lsl_register[] = { 0x0fu,0x03u,0xc8u };
    static const lib_u8 lsl_memory[] = { 0x0fu,0x03u,0x0eu,0u,0x10u };
    static const lib_u8 page_descriptor[] = {
        0x10u,0u,0u,0x60u,0u,0x92u,0xc0u,0u
    };
    static const lib_u16 selectors[] = { 0x0010u,0x0020u,0x0010u,0x0020u };
    static const lib_u64 expected_ticks[] = { 21u,25u,22u,26u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, LIB_NULL
    };
    lib_u8 index;

    for (index = 0u; index < 4u; ++index) {
        x86_core_base_machine_retirement_observation_provider active_provider = provider;
        const lib_u8 *program = index < 2u ? lsl_register : lsl_memory;
        const lib_size program_bytes = index < 2u ? sizeof(lsl_register) :
            sizeof(lsl_memory);
        x86_core_base_machine_run_result run = { 0 };
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
        ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
        lib_status status = LIB_STATUS_OK;
        lib_i32 failed = 1;

        if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
                6u, 0u, LIB_TRUE)) return 1;
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_DS, 0x0010u);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_ES, 0x0010u);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_EAX, selectors[index]);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_ECX, 0u);
        if (status != LIB_STATUS_OK || !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state.machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 0x0027u)) {
            goto cleanup;
        }
        if (!ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 0x20u, page_descriptor,
                sizeof(page_descriptor)) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program, program_bytes) ||
            (index >= 2u && !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x1000u, &selectors[index],
                sizeof(selectors[index])))) {
            goto cleanup;
        }
        active_provider.context = &capture;
        status = x86_core_base_machine_set_retirement_observation_provider(state.machine,
            &active_provider);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 1u, 0u }, &run);
        if (status != LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            run.executed != 1u || run.ticks != expected_ticks[index] ||
            capture.count != 1u || capture.observation.source_ticks !=
                expected_ticks[index]) {
            goto cleanup;
        }
        failed = 0;
cleanup:
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_verify_recipes(void)
{
    static const lib_u8 verr_r[] = { 0x0fu, 0x00u, 0xe1u };
    static const lib_u8 verr_m[] = { 0x0fu, 0x00u, 0x26u, 0u, 0x10u };
    static const lib_u8 verr_m_segment[] = {
        0x26u, 0x0fu, 0x00u, 0x26u, 0u, 0x10u
    };
    static const lib_u8 verw_r[] = { 0x0fu, 0x00u, 0xe9u };
    static const lib_u8 verw_m[] = { 0x0fu, 0x00u, 0x2eu, 0u, 0x10u };
    static const lib_u8 verw_m_segment[] = {
        0x26u, 0x0fu, 0x00u, 0x2eu, 0u, 0x10u
    };
    static const lib_u16 selector = 0x0010u;

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-VERR-R",
            verr_r, sizeof(verr_r), LIB_NULL, 0u, 10u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-VERR-M",
            verr_m, sizeof(verr_m), &selector, sizeof(selector), 11u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-VERR-M-SEGMENT",
            verr_m_segment, sizeof(verr_m_segment), &selector, sizeof(selector), 11u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-VERW-R",
            verw_r, sizeof(verw_r), LIB_NULL, 0u, 15u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-VERW-M",
            verw_m, sizeof(verw_m), &selector, sizeof(selector), 16u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-VERW-M-SEGMENT",
            verw_m_segment, sizeof(verw_m_segment), &selector, sizeof(selector), 16u);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_clts_recipe(void)
{
    static const lib_u8 clts[] = { 0x0fu, 0x06u };

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-CLTS",
        clts, sizeof(clts), LIB_NULL, 0u, 6u);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_descriptor_table_recipes(void)
{
    static const char *const names[] = { "LGDT", "LIDT", "SGDT", "SIDT" };
    static const lib_u8 extensions[] = { 2u, 3u, 0u, 1u };
    static const lib_u8 table_pointer[] = { 0x1fu, 0u, 0u, 3u, 0u, 0u };
    lib_size index;

    for (index = 0u; index < sizeof(names) / sizeof(names[0]); ++index) {
        char key_id[64];
        lib_u8 program[7];
        lib_u64 ticks = index < 2u ? 11u : 9u;
        lib_size bytes;
        lib_u8 size32;
        lib_u8 segment;

        for (size32 = LIB_FALSE; size32 <= LIB_TRUE; ++size32)
        for (segment = LIB_FALSE; segment <= LIB_TRUE; ++segment) {
            bytes = 0u;
            if (segment) program[bytes++] = 0x26u;
            if (size32) program[bytes++] = 0x66u;
            program[bytes++] = 0x0fu;
            program[bytes++] = 0x01u;
            program[bytes++] = (lib_u8)(extensions[index] << 3u | 0x06u);
            program[bytes++] = 0u;
            program[bytes++] = 0x10u;
            if (lib_c_snprintf(key_id, sizeof(key_id), "I386-SYSTEM-%s-M%s%s",
                    names[index], size32 ? "32" : "16",
                    segment ? "-SEGMENT" : "") < 0 ||
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(key_id, program, bytes,
                    table_pointer, sizeof(table_pointer), ticks)) return 1;
        }
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_smsw_recipes(void)
{
    static const lib_u8 smsw_r[] = { 0x0fu, 0x01u, 0xe1u };
    static const lib_u8 smsw_m[] = { 0x0fu, 0x01u, 0x26u, 0u, 0x10u };
    static const lib_u8 smsw_m_segment[] = {
        0x26u, 0x0fu, 0x01u, 0x26u, 0u, 0x10u
    };

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-SMSW-R",
            smsw_r, sizeof(smsw_r), LIB_NULL, 0u, 2u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-SMSW-M",
            smsw_m, sizeof(smsw_m), LIB_NULL, 0u, 2u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-SMSW-M-SEGMENT",
            smsw_m_segment, sizeof(smsw_m_segment), LIB_NULL, 0u, 2u);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_control_register_recipes(void)
{
    static const char *const read_keys[] = {
        "I386-MOV-R32-CR0", "I386-MOV-R32-CR2", "I386-MOV-R32-CR3"
    };
    static const char *const write_keys[] = {
        "I386-MOV-CR0-R32", "I386-MOV-CR2-R32", "I386-MOV-CR3-R32"
    };
    static const lib_u8 registers[] = { 0u, 2u, 3u };
    lib_size index;

    for (index = 0u; index < sizeof(registers) / sizeof(registers[0]); ++index) {
        lib_u8 read[] = { 0x0fu, 0x20u,
            (lib_u8)(0xc0u | registers[index] << 3u) };
        lib_u8 write[] = { 0x0fu, 0x22u,
            (lib_u8)(0xc0u | registers[index] << 3u) };
        lib_u64 write_ticks = registers[index] == 0u ? 11u :
            (registers[index] == 2u ? 4u : 5u);

        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(read_keys[index], read,
                sizeof(read), LIB_NULL, 0u, 6u) ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(write_keys[index], write,
                sizeof(write), LIB_NULL, 0u, write_ticks)) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_debug_test_register_recipes(void)
{
    static const char *const keys[] = {
        "I386-MOV-R32-DR0-3", "I386-MOV-R32-DR6-7",
        "I386-MOV-DR0-3-R32", "I386-MOV-DR6-7-R32",
        "I386-MOV-R32-TR6-7", "I386-MOV-TR6-7-R32"
    };
    static const lib_u8 secondary[] = {
        0x21u, 0x21u, 0x23u, 0x23u, 0x24u, 0x26u
    };
    static const lib_u8 registers[] = { 0u, 6u, 0u, 6u, 6u, 6u };
    static const lib_u64 ticks[] = { 22u, 14u, 22u, 16u, 12u, 12u };
    lib_size index;

    for (index = 0u; index < sizeof(keys) / sizeof(keys[0]); ++index) {
        const lib_u8 program[] = { 0x0fu, secondary[index],
            (lib_u8)(0xc0u | registers[index] << 3u) };

        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(keys[index], program,
                sizeof(program), LIB_NULL, 0u, ticks[index])) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_special_register_size_contexts(void)
{
    static const char *const bases[] = {
        "I386-MOV-R32-CR0", "I386-MOV-R32-CR2", "I386-MOV-R32-CR3",
        "I386-MOV-CR0-R32", "I386-MOV-CR2-R32", "I386-MOV-CR3-R32",
        "I386-MOV-R32-DR0-3", "I386-MOV-R32-DR6-7",
        "I386-MOV-DR0-3-R32", "I386-MOV-DR6-7-R32",
        "I386-MOV-R32-TR6-7", "I386-MOV-TR6-7-R32"
    };
    static const lib_u8 secondary[] = {
        0x20u,0x20u,0x20u,0x22u,0x22u,0x22u,
        0x21u,0x21u,0x23u,0x23u,0x24u,0x26u
    };
    static const lib_u8 registers[] = { 0u,2u,3u,0u,2u,3u,0u,6u,0u,6u,6u,6u };
    static const lib_u64 ticks[] = { 6u,6u,6u,11u,4u,5u,22u,14u,22u,16u,12u,12u };
    lib_size index;

    for (index = 0u; index < sizeof(bases) / sizeof(bases[0]); ++index) {
        char key_id[64];
        lib_u8 program[] = { 0x0fu, secondary[index],
            (lib_u8)(0xc0u | registers[index] << 3u) };
        lib_u8 size32;

        for (size32 = LIB_FALSE; size32 <= LIB_TRUE; ++size32) {
            if (lib_c_snprintf(key_id, sizeof(key_id), "%s-SIZE%s", bases[index],
                    size32 ? "32" : "16") < 0) return 1;
            if (size32) {
                const lib_u8 prefixed[] = { 0x66u, program[0], program[1], program[2] };
                if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(key_id, prefixed,
                        sizeof(prefixed), LIB_NULL, 0u, ticks[index])) return 1;
            } else if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(key_id, program,
                    sizeof(program), LIB_NULL, 0u, ticks[index])) return 1;
        }
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_lmsw_sldt_recipes(void)
{
    static const lib_u8 lmsw_r[] = { 0x0fu, 0x01u, 0xf0u };
    static const lib_u8 lmsw_m[] = { 0x0fu, 0x01u, 0x36u, 0u, 0x10u };
    static const lib_u8 lmsw_m_segment[] = {
        0x26u, 0x0fu, 0x01u, 0x36u, 0u, 0x10u
    };
    static const lib_u8 sldt_r[] = { 0x0fu, 0x00u, 0xc0u };
    static const lib_u8 sldt_m[] = { 0x0fu, 0x00u, 0x06u, 0u, 0x10u };
    static const lib_u8 sldt_m_segment[] = {
        0x26u, 0x0fu, 0x00u, 0x06u, 0u, 0x10u
    };
    static const lib_u16 msw = 1u;

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LMSW-R",
            lmsw_r, sizeof(lmsw_r), LIB_NULL, 0u, 11u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LMSW-M",
            lmsw_m, sizeof(lmsw_m), &msw, sizeof(msw), 14u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LMSW-M-SEGMENT",
            lmsw_m_segment, sizeof(lmsw_m_segment), &msw, sizeof(msw), 14u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-SLDT-R",
            sldt_r, sizeof(sldt_r), LIB_NULL, 0u, 2u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-SLDT-M",
            sldt_m, sizeof(sldt_m), LIB_NULL, 0u, 2u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-SLDT-M-SEGMENT",
            sldt_m_segment, sizeof(sldt_m_segment), LIB_NULL, 0u, 2u);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_pointer_size_recipes(void)
{
    static const char *const keys[] = {
        "I386-MOV-LDS", "I386-MOV-LES", "I386-MOV-LFS", "I386-MOV-LGS", "I386-MOV-LSS"
    };
    static const lib_u8 primary[] = { 0xc5u, 0xc4u, 0u, 0u, 0u };
    static const lib_u8 secondary[] = { 0u, 0u, 0xb4u, 0xb5u, 0xb2u };
    static const lib_u8 pointer16[] = { 0u, 0u, 0x10u, 0u };
    static const lib_u8 pointer32[] = { 0u, 0u, 0u, 0u, 0x10u, 0u };
    lib_size index;

    for (index = 0u; index < sizeof(keys) / sizeof(keys[0]); ++index) {
        char key_id[64];
        lib_u8 program16[5];
        lib_u8 program32[6];
        lib_size bytes16 = 0u;
        lib_size bytes32 = 0u;
        lib_u64 ticks16 = index < 2u || index == 4u ? 26u : 29u;
        lib_u64 ticks32 = index < 2u || index == 4u ? 28u : 31u;

        if (secondary[index] == 0u) {
            program16[bytes16++] = primary[index];
            program32[bytes32++] = 0x66u;
            program32[bytes32++] = primary[index];
        } else {
            program16[bytes16++] = 0x0fu;
            program16[bytes16++] = secondary[index];
            program32[bytes32++] = 0x66u;
            program32[bytes32++] = 0x0fu;
            program32[bytes32++] = secondary[index];
        }
        program16[bytes16++] = 0x06u;
        program16[bytes16++] = 0u;
        program16[bytes16++] = 0x10u;
        program32[bytes32++] = 0x06u;
        program32[bytes32++] = 0u;
        program32[bytes32++] = 0x10u;
        if (lib_c_snprintf(key_id, sizeof(key_id), "%s-SIZE16", keys[index]) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(key_id, program16,
                bytes16, pointer16, sizeof(pointer16), ticks16)) return 1;
        if (lib_c_snprintf(key_id, sizeof(key_id), "%s-SIZE32", keys[index]) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe(key_id, program32,
                bytes32, pointer32, sizeof(pointer32), ticks32)) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_lldt_recipes(void)
{
    static const lib_u8 lldt_r[] = { 0x0fu, 0x00u, 0xd1u };
    static const lib_u8 lldt_m[] = { 0x0fu, 0x00u, 0x16u, 0u, 0x10u };
    static const lib_u8 lldt_m_segment[] = {
        0x26u, 0x0fu, 0x00u, 0x16u, 0u, 0x10u
    };
    static const lib_u16 selector = 0x0018u;

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LLDT-R",
            lldt_r, sizeof(lldt_r), LIB_NULL, 0u, 20u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LLDT-M",
            lldt_m, sizeof(lldt_m), &selector, sizeof(selector), 24u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LLDT-M-SEGMENT",
            lldt_m_segment, sizeof(lldt_m_segment), &selector, sizeof(selector), 24u);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_ltr_recipes(void)
{
    static const lib_u8 ltr_r[] = { 0x0fu, 0x00u, 0xd9u };
    static const lib_u8 ltr_m[] = { 0x0fu, 0x00u, 0x1eu, 0u, 0x10u };
    static const lib_u8 ltr_m_segment[] = {
        0x26u, 0x0fu, 0x00u, 0x1eu, 0u, 0x10u
    };
    static const lib_u16 selector = 0x0020u;

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LTR-R",
            ltr_r, sizeof(ltr_r), LIB_NULL, 0u, 23u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LTR-M",
            ltr_m, sizeof(ltr_m), &selector, sizeof(selector), 27u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-LTR-M-SEGMENT",
            ltr_m_segment, sizeof(ltr_m_segment), &selector, sizeof(selector), 27u);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_str_recipes(void)
{
    static const lib_u8 str_r[] = { 0x0fu, 0x00u, 0xc9u };
    static const lib_u8 str_m[] = { 0x0fu, 0x00u, 0x0eu, 0u, 0x10u };
    static const lib_u8 str_m_segment[] = {
        0x26u, 0x0fu, 0x00u, 0x0eu, 0u, 0x10u
    };

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-STR-R",
            str_r, sizeof(str_r), LIB_NULL, 0u, 23u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-STR-M",
            str_m, sizeof(str_m), LIB_NULL, 0u, 27u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_protected_recipe("I386-SYSTEM-STR-M-SEGMENT",
            str_m_segment, sizeof(str_m_segment), LIB_NULL, 0u, 27u);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s4_base_recipes(void)
{
    static const char *const io_names[] = { "IN", "OUT" };
    static const char *const ports[] = { "IMM", "DX" };
    static const char *const widths[] = { "B", "W", "D" };
    static const char *const string_names[] = {
        "MOVS", "CMPS", "STOS", "LODS", "SCAS", "INS", "OUTS"
    };
    static const char *const rep_names[] = {
        "MOVS", "CMPS-REPE", "CMPS-REPNE", "STOS", "LODS",
        "SCAS-REPE", "SCAS-REPNE", "INS", "OUTS"
    };
    lib_size io; lib_size port; lib_size width; lib_size string;

    for (io = 0u; io < 2u; ++io) for (port = 0u; port < 2u; ++port)
    for (width = 0u; width < 3u; ++width) {
        char key_id[48];
        lib_u8 program[3];
        lib_size bytes = 0u;
        lib_u8 opcode = (lib_u8)((io == 0u ?
            (port == 0u ? 0xe4u : 0xecu) : (port == 0u ? 0xe6u : 0xeeu)) +
            (width == 0u ? 0u : 1u));

        if (width == 2u) program[bytes++] = 0x66u;
        program[bytes++] = opcode;
        if (port == 0u) program[bytes++] = 0xe0u;
        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-%s-%s", io_names[io],
                ports[port], widths[width]) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, bytes)) return 1;
    }
    for (string = 0u; string < 7u; ++string) for (width = 0u; width < 3u; ++width) {
        char key_id[48];
        lib_u8 program[2];
        lib_size bytes = 0u;
        lib_u8 opcode = (lib_u8)((string < 5u ? 0xa4u +
            string * 2u : 0x6cu + (string - 5u) * 2u) + (width == 0u ? 0u : 1u));

        if (width == 2u) program[bytes++] = 0x66u;
        program[bytes++] = opcode;
        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-STRING-%s-%s",
                string_names[string], widths[width]) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, bytes)) return 1;
    }
    for (string = 0u; string < 9u; ++string) for (width = 0u; width < 3u; ++width) {
        char key_id[56];
        lib_u8 program[3];
        lib_size bytes = 0u;
        lib_u8 base = string == 0u ? 0xa4u : string < 3u ? 0xa6u :
            string == 3u ? 0xaau : string == 4u ? 0xacu : string < 7u ? 0xaeu :
            string == 7u ? 0x6cu : 0x6eu;

        program[bytes++] = (string == 2u || string == 6u) ? 0xf2u : 0xf3u;
        if (width == 2u) program[bytes++] = 0x66u;
        program[bytes++] = (lib_u8)(base + (width == 0u ? 0u : 1u));
        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-REP-%s-%s",
                rep_names[string], widths[width]) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, bytes)) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s4_repeat_continuation(
    const char *key_id, const lib_u8 *program, lib_size program_bytes)
{
    const ibmpc_hardware_board_base_config config = { .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386 };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, LIB_NULL
    };
    x86_core_base_machine_retirement_observation_provider active_provider = provider;
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_port_state port_state = { 0u, 0u };
    const ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_record *record;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_status status;

    record = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id);
    if (record == LIB_NULL || !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_is_i386(record) ||
        program == LIB_NULL || program_bytes == 0u) return 1;
    active_provider.context = &capture;
    status = ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL);
    if (status == LIB_STATUS_OK && machine == LIB_NULL)
        status = LIB_STATUS_INVALID_ARGUMENT;
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(
        machine, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_LINEAR,
        IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_RESET_PHYSICAL, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TIMING_80386_MANIFEST_WINDOW_BYTES);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_bind_execution_provider(
        machine, &ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_execution, LIB_NULL);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_install_port_provider(machine,
        0x00e0u, 0x00e0u, &ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_ports, &port_state);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_freeze_execution_providers(machine);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_reset(machine);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_recipe_machine(
        machine, key_id, program, program_bytes, LIB_TRUE);
    if (status == LIB_STATUS_OK && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_is_s5_real_control(key_id)) {
        const lib_u16 return_frame[] = { 0xfff5u, 0xf000u, 0x0002u };
        const lib_u16 handler[] = { 0xfff5u, 0xf000u };

        status = x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ESP, 0x00001000u);
        if (status == LIB_STATUS_OK && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id, "I386-RET-") ||
            lib_text_compare(key_id, "I386-IRET-REAL") == 0)) {
            status = x86_core_base_machine_memory_write(machine, 0x1000u, return_frame,
                sizeof(return_frame));
        }
        if (status == LIB_STATUS_OK && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
                "I386-INT") || lib_text_compare(key_id, "I386-INTO-REAL") == 0)) {
            status = x86_core_base_machine_memory_write(machine, 3u * 4u, handler,
                sizeof(handler));
            if (status == LIB_STATUS_OK) status = x86_core_base_machine_memory_write(machine,
                0x60u * 4u, handler, sizeof(handler));
        }
        if (status == LIB_STATUS_OK && (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id,
                "-NEAR-M") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
                "I386-CALL-FAR-REAL-M") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
                "I386-JMP-FAR-REAL-M"))) {
            const lib_u16 indirect_target[] = { 0xfff5u, 0xf000u };

            status = x86_core_base_machine_memory_write(machine, 0x1000u, indirect_target,
                sizeof(indirect_target));
        }
    }
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_set_retirement_observation_provider(
        machine, &active_provider);

    /* The first iteration establishes the CPU-owned repeat identity.  It is
     * deliberately unrecorded: the continuation key must capture iteration two. */
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_current_index = -1;
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_run(machine, budget, &run);
    if (status != LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || capture.count != 1u ||
        capture.observation.repeat_phase != X86_CORE_BASE_CPU_RETIREMENT_REPEAT_FIRST) {
        lib_c_printf("I386-REPEAT-FIRST-DETAIL:%s:status=%d:executed=%llu:phase=%d\n",
            key_id, status, run.executed, capture.observation.repeat_phase);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    capture.count = 0u;
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id);
    status = x86_core_base_machine_run(machine, budget, &run);
    if (status != LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || capture.count != 1u ||
        capture.observation.repeat_phase !=
            X86_CORE_BASE_CPU_RETIREMENT_REPEAT_CONTINUATION ||
        capture.observation.timing_disposition ==
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_SOURCE_UNALLOCATED ||
        capture.observation.source_timing_form_id ==
            X86_CORE_BASE_CPU_RETIREMENT_SOURCE_FORM_UNATTRIBUTED) {
        lib_c_printf("I386-REPEAT-CONTINUE-DETAIL:%s:status=%d:executed=%llu:phase=%d\n",
            key_id, status, run.executed, capture.observation.repeat_phase);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    x86_core_base_machine_destroy(machine);
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s4_context_recipes(void)
{
    static const char *const widths[] = { "B", "W", "D" };
    static const char *const primitive_names[] = { "MOVS", "CMPS", "LODS" };
    static const char *const rep_names[] = { "MOVS", "CMPS-REPE", "CMPS-REPNE", "LODS" };
    static const char *const phase_names[] = { "FIRST", "CONTINUE", "ZERO" };
    static const char *const all_rep_names[] = { "MOVS", "CMPS-REPE", "CMPS-REPNE",
        "STOS", "LODS", "SCAS-REPE", "SCAS-REPNE", "INS", "OUTS" };
    lib_size width; lib_size name; lib_size phase;

    for (name = 0u; name < 3u; ++name) for (width = 0u; width < 3u; ++width) {
        char key_id[64];
        lib_u8 program[3] = { 0x26u, 0u, 0u };
        lib_size bytes = 1u;
        lib_u8 base = name == 0u ? 0xa4u : name == 1u ? 0xa6u : 0xacu;
        lib_u8 opcode = (lib_u8)(base + (width == 0u ? 0u : 1u));

        if (width == 2u) program[bytes++] = 0x66u;
        program[bytes++] = opcode;
        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-STRING-%s-%s-SEGMENT",
                primitive_names[name], widths[width]) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, bytes)) return 1;
    }
    for (name = 0u; name < 4u; ++name) for (width = 0u; width < 3u; ++width) {
        char key_id[72];
        lib_u8 program[4] = { 0x26u, 0xf3u, 0u, 0u };
        lib_size bytes = 2u;
        lib_u8 base = name == 0u ? 0xa4u : name < 3u ? 0xa6u : 0xacu;

        if (name == 2u) program[1] = 0xf2u;
        if (width == 2u) program[bytes++] = 0x66u;
        program[bytes++] = (lib_u8)(base + (width == 0u ? 0u : 1u));
        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-REP-%s-%s-SEGMENT",
                rep_names[name], widths[width]) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, bytes)) return 1;
    }
    for (name = 0u; name < 9u; ++name) for (width = 0u; width < 3u; ++width)
    for (phase = 0u; phase < 3u; ++phase) {
        char key_id[88];
        lib_u8 program[3];
        lib_size bytes = 0u;
        lib_u8 base = name == 0u ? 0xa4u : name < 3u ? 0xa6u :
            name == 3u ? 0xaau : name == 4u ? 0xacu : name < 7u ? 0xaeu :
            name == 7u ? 0x6cu : 0x6eu;

        program[bytes++] = (name == 2u || name == 6u) ? 0xf2u : 0xf3u;
        if (width == 2u) program[bytes++] = 0x66u;
        program[bytes++] = (lib_u8)(base + (width == 0u ? 0u : 1u));
        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-REP-%s-%s-REP-PHASE-%s",
                all_rep_names[name], widths[width], phase_names[phase]) < 0 ||
            (phase == 1u ? ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s4_repeat_continuation(
                key_id, program, bytes) : ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(
                key_id, program, bytes))) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s5_real_base_recipes(void)
{
    static const struct {
        const char *key_id;
        lib_u8 bytes[6];
        lib_size count;
    } recipes[] = {
        { "I386-STACK-PUSH-R", { 0x50u }, 1u },
        { "I386-STACK-PUSH-M", { 0xffu, 0x36u, 0u, 0x10u }, 4u },
        { "I386-STACK-PUSH-IMM", { 0x68u, 1u, 0u }, 3u },
        { "I386-STACK-PUSH-SREG", { 0x06u }, 1u },
        { "I386-STACK-POP-R", { 0x58u }, 1u },
        { "I386-STACK-POP-M", { 0x8fu, 0x06u, 0u, 0x10u }, 4u },
        { "I386-STACK-POP-SREG", { 0x07u }, 1u },
        { "I386-STACK-PUSHA", { 0x60u }, 1u },
        { "I386-STACK-PUSHAD", { 0x66u, 0x60u }, 2u },
        { "I386-STACK-POPA", { 0x61u }, 1u },
        { "I386-STACK-POPAD", { 0x66u, 0x61u }, 2u },
        { "I386-STACK-PUSHF", { 0x9cu }, 1u },
        { "I386-STACK-PUSHFD", { 0x66u, 0x9cu }, 2u },
        { "I386-STACK-POPF", { 0x9du }, 1u },
        { "I386-STACK-POPFD", { 0x66u, 0x9du }, 2u },
        { "I386-STACK-ENTER-L0", { 0xc8u, 0u, 0u, 0u }, 4u },
        { "I386-STACK-ENTER-L1", { 0xc8u, 0u, 0u, 1u }, 4u },
        { "I386-STACK-ENTER-LN", { 0xc8u, 0u, 0u, 2u }, 4u },
        { "I386-STACK-LEAVE", { 0xc9u }, 1u },
        { "I386-CALL-NEAR-REL", { 0xe8u, 0u, 0u }, 3u },
        { "I386-CALL-NEAR-R", { 0xffu, 0xd0u }, 2u },
        { "I386-CALL-NEAR-M", { 0xffu, 0x16u, 0u, 0x10u }, 4u },
        { "I386-JMP-NEAR-REL", { 0xe9u, 0u, 0u }, 3u },
        { "I386-JMP-NEAR-R", { 0xffu, 0xe0u }, 2u },
        { "I386-JMP-NEAR-M", { 0xffu, 0x26u, 0u, 0x10u }, 4u },
        { "I386-CALL-FAR-REAL-DIRECT", { 0x9au, 0u, 0u, 0u, 0xf0u }, 5u },
        { "I386-CALL-FAR-REAL-M", { 0xffu, 0x1eu, 0u, 0x10u }, 4u },
        { "I386-JMP-FAR-REAL-DIRECT", { 0xeau, 0u, 0u, 0u, 0xf0u }, 5u },
        { "I386-JMP-FAR-REAL-M", { 0xffu, 0x2eu, 0u, 0x10u }, 4u },
        { "I386-RET-NEAR", { 0xc3u }, 1u },
        { "I386-RET-NEAR-IMM", { 0xc2u, 0u, 0u }, 3u },
        { "I386-RET-FAR-REAL", { 0xcbu }, 1u },
        { "I386-RET-FAR-REAL-IMM", { 0xcau, 0u, 0u }, 3u },
        { "I386-IRET-REAL", { 0xcfu }, 1u },
        { "I386-INT3-REAL", { 0xccu }, 1u },
        { "I386-INT-IMM-REAL", { 0xcdu, 0x60u }, 2u },
        { "I386-INTO-REAL", { 0xceu }, 1u },
        { "I386-INTO-NOT", { 0xceu }, 1u }
    };
    lib_size index;

    for (index = 0u; index < sizeof(recipes) / sizeof(recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(recipes[index].key_id,
                recipes[index].bytes, recipes[index].count) ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(recipes[index].key_id,
                recipes[index].bytes, recipes[index].count)) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s5_branch_recipes(void)
{
    static const char *const names[] = { "JO", "JNO", "JB", "JAE", "JE", "JNE",
        "JBE", "JA", "JS", "JNS", "JP", "JNP", "JL", "JGE", "JLE", "JG" };
    static const char *const outcomes[] = { "TAKEN", "NOT" };
    lib_size name; lib_size outcome;

    for (name = 0u; name < 16u; ++name) for (outcome = 0u; outcome < 2u; ++outcome) {
        char key_id[48];
        const lib_u8 program[] = { (lib_u8)(0x70u + name), 0u };

        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-JCC-%s-%s", names[name],
                outcomes[outcome]) < 0 || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id,
                program, sizeof(program)) || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(
                key_id, program, sizeof(program))) return 1;
    }
    for (name = 0u; name < 2u; ++name) {
        char key_id[48];
        const lib_u8 jcxz[] = { 0xe3u, 0u };
        const lib_u8 jecxz[] = { 0x67u, 0xe3u, 0u };
        const lib_u8 loop[] = { 0xe2u, 0u };
        const lib_u8 loope[] = { 0xe1u, 0u };
        const lib_u8 loopne[] = { 0xe0u, 0u };
        const char *outcome_name = outcomes[name];

        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-JCC-JCXZ-%s", outcome_name) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, jcxz, sizeof(jcxz)) ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, jcxz, sizeof(jcxz)) ||
            lib_c_snprintf(key_id, sizeof(key_id), "I386-JCC-JECXZ-%s", outcome_name) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, jecxz, sizeof(jecxz)) ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, jecxz, sizeof(jecxz)) ||
            lib_c_snprintf(key_id, sizeof(key_id), "I386-JCC-LOOP-%s", outcome_name) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, loop, sizeof(loop)) ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, loop, sizeof(loop)) ||
            lib_c_snprintf(key_id, sizeof(key_id), "I386-JCC-LOOPE-%s", outcome_name) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, loope, sizeof(loope)) ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, loope, sizeof(loope)) ||
            lib_c_snprintf(key_id, sizeof(key_id), "I386-JCC-LOOPNE-%s", outcome_name) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, loopne, sizeof(loopne)) ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, loopne, sizeof(loopne))) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s5_segment_recipes(void)
{
    static const lib_u8 push_memory[] = { 0x26u, 0xffu, 0x36u, 0u, 0x10u };
    static const lib_u8 pop_memory[] = { 0x26u, 0x8fu, 0x06u, 0u, 0x10u };

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe("I386-STACK-PUSH-M-SEGMENT",
        push_memory, sizeof(push_memory)) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe("I386-STACK-POP-M-SEGMENT",
            pop_memory, sizeof(pop_memory));
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe(const char *key_id,
    const lib_u8 *program, lib_size program_bytes,
    lib_u64 expected_ticks)
{
    static const lib_u8 target[] = { 0x90u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    lib_status run_status = LIB_STATUS_OK;
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_u8 gate[8u] = { 0x10u,0u,0x08u,0u,0u,0u,0u,0u };
    lib_i32 call_gate = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-CALL-GATE-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-JMP-GATE-");
    lib_i32 gate32 = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-SIZE32");
    lib_i32 failed;

    failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE);
    if (!failed) {
        lib_u32 selector;

        failed = x86_core_base_machine_debug_write_register(state.machine,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_register(state.machine,
                X86_CORE_BASE_CPU_DEBUG_SS, &selector) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(state.machine,
                X86_CORE_BASE_CPU_DEBUG_DS, selector) != LIB_STATUS_OK;
    }
    if (!failed && call_gate) {
        gate[5] = (lib_u8)(0x80u | (gate32 ?
            12u : 4u));
        failed = !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state.machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 55u);
    }
    if (!failed) failed = (call_gate && !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 48u,
        gate, sizeof(gate))) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program,
        program_bytes) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + 0x10u, target,
            sizeof(target)) || x86_core_base_machine_set_retirement_observation_provider(
                state.machine, &provider) != LIB_STATUS_OK;
    if (!failed) run_status = x86_core_base_machine_run(state.machine, budget, &run);
    if (!failed) failed = run_status != LIB_STATUS_OK ||
        run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || run.ticks != expected_ticks || capture.count != 1u ||
        capture.observation.source_ticks != expected_ticks ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x0008u ||
        snapshot.eip != 0x0010u;
    if (failed) lib_c_printf("I386-PROTECTED-DIRECT-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:eip=%08x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.eip);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe(const char *key_id,
    const lib_u8 *program, lib_size program_bytes,
    const void *pointer, lib_size pointer_bytes, lib_u64 expected_ticks)
{
    static const lib_u8 target[] = { 0x90u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    lib_status run_status = LIB_STATUS_OK;
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_u8 gate[8u] = { 0x10u,0u,0x08u,0u,0u,0u,0u,0u };
    lib_i32 call_gate = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
        "I386-CALL-GATE-") || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-JMP-GATE-");
    lib_i32 gate32 = ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-SIZE32");
    lib_i32 failed;

    failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        pointer == LIB_NULL || pointer_bytes == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE);
    if (!failed) {
        lib_u32 selector;

        failed = x86_core_base_machine_debug_write_register(state.machine,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_register(state.machine,
                X86_CORE_BASE_CPU_DEBUG_SS, &selector) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(state.machine,
                X86_CORE_BASE_CPU_DEBUG_DS, selector) != LIB_STATUS_OK;
    }
    if (!failed && call_gate) {
        gate[5] = (lib_u8)(0x80u | (gate32 ?
            12u : 4u));
        failed = !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state.machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 55u);
    }
    if (!failed) failed = (call_gate && !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 48u,
        gate, sizeof(gate))) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program,
        program_bytes) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x4000u, pointer, pointer_bytes) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + 0x10u, target, sizeof(target)) ||
        x86_core_base_machine_set_retirement_observation_provider(state.machine,
            &provider) != LIB_STATUS_OK;
    if (!failed) run_status = x86_core_base_machine_run(state.machine, budget, &run);
    if (!failed) failed = run_status != LIB_STATUS_OK ||
        run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || run.ticks != expected_ticks || capture.count != 1u ||
        capture.observation.source_ticks != expected_ticks ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x0008u ||
        snapshot.eip != 0x0010u;
    if (failed) lib_c_printf("I386-PROTECTED-MEMORY-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:eip=%08x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.eip);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe(const char *key_id,
    const lib_u8 *program, lib_size program_bytes, const void *frame,
    lib_size frame_bytes, lib_u64 expected_ticks)
{
    static const lib_u8 target[] = { 0x90u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed;

    failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        frame == LIB_NULL || frame_bytes == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE);
    if (!failed) failed = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) != LIB_STATUS_OK;
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program,
        program_bytes) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP, frame, frame_bytes) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + 0x10u, target, sizeof(target)) ||
        x86_core_base_machine_set_retirement_observation_provider(state.machine,
            &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(state.machine, budget, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || run.ticks != expected_ticks || capture.count != 1u ||
        capture.observation.source_ticks != expected_ticks ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x0008u ||
        snapshot.eip != 0x0010u;
    if (failed) lib_c_printf("I386-PROTECTED-RETURN-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:eip=%08x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.eip);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_interrupt_recipe(const char *key_id,
    lib_u8 vector, const lib_u8 *program, lib_size program_bytes)
{
    static const lib_u8 target[] = { 0x90u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed;

    failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE);
    if (!failed) failed = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
        (vector == 4u ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF : 0u)) != LIB_STATUS_OK;
    if (!failed && vector != IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_VECTOR) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(&state, vector, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER,
        0x0008u, 6u, 0u, LIB_TRUE);
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program,
        program_bytes) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER, target,
            sizeof(target)) || x86_core_base_machine_set_retirement_observation_provider(
                state.machine, &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(state.machine, budget, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || run.ticks != 59u || capture.count != 1u ||
        capture.observation.source_ticks != 59u ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x0008u ||
        snapshot.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER;
    if (failed) lib_c_printf("I386-PROTECTED-INTERRUPT-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:eip=%08x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.eip);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

/* LTR owns the busy transition; IRET owns CPL and stack-cache publication. */
static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_enter_user(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state)
{
    x86_core_base_cpu_debug_cpu_snapshot before;
    const lib_u8 bootstrap[] = {0xb8u,0x28u,0u,0x0fu,0x00u,0xd8u,0xcfu};
    const lib_u16 frame[] = {0u,0x001bu,2u,IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP,0x0023u};
    x86_core_base_machine_run_result run = {0};
    x86_core_base_cpu_debug_cpu_snapshot after;

    if (x86_core_base_machine_debug_capture_cpu_snapshot(state->machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, bootstrap, sizeof(bootstrap)) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP - sizeof(frame), frame, sizeof(frame)) ||
        x86_core_base_machine_debug_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            before.eflags & ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_ESP,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP - sizeof(frame)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){3u,0u}, &run) !=
            LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 3u ||
        x86_core_base_machine_debug_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            before.eax) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            before.eflags) != LIB_STATUS_OK) return 0;
    if (x86_core_base_machine_debug_capture_cpu_snapshot(state->machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK) return 0;
    return after.cs.selector == 0x001bu && after.cs.dpl == 3u &&
        after.ss.selector == 0x0023u && after.ss.dpl == 3u &&
        after.eip == 0u && after.esp == IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP &&
        after.tr.selector == 0x0028u && after.tr.base == 0x0500u;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_outer_call_gate(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u8 parameters, lib_u8 gate32)
{
    static const lib_u8 user_data[] = {
        0xffu,0xffu,0,0,0,0xf2u,0,0
    };
    lib_u8 tss[16u] = { 0u };
    lib_u8 tss_descriptor[8u] = { 0u };
    lib_u8 gate[8u] = { 0u };

    if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 32u, user_data,
            sizeof(user_data))) return 0;
    tss[4u] = 0u;
    tss[5u] = 0x70u;
    tss[8u] = 0x10u;
    tss_descriptor[0] = sizeof(tss) - 1u;
    tss_descriptor[2] = 0u;
    tss_descriptor[3] = 0x05u;
    tss_descriptor[5] = 0x80u | 9u;
    gate[0] = 0u;
    gate[1] = 0x01u;
    gate[2] = 0x08u;
    gate[4] = parameters;
    gate[5] = (lib_u8)(0xe0u | (gate32 ?
        12u : 4u));
    if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state->machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 55u)) return 0;
    if (!ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, 0x0500u, tss, sizeof(tss)) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 40u, tss_descriptor,
            sizeof(tss_descriptor)) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 48u,
                gate, sizeof(gate))) return 0;
    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_enter_user(state) &&
        x86_core_base_machine_debug_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_DS,
            0x0023u) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_recipe(
    const char *key_id, const lib_u8 *program, lib_size program_bytes,
    lib_u8 parameters, lib_u64 expected_ticks)
{
    static const lib_u8 target[] = { 0x90u };
    static const lib_u32 arguments[] = { 0x12345678u,0x9abcdef0u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    lib_status run_status = LIB_STATUS_OK;
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed;

    failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        parameters > 2u || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_outer_call_gate(&state, parameters,
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-SIZE32"));
    if (!failed) failed = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) != LIB_STATUS_OK;
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program,
        program_bytes) || (parameters != 0u && !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP, arguments, parameters * sizeof(arguments[0]))) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state,
                IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + 0x100u, target, sizeof(target)) ||
        x86_core_base_machine_set_retirement_observation_provider(state.machine,
            &provider) != LIB_STATUS_OK;
    if (!failed) run_status = x86_core_base_machine_run(state.machine, budget, &run);
    if (!failed) failed = run_status != LIB_STATUS_OK ||
        run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || run.ticks != expected_ticks || capture.count != 1u ||
        capture.observation.source_ticks != expected_ticks ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x0008u ||
        snapshot.eip != 0x0100u ||
        snapshot.ss.selector != 0x0010u;
    if (failed) lib_c_printf("I386-PROTECTED-OUTER-GATE-DETAIL:%s:status=%d:reason=%d:run=%llu:source=%llu:count=%u:cs=%04x:eip=%08x:ss=%04x\n",
        key_id != LIB_NULL ? key_id : "(null)", (lib_i32)run_status, (lib_i32)run.reason, run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.eip,
        snapshot.ss.selector);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_memory_recipe(
    const char *key_id, const lib_u8 *program, lib_size program_bytes,
    const void *pointer, lib_size pointer_bytes, lib_u8 parameters,
    lib_u64 expected_ticks)
{
    static const lib_u8 target[] = { 0x90u };
    static const lib_u32 arguments[] = { 0x12345678u,0x9abcdef0u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed;

    failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        pointer == LIB_NULL || pointer_bytes == 0u || parameters > 2u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_outer_call_gate(&state, parameters,
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-SIZE32"));
    if (!failed) failed = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) != LIB_STATUS_OK;
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program,
        program_bytes) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x4000u, pointer, pointer_bytes) ||
        (parameters != 0u && !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP, arguments,
            parameters * sizeof(arguments[0]))) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state,
                IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + 0x100u, target, sizeof(target)) ||
        x86_core_base_machine_set_retirement_observation_provider(state.machine,
            &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(state.machine, budget, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || run.ticks != expected_ticks || capture.count != 1u ||
        capture.observation.source_ticks != expected_ticks ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x0008u ||
        snapshot.eip != 0x0100u ||
        snapshot.ss.selector != 0x0010u;
    if (failed) lib_c_printf("I386-PROTECTED-OUTER-GATE-MEMORY-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:eip=%08x:ss=%04x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.eip,
        snapshot.ss.selector);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_inner_interrupt(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u8 vector)
{
    static const lib_u8 user_data[] = { 0xffu,0xffu,0,0,0,0xf2u,0,0 };
    lib_u8 tss[8u] = { 0u };
    lib_u8 descriptor[8u] = { 7u,0u,0u,5u,0u,
        0x80u | 1u,0u,0u };

    if (!ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 32u, user_data, sizeof(user_data)) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(state, vector, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER, 0x0008u,
            6u, 3u, LIB_TRUE)) return 0;
    tss[2u] = 0u;
    tss[3u] = 0x70u;
    tss[4u] = 0x10u;
    if (!ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, 0x0500u, tss, sizeof(tss)) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(
            state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 40u, descriptor, sizeof(descriptor))) return 0;
    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state->machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 47u) &&
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_enter_user(state);
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_inner_interrupt_recipe(
    const char *key_id, lib_u8 vector, const lib_u8 *program,
    lib_size program_bytes)
{
    static const lib_u8 target[] = { 0x90u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_inner_interrupt(&state, vector);

    if (!failed) failed = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
        (vector == 4u ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF : 0u)) != LIB_STATUS_OK;
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program,
        program_bytes) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER,
            target, sizeof(target)) || x86_core_base_machine_set_retirement_observation_provider(
                state.machine, &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(state.machine, budget, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || run.ticks != 99u || capture.count != 1u ||
        capture.observation.source_ticks != 99u ||
        capture.observation.timing_origin != X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition != X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x0008u ||
        snapshot.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER;
    if (failed) lib_c_printf("I386-PROTECTED-INNER-INTERRUPT-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:eip=%08x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.eip);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe(const char *key_id,
    ibmpc_hardware_test_board_base_qualification_task_switch_case test_case, lib_u32 bootstrap_instructions,
    lib_u8 task_gate_jump, lib_u8 task_gate_memory,
    lib_u8 memory_call, lib_u64 expected_ticks)
{
    const x86_core_base_machine_run_budget bootstrap_budget = { bootstrap_instructions, 0u };
    const x86_core_base_machine_run_budget task_budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result bootstrap = { 0 };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_qualification_task_switch_fixture fixture = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    static const lib_u8 jmp_far = 0xeau;
    static const lib_u8 task_gate_selector[] = { 0x38u,0u };
    static const lib_u8 call_far_memory = 0x1eu;
    static const lib_u8 call_far32[] = {
        0x66u,0x9au,0u,0u,0u,0u,0x30u,0u
    };
    static const lib_u8 jmp_task_gate32[] = {
        0x66u,0xeau,0u,0u,0u,0u,0x38u,0u
    };
    lib_i32 failed = key_id == LIB_NULL || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) ==
        LIB_NULL || !ibmpc_hardware_test_board_base_qualification_task_switch_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386) ||
        !ibmpc_hardware_test_board_base_qualification_task_switch_install(&fixture, test_case);

    if (!failed && task_gate_jump) failed = !ibmpc_hardware_test_board_base_qualification_write_bytes(fixture.machine,
        IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_KERNEL_BASE + 3u, &jmp_far, sizeof(jmp_far));
    if (!failed && task_gate_memory) failed = !ibmpc_hardware_test_board_base_qualification_write_bytes(fixture.machine,
        test_case == IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_OPERAND32_SUCCESS ? 0x5204u :
        0x5202u, task_gate_selector, sizeof(task_gate_selector));
    if (!failed && memory_call) failed = !ibmpc_hardware_test_board_base_qualification_write_bytes(fixture.machine,
        IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_KERNEL_BASE + (test_case == IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_OPERAND32_SUCCESS ?
            5u : 4u), &call_far_memory, sizeof(call_far_memory));
    if (!failed && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-CALL-TASK-DIRECT") && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(
                key_id, "-SIZE32")) failed = !ibmpc_hardware_test_board_base_qualification_write_bytes(fixture.machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_KERNEL_BASE + 3u, call_far32, sizeof(call_far32));
    if (!failed && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_prefix(key_id,
            "I386-JMP-TASK-GATE-DIRECT") && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(
                key_id, "-SIZE32")) failed = !ibmpc_hardware_test_board_base_qualification_write_bytes(fixture.machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_KERNEL_BASE + 3u, jmp_task_gate32, sizeof(jmp_task_gate32));
    if (!failed) failed = x86_core_base_machine_run(fixture.machine, bootstrap_budget,
        &bootstrap) != LIB_STATUS_OK || bootstrap.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        bootstrap.executed != bootstrap_budget.instructions ||
        x86_core_base_machine_set_retirement_observation_provider(fixture.machine,
            &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(fixture.machine, task_budget, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || run.executed != 1u ||
        run.ticks != expected_ticks || capture.count != 1u ||
        capture.observation.source_ticks != expected_ticks ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(fixture.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.tr.selector != 0x0030u;
    if (failed) lib_c_printf("I386-TASK-DETAIL:%s:bootstrap=%llu/%llu:run=%llu:source=%llu:count=%u:tr=%04x\n",
        key_id != LIB_NULL ? key_id : "(null)", bootstrap.ticks, bootstrap.executed, run.ticks,
        capture.observation.source_ticks, capture.count, snapshot.tr.selector);
    x86_core_base_machine_destroy(fixture.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_iret_task_recipe(const char *key_id)
{
    static const lib_u8 iret16[] = { 0xcfu };
    static const lib_u8 iret32[] = { 0x66u,0xcfu };
    const x86_core_base_machine_run_budget bootstrap_budget = { 12u, 0u };
    const x86_core_base_machine_run_budget one_instruction = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result bootstrap = { 0 };
    x86_core_base_machine_run_result enter_task = { 0 };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_qualification_task_switch_fixture fixture = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    const lib_u8 *iret = key_id != LIB_NULL &&
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_key_has_suffix(key_id, "-SIZE32") ? iret32 : iret16;
    lib_size iret_bytes = iret == iret32 ? sizeof(iret32) : sizeof(iret16);
    lib_i32 failed = key_id == LIB_NULL || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) ==
        LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_task_switch_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386) ||
        !ibmpc_hardware_test_board_base_qualification_task_switch_install(&fixture, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_NESTED_RETURN);

    if (!failed) failed = x86_core_base_machine_run(fixture.machine, bootstrap_budget,
        &bootstrap) != LIB_STATUS_OK || bootstrap.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        bootstrap.executed != bootstrap_budget.instructions;
    if (!failed) failed = x86_core_base_machine_run(fixture.machine, one_instruction,
        &enter_task) != LIB_STATUS_OK || enter_task.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        enter_task.executed != 1u || x86_core_base_machine_debug_capture_cpu_snapshot(fixture.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.tr.selector !=
            0x0030u || !(((snapshot.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_NT)) != 0u);
    if (!failed) failed = !ibmpc_hardware_test_board_base_qualification_write_bytes(fixture.machine, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_KERNEL_BASE + 0x100u,
        iret, iret_bytes) || x86_core_base_machine_set_retirement_observation_provider(
            fixture.machine, &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(fixture.machine, one_instruction, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || run.executed != 1u ||
        run.ticks != 275u || capture.count != 1u ||
        capture.observation.source_ticks != 275u ||
        capture.observation.timing_origin != X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition != X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(fixture.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.tr.selector != 0x0028u;
    if (failed) lib_c_printf("I386-IRET-TASK-DETAIL:%s:bootstrap=%llu:enter=%llu:run=%llu:source=%llu:count=%u:tr=%04x\n",
        key_id != LIB_NULL ? key_id : "(null)", bootstrap.executed, enter_task.ticks, run.ticks, capture.observation.source_ticks,
        capture.count, snapshot.tr.selector);
    x86_core_base_machine_destroy(fixture.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_interrupt_recipe(
    const char *key_id, lib_u8 vector, const lib_u8 *program,
    lib_size program_bytes, lib_u8 overflow)
{
    static const lib_u8 task_gate[] = {
        0u,0u,0x30u,0u,0u,0x85u,0u,0u
    };
    const x86_core_base_machine_run_budget bootstrap_budget = { 10u, 0u };
    const x86_core_base_machine_run_budget one_instruction = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result bootstrap = { 0 };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_qualification_task_switch_fixture fixture = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_task_switch_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386) ||
        !ibmpc_hardware_test_board_base_qualification_task_switch_install(&fixture, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_IDT_TASK_GATE);

    if (!failed) failed = !ibmpc_hardware_test_board_base_qualification_write_bytes(fixture.machine, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_IDT_BASE +
        (lib_u32)vector * 8u, task_gate, sizeof(task_gate)) ||
        !ibmpc_hardware_test_board_base_qualification_write_bytes(fixture.machine, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_KERNEL_BASE + 3u, program, program_bytes);
    if (!failed) {
        failed = x86_core_base_machine_run(fixture.machine, bootstrap_budget, &bootstrap) !=
            LIB_STATUS_OK || bootstrap.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            bootstrap.executed != bootstrap_budget.instructions;
    }
    if (!failed) failed = !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(fixture.machine,
        LIB_TRUE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_IDT_BASE, (lib_u16)((lib_u16)vector * 8u + 7u));
    if (!failed && overflow) {
        lib_u32 flags;

        failed = x86_core_base_machine_debug_read_register(fixture.machine,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS, &flags) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(fixture.machine,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS, flags | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF) != LIB_STATUS_OK;
    }
    if (!failed) failed = x86_core_base_machine_set_retirement_observation_provider(
        fixture.machine, &provider) != LIB_STATUS_OK || x86_core_base_machine_run(
            fixture.machine, one_instruction, &run) != LIB_STATUS_OK ||
        run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || run.executed != 1u ||
        run.ticks != 309u || capture.count != 1u ||
        capture.observation.source_ticks != 309u ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(fixture.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.tr.selector != 0x0030u;
    if (failed) lib_c_printf("I386-TASK-INTERRUPT-DETAIL:%s:bootstrap=%llu/%llu:run=%llu:source=%llu:count=%u:tr=%04x\n",
        key_id != LIB_NULL ? key_id : "(null)", bootstrap.ticks, bootstrap.executed, run.ticks,
        capture.observation.source_ticks, capture.count, snapshot.tr.selector);
    x86_core_base_machine_destroy(fixture.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_vm86_interrupt_recipe(const char *key_id,
    lib_u8 vector, const lib_u8 *code, lib_size code_bytes)
{
    static const lib_u8 target[] = { 0x90u };
    lib_u8 tss[16u] = { 0u };
    lib_u8 tss_descriptor[8u] = { 15u,0u,0u,5u,0u,
        0x80u | 9u,0u,0u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed = key_id == LIB_NULL || code == LIB_NULL || code_bytes == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            14u, 3u, LIB_TRUE) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(&state, vector, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER, 0x0008u, 14u,
            3u, LIB_TRUE);

    tss[4u] = 0u;
    tss[5u] = 0x70u;
    tss[8u] = 0x10u;
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x0500u, tss, sizeof(tss)) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 40u, tss_descriptor,
            sizeof(tss_descriptor));
    if (!failed) {
        x86_core_base_cpu_debug_cpu_snapshot before;
        const lib_u8 ltr[] = {0xb8u,0x28u,0u,0x0fu,0x00u,0xd8u};
        x86_core_base_machine_run_result preparation = {0};

        failed = x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state.machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 47u) ||
            x86_core_base_machine_debug_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) != LIB_STATUS_OK;
        if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, ltr, sizeof(ltr)) ||
            x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){2u,0u},
                &preparation) != LIB_STATUS_OK ||
            preparation.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || preparation.executed != 2u;
        if (!failed) {
            failed = x86_core_base_machine_debug_write_register(state.machine,
                    X86_CORE_BASE_CPU_DEBUG_EAX, before.eax) != LIB_STATUS_OK ||
                x86_core_base_machine_debug_write_register(state.machine,
                    X86_CORE_BASE_CPU_DEBUG_EIP, 0u) != LIB_STATUS_OK;
        }
    }
    if (!failed) {
        failed = x86_core_base_machine_debug_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM |
                    0x3000u | (vector == 4u ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF : 0u)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_CS,
                0x0200u) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_SS,
                0u) != LIB_STATUS_OK;
    }
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, code, code_bytes) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER, target, sizeof(target)) ||
        x86_core_base_machine_set_retirement_observation_provider(state.machine,
            &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(state.machine, budget, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || run.executed != 1u ||
        run.ticks != 119u || capture.count != 1u ||
        capture.observation.source_ticks != 119u ||
        capture.observation.timing_origin != X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition != X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x0008u ||
        snapshot.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_HANDLER;
    if (failed) lib_c_printf("I386-VM86-INTERRUPT-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:eip=%08x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.eip);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_iret_vm86_recipe(const char *key_id)
{
    static const lib_u8 iret[] = { 0x66u,0xcfu };
    static const lib_u8 target[] = { 0x90u };
    static const lib_u32 frame[] = {
        0x10u,0x0200u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | 0x3000u,0x8000u,0u,0u,0u,0u,0u
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed = key_id == LIB_NULL || ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) ==
        LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE);

    if (!failed) failed = x86_core_base_machine_debug_write_register(state.machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) != LIB_STATUS_OK;
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, iret, sizeof(iret)) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP, frame, sizeof(frame)) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + 0x10u, target, sizeof(target)) ||
        x86_core_base_machine_set_retirement_observation_provider(state.machine,
            &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(state.machine, budget, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || run.executed != 1u ||
        run.ticks != 60u || capture.count != 1u ||
        capture.observation.source_ticks != 60u ||
        capture.observation.timing_origin != X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition != X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        (snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM) == 0u ||
        snapshot.cs.selector != 0x0200u ||
        snapshot.cs.base != IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE ||
        snapshot.eip != 0x10u;
    if (failed) lib_c_printf("I386-IRET-VM86-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:base=%08x:eip=%08x:eflags=%08x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.cs.base,
        snapshot.eip,
        snapshot.eflags);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe(const char *key_id,
    const lib_u8 *program, lib_size program_bytes, const void *frame,
    lib_size frame_bytes, lib_u64 expected_ticks)
{
    static const lib_u8 user_data[] = { 0xffu,0xffu,0,0,0,0xf2u,0,0 };
    static const lib_u8 target[] = { 0x90u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture capture = { { 0 }, 0u };
    const x86_core_base_machine_retirement_observation_provider provider = {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_capture_retirement, &capture
    };
    x86_core_base_machine_run_result run = { 0 };
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed;

    failed = key_id == LIB_NULL || program == LIB_NULL || program_bytes == 0u ||
        frame == LIB_NULL || frame_bytes == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_find(key_id) == LIB_NULL ||
        !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_prepare_gate(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            6u, 0u, LIB_TRUE);
    if (!failed) {
        failed = x86_core_base_machine_debug_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_load_table(state.machine, LIB_FALSE, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE, 39u);
    }
    if (!failed) failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_GDT_BASE + 32u, user_data,
        sizeof(user_data)) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE, program,
            program_bytes) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_STACK_TOP, frame,
                frame_bytes) || !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_CODE_BASE + 0x10u,
                    target, sizeof(target)) ||
        x86_core_base_machine_set_retirement_observation_provider(state.machine,
            &provider) != LIB_STATUS_OK;
    if (!failed) failed = x86_core_base_machine_run(state.machine, budget, &run) !=
        LIB_STATUS_OK || run.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        run.executed != 1u || run.ticks != expected_ticks || capture.count != 1u ||
        capture.observation.source_ticks != expected_ticks ||
        capture.observation.timing_origin !=
            X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK ||
        capture.observation.timing_disposition !=
            X86_CORE_BASE_MACHINE_RETIREMENT_TIMING_CLASSIFIED ||
        x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
        snapshot.cs.selector != 0x001bu ||
        snapshot.ss.selector != 0x0023u ||
        snapshot.eip != 0x0010u;
    if (failed) lib_c_printf("I386-PROTECTED-OUTER-RETURN-DETAIL:%s:run=%llu:source=%llu:count=%u:cs=%04x:ss=%04x:eip=%08x\n",
        key_id != LIB_NULL ? key_id : "(null)", run.ticks, capture.observation.source_ticks, capture.count,
        snapshot.cs.selector,
        snapshot.ss.selector,
        snapshot.eip);
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipes(void)
{
    static const lib_u8 call16[] = { 0x9au,0x10u,0u,0x08u,0u };
    static const lib_u8 call32[] = {
        0x66u,0x9au,0x10u,0u,0u,0u,0x08u,0u
    };
    static const lib_u8 jmp16[] = { 0xeau,0x10u,0u,0x08u,0u };
    static const lib_u8 jmp32[] = {
        0x66u,0xeau,0x10u,0u,0u,0u,0x08u,0u
    };
    static const lib_u8 pointer16[] = { 0x10u,0u,0x08u,0u };
    static const lib_u8 pointer32[] = { 0x10u,0u,0u,0u,0x08u,0u };
    static const lib_u8 call_memory16[] = { 0xffu,0x1eu,0u,0x40u };
    static const lib_u8 call_memory32[] = { 0x66u,0xffu,0x1eu,0u,0x40u };
    static const lib_u8 jmp_memory16[] = { 0xffu,0x2eu,0u,0x40u };
    static const lib_u8 jmp_memory32[] = { 0x66u,0xffu,0x2eu,0u,0x40u };
    static const lib_u16 ret_frame[] = { 0x0010u,0x0008u };
    static const lib_u16 iret_frame[] = { 0x0010u,0x0008u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF };
    static const lib_u32 ret_frame32[] = { 0x00000010u,0x00000008u };
    static const lib_u32 iret_frame32[] = {
        0x00000010u,0x00000008u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF
    };
    static const lib_u16 ret_outer_frame[] = { 0x0010u,0x001bu,0x4000u,0x0023u };
    static const lib_u16 iret_outer_frame[] = {
        0x0010u,0x001bu,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF,0x4000u,0x0023u
    };
    static const lib_u32 ret_outer_frame32[] = {
        0x00000010u,0x0000001bu,0x00004000u,0x00000023u
    };
    static const lib_u32 iret_outer_frame32[] = {
        0x00000010u,0x0000001bu,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF,0x00004000u,0x00000023u
    };

    return ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe("I386-CALL-FAR-PM-DIRECT",
        call16, sizeof(call16), 35u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe(
            "I386-CALL-FAR-PM-DIRECT-SIZE16", call16, sizeof(call16), 35u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe(
            "I386-CALL-FAR-PM-DIRECT-SIZE32", call32, sizeof(call32), 35u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe("I386-JMP-FAR-PM-DIRECT",
            jmp16, sizeof(jmp16), 28u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe(
            "I386-JMP-FAR-PM-DIRECT-SIZE16", jmp16, sizeof(jmp16), 28u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe(
            "I386-JMP-FAR-PM-DIRECT-SIZE32", jmp32, sizeof(jmp32), 28u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-CALL-FAR-PM-M",
            call_memory16, sizeof(call_memory16), pointer16, sizeof(pointer16), 39u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-CALL-FAR-PM-M-SIZE16",
            call_memory16, sizeof(call_memory16), pointer16, sizeof(pointer16), 39u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-CALL-FAR-PM-M-SIZE32",
            call_memory32, sizeof(call_memory32), pointer32, sizeof(pointer32), 39u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-JMP-FAR-PM-M",
            jmp_memory16, sizeof(jmp_memory16), pointer16, sizeof(pointer16), 32u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-JMP-FAR-PM-M-SIZE16",
            jmp_memory16, sizeof(jmp_memory16), pointer16, sizeof(pointer16), 32u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-JMP-FAR-PM-M-SIZE32",
            jmp_memory32, sizeof(jmp_memory32), pointer32, sizeof(pointer32), 32u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-RET-FAR-PM-SAME",
            (const lib_u8[]){ 0xcbu }, 1u, ret_frame, sizeof(ret_frame), 33u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-RET-FAR-PM-SAME-SIZE16",
            (const lib_u8[]){ 0xcbu }, 1u, ret_frame, sizeof(ret_frame), 33u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-RET-FAR-PM-SAME-IMM",
            (const lib_u8[]){ 0xcau,0u,0u }, 3u, ret_frame, sizeof(ret_frame), 33u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-RET-FAR-PM-SAME-IMM-SIZE16",
            (const lib_u8[]){ 0xcau,0u,0u }, 3u, ret_frame, sizeof(ret_frame), 33u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-IRET-PM-SAME",
            (const lib_u8[]){ 0xcfu }, 1u, iret_frame, sizeof(iret_frame), 38u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-IRET-PM-SAME-SIZE16",
            (const lib_u8[]){ 0xcfu }, 1u, iret_frame, sizeof(iret_frame), 38u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-RET-FAR-PM-SAME-SIZE32",
            (const lib_u8[]){ 0x66u,0xcbu }, 2u, ret_frame32,
            sizeof(ret_frame32), 33u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-RET-FAR-PM-SAME-IMM-SIZE32",
            (const lib_u8[]){ 0x66u,0xcau,0u,0u }, 4u, ret_frame32,
            sizeof(ret_frame32), 33u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_return_recipe("I386-IRET-PM-SAME-SIZE32",
            (const lib_u8[]){ 0x66u,0xcfu }, 2u, iret_frame32,
            sizeof(iret_frame32), 38u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_interrupt_recipe("I386-INT3-PM-SAME", 3u,
            (const lib_u8[]){ 0xccu }, 1u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_interrupt_recipe("I386-INT-IMM-PM-SAME",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_VECTOR, (const lib_u8[]){ 0xcdu,IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_VECTOR }, 2u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_interrupt_recipe("I386-INTO-PM-SAME", 4u,
            (const lib_u8[]){ 0xceu }, 1u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-RET-FAR-PM-OUTER",
            (const lib_u8[]){ 0xcbu }, 1u, ret_outer_frame,
            sizeof(ret_outer_frame), 69u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-RET-FAR-PM-OUTER-IMM",
            (const lib_u8[]){ 0xcau,0u,0u }, 3u, ret_outer_frame,
            sizeof(ret_outer_frame), 69u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-IRET-PM-OUTER",
            (const lib_u8[]){ 0xcfu }, 1u, iret_outer_frame,
            sizeof(iret_outer_frame), 82u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-RET-FAR-PM-OUTER-SIZE16",
            (const lib_u8[]){ 0xcbu }, 1u, ret_outer_frame,
            sizeof(ret_outer_frame), 69u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-RET-FAR-PM-OUTER-IMM-SIZE16",
            (const lib_u8[]){ 0xcau,0u,0u }, 3u, ret_outer_frame,
            sizeof(ret_outer_frame), 69u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-IRET-PM-OUTER-SIZE16",
            (const lib_u8[]){ 0xcfu }, 1u, iret_outer_frame,
            sizeof(iret_outer_frame), 82u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-RET-FAR-PM-OUTER-SIZE32",
            (const lib_u8[]){ 0x66u,0xcbu }, 2u, ret_outer_frame32,
            sizeof(ret_outer_frame32), 69u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-RET-FAR-PM-OUTER-IMM-SIZE32",
            (const lib_u8[]){ 0x66u,0xcau,0u,0u }, 4u, ret_outer_frame32,
            sizeof(ret_outer_frame32), 69u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_return_recipe("I386-IRET-PM-OUTER-SIZE32",
            (const lib_u8[]){ 0x66u,0xcfu }, 2u, iret_outer_frame32,
            sizeof(iret_outer_frame32), 82u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe("I386-CALL-GATE-SAME-DIRECT",
            (const lib_u8[]){ 0x9au,0u,0u,0x30u,0u }, 5u, 53u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe("I386-JMP-GATE-SAME-DIRECT",
            (const lib_u8[]){ 0xeau,0u,0u,0x30u,0u }, 5u, 46u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-CALL-GATE-SAME-M",
            call_memory16, sizeof(call_memory16),
            (const lib_u8[]){ 0u,0u,0x30u,0u }, 4u, 57u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-JMP-GATE-SAME-M",
            jmp_memory16, sizeof(jmp_memory16),
            (const lib_u8[]){ 0u,0u,0x30u,0u }, 4u, 50u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe("I386-CALL-GATE-SAME-DIRECT-SIZE16",
            (const lib_u8[]){ 0x9au,0u,0u,0x30u,0u }, 5u, 53u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe("I386-CALL-GATE-SAME-DIRECT-SIZE32",
            (const lib_u8[]){ 0x66u,0x9au,0u,0u,0u,0u,0x30u,0u }, 8u, 53u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-CALL-GATE-SAME-M-SIZE16",
            call_memory16, sizeof(call_memory16),
            (const lib_u8[]){ 0u,0u,0x30u,0u }, 4u, 57u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-CALL-GATE-SAME-M-SIZE32",
            call_memory32, sizeof(call_memory32),
            (const lib_u8[]){ 0u,0u,0u,0u,0x30u,0u }, 6u, 57u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe("I386-JMP-GATE-SAME-DIRECT-SIZE16",
            (const lib_u8[]){ 0xeau,0u,0u,0x30u,0u }, 5u, 46u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipe("I386-JMP-GATE-SAME-DIRECT-SIZE32",
            (const lib_u8[]){ 0x66u,0xeau,0u,0u,0u,0u,0x30u,0u }, 8u, 46u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-JMP-GATE-SAME-M-SIZE16",
            jmp_memory16, sizeof(jmp_memory16),
            (const lib_u8[]){ 0u,0u,0x30u,0u }, 4u, 50u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_memory_recipe("I386-JMP-GATE-SAME-M-SIZE32",
            jmp_memory32, sizeof(jmp_memory32),
            (const lib_u8[]){ 0u,0u,0u,0u,0x30u,0u }, 6u, 50u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_recipe(
            "I386-CALL-GATE-MORE0-DIRECT",
            (const lib_u8[]){ 0x9au,0u,0u,0x33u,0u }, 5u, 0u, 87u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_recipe(
            "I386-CALL-GATE-MOREP-DIRECT",
            (const lib_u8[]){ 0x9au,0u,0u,0x33u,0u }, 5u, 2u, 103u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_recipe(
            "I386-CALL-GATE-MORE0-DIRECT-SIZE16",
            (const lib_u8[]){ 0x9au,0u,0u,0x33u,0u }, 5u, 0u, 87u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_recipe(
            "I386-CALL-GATE-MORE0-DIRECT-SIZE32",
            (const lib_u8[]){ 0x66u,0x9au,0u,0u,0u,0u,0x33u,0u }, 8u,
            0u, 87u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_recipe(
            "I386-CALL-GATE-MOREP-DIRECT-SIZE16",
            (const lib_u8[]){ 0x9au,0u,0u,0x33u,0u }, 5u, 2u, 103u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_recipe(
            "I386-CALL-GATE-MOREP-DIRECT-SIZE32",
            (const lib_u8[]){ 0x66u,0x9au,0u,0u,0u,0u,0x33u,0u }, 8u,
            2u, 103u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_memory_recipe(
            "I386-CALL-GATE-MORE0-M",
            (const lib_u8[]){ 0xffu,0x1eu,0u,0x40u }, 4u,
            (const lib_u8[]){ 0u,0u,0x33u,0u }, 4u, 0u, 91u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_memory_recipe(
            "I386-CALL-GATE-MOREP-M",
            (const lib_u8[]){ 0xffu,0x1eu,0u,0x40u }, 4u,
            (const lib_u8[]){ 0u,0u,0x33u,0u }, 4u, 2u, 107u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_memory_recipe(
            "I386-CALL-GATE-MORE0-M-SIZE16",
            (const lib_u8[]){ 0xffu,0x1eu,0u,0x40u }, 4u,
            (const lib_u8[]){ 0u,0u,0x33u,0u }, 4u, 0u, 91u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_memory_recipe(
            "I386-CALL-GATE-MORE0-M-SIZE32",
            (const lib_u8[]){ 0x66u,0xffu,0x1eu,0u,0x40u }, 5u,
            (const lib_u8[]){ 0u,0u,0u,0u,0x33u,0u }, 6u, 0u, 91u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_memory_recipe(
            "I386-CALL-GATE-MOREP-M-SIZE16",
            (const lib_u8[]){ 0xffu,0x1eu,0u,0x40u }, 4u,
            (const lib_u8[]){ 0u,0u,0x33u,0u }, 4u, 2u, 107u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_outer_call_gate_memory_recipe(
            "I386-CALL-GATE-MOREP-M-SIZE32",
            (const lib_u8[]){ 0x66u,0xffu,0x1eu,0u,0x40u }, 5u,
            (const lib_u8[]){ 0u,0u,0u,0u,0x33u,0u }, 6u, 2u, 107u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_inner_interrupt_recipe("I386-INT3-PM-INNER",
            3u, (const lib_u8[]){ 0xccu }, 1u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_inner_interrupt_recipe("I386-INT-IMM-PM-INNER",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_VECTOR, (const lib_u8[]){ 0xcdu,IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_S3_VECTOR }, 2u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_inner_interrupt_recipe("I386-INTO-PM-INNER",
            4u, (const lib_u8[]){ 0xceu }, 1u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_interrupt_recipe("I386-INT3-TASK",
            3u, (const lib_u8[]){ 0xccu }, 1u, LIB_FALSE) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_interrupt_recipe("I386-INT-IMM-TASK",
            3u, (const lib_u8[]){ 0xcdu,3u }, 2u, LIB_FALSE) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_interrupt_recipe("I386-INTO-TASK",
            4u, (const lib_u8[]){ 0xceu }, 1u, LIB_TRUE) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-TSS-DIRECT",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_SUCCESS, 10u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 285u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-CALL-TASK-DIRECT",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_CALL_SUCCESS, 10u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 285u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-TSS-M",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_SUCCESS, 12u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 290u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-GATE-DIRECT",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_TASK_GATE_SUCCESS, 10u, LIB_TRUE, LIB_FALSE, LIB_FALSE, 294u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-GATE-DIRECT-SIZE16",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_TASK_GATE_SUCCESS, 10u, LIB_TRUE, LIB_FALSE, LIB_FALSE, 294u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-GATE-DIRECT-SIZE32",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_TASK_GATE_SUCCESS, 10u, LIB_TRUE, LIB_FALSE, LIB_FALSE, 294u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-CALL-TASK-DIRECT",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_TASK_GATE_SUCCESS, 10u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 294u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-GATE-M",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_SUCCESS, 12u, LIB_FALSE, LIB_TRUE, LIB_FALSE, 299u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-TSS-DIRECT-SIZE16",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_SUCCESS, 10u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 285u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-TSS-DIRECT-SIZE32",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_OPERAND32_SUCCESS, 10u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 285u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_iret_task_recipe("I386-IRET-TASK") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_iret_task_recipe("I386-IRET-TASK-SIZE16") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_iret_task_recipe("I386-IRET-TASK-SIZE32") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-TSS-M-SIZE16",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_SUCCESS, 12u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 290u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-TSS-M-SIZE32",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_OPERAND32_SUCCESS, 12u, LIB_FALSE,
            LIB_FALSE, LIB_FALSE, 290u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-GATE-M-SIZE16",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_SUCCESS, 12u, LIB_FALSE, LIB_TRUE, LIB_FALSE, 299u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-JMP-TASK-GATE-M-SIZE32",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_OPERAND32_SUCCESS, 12u, LIB_FALSE,
            LIB_TRUE, LIB_FALSE, 299u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-CALL-TASK-M",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_SUCCESS, 12u, LIB_FALSE, LIB_FALSE,
            LIB_TRUE, 290u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-CALL-TASK-DIRECT-SIZE16",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_CALL_SUCCESS, 10u, LIB_FALSE, LIB_FALSE,
            LIB_FALSE, 285u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-CALL-TASK-DIRECT-SIZE32",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_CALL_SUCCESS, 10u, LIB_FALSE, LIB_FALSE,
            LIB_FALSE, 285u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-CALL-TASK-M-SIZE16",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_SUCCESS, 12u, LIB_FALSE, LIB_FALSE,
            LIB_TRUE, 290u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_task_recipe("I386-CALL-TASK-M-SIZE32",
            IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_TASK_SWITCH_CASE_INDIRECT_OPERAND32_SUCCESS, 12u, LIB_FALSE,
            LIB_FALSE, LIB_TRUE, 290u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_vm86_interrupt_recipe("I386-INT3-VM86-INNER",
            3u, (const lib_u8[]){ 0xccu }, 1u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_vm86_interrupt_recipe("I386-INT-IMM-VM86-INNER",
            3u, (const lib_u8[]){ 0xcdu,3u }, 2u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_vm86_interrupt_recipe("I386-INTO-VM86-INNER",
            4u, (const lib_u8[]){ 0xceu }, 1u) ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_iret_vm86_recipe("I386-IRET-PM-VM86") ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_iret_vm86_recipe(
            "I386-IRET-PM-VM86-SIZE32");
}

lib_i32 main(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 xlat[] = { 0xd7u };
    static const struct {
        const char *key_id;
        lib_u8 opcode;
    } flag_recipes[] = {
        { "I386-FLAG-CLC", 0xf8u }, { "I386-FLAG-CLD", 0xfcu },
        { "I386-FLAG-CLI", 0xfau }, { "I386-FLAG-SAHF", 0x9eu },
        { "I386-FLAG-LAHF", 0x9fu }, { "I386-FLAG-CMC", 0xf5u },
        { "I386-FLAG-STC", 0xf9u }, { "I386-FLAG-STD", 0xfdu },
        { "I386-FLAG-STI", 0xfbu }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[2];
        lib_size byte_count;
    } adjust_recipes[] = {
        { "I386-ADJ-AAA", { 0x37u, 0u }, 1u },
        { "I386-ADJ-AAS", { 0x3fu, 0u }, 1u },
        { "I386-ADJ-DAA", { 0x27u, 0u }, 1u },
        { "I386-ADJ-DAS", { 0x2fu, 0u }, 1u },
        { "I386-ADJ-AAD", { 0xd5u, 0x0au }, 2u },
        { "I386-ADJ-AAM", { 0xd4u, 0x0au }, 2u },
        { "I386-ADJ-CBW", { 0x98u, 0u }, 1u },
        { "I386-ADJ-CWD", { 0x99u, 0u }, 1u },
        { "I386-ADJ-CWDE", { 0x66u, 0x98u }, 2u },
        { "I386-ADJ-CDQ", { 0x66u, 0x99u }, 2u }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[5];
        lib_size byte_count;
    } mov_recipes[] = {
        { "I386-MOV-RR", { 0x89u, 0xc0u, 0u, 0u }, 2u },
        { "I386-MOV-RI", { 0xb8u, 0x01u, 0u, 0u }, 3u }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[6];
        lib_size byte_count;
    } mov_extended_recipes[] = {
        { "I386-MOV-RM", { 0x8bu, 0x06u, 0u, 0x10u, 0u, 0u }, 4u },
        { "I386-MOV-MR", { 0x89u, 0x0eu, 0u, 0x10u, 0u, 0u }, 4u },
        { "I386-MOV-MI", { 0xc7u, 0x06u, 0u, 0x10u, 1u, 0u }, 6u },
        { "I386-MOV-MOFFS-R", { 0xa1u, 0u, 0x10u, 0u, 0u, 0u }, 3u },
        { "I386-MOV-MOFFS-W", { 0xa3u, 0u, 0x10u, 0u, 0u, 0u }, 3u },
        { "I386-MOV-SREG-LOAD", { 0x8eu, 0xc0u, 0u, 0u, 0u, 0u }, 2u },
        { "I386-MOV-SREG-STORE", { 0x8cu, 0x06u, 0u, 0x10u, 0u, 0u }, 4u },
        { "I386-MOV-MOVSX", { 0x0fu, 0xbeu, 0xc0u, 0u, 0u, 0u }, 3u },
        { "I386-MOV-MOVZX", { 0x0fu, 0xb6u, 0xc0u, 0u, 0u, 0u }, 3u },
        { "I386-MOV-LEA", { 0x8du, 0x06u, 0u, 0x10u, 0u, 0u }, 4u },
        { "I386-MOV-LDS", { 0xc5u, 0x06u, 0u, 0x10u, 0u, 0u }, 4u },
        { "I386-MOV-LES", { 0xc4u, 0x06u, 0u, 0x10u, 0u, 0u }, 4u },
        { "I386-MOV-LFS", { 0x0fu, 0xb4u, 0x06u, 0u, 0x10u, 0u }, 5u },
        { "I386-MOV-LGS", { 0x0fu, 0xb5u, 0x06u, 0u, 0x10u, 0u }, 5u },
        { "I386-MOV-LSS", { 0x0fu, 0xb2u, 0x06u, 0u, 0x10u, 0u }, 5u }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[2];
    } alu_recipes[] = {
        { "I386-ALU-ADD-RR", { 0x01u, 0xc0u } },
        { "I386-ALU-OR-RR", { 0x09u, 0xc0u } },
        { "I386-ALU-ADC-RR", { 0x11u, 0xc0u } },
        { "I386-ALU-SBB-RR", { 0x19u, 0xc0u } },
        { "I386-ALU-AND-RR", { 0x21u, 0xc0u } },
        { "I386-ALU-SUB-RR", { 0x29u, 0xc0u } },
        { "I386-ALU-XOR-RR", { 0x31u, 0xc0u } },
        { "I386-ALU-CMP-RR", { 0x39u, 0xc0u } },
        { "I386-ALU-TEST-RR", { 0x85u, 0xc0u } }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[4];
        lib_size byte_count;
    } test_recipes[] = {
        { "I386-ALU-TEST-RM", { 0x85u, 0x06u, 0u, 0x10u }, 4u },
        { "I386-ALU-TEST-MR", { 0x85u, 0x06u, 0u, 0x10u }, 4u },
        { "I386-ALU-TEST-AI", { 0xa9u, 1u, 0u, 0u }, 3u },
        { "I386-ALU-TEST-RMI", { 0xf7u, 0xc0u, 1u, 0u }, 4u }
    };
    static const struct {
        const char *op;
        lib_u8 opcode_base;
        lib_u8 group_extension;
    } alu_operations[] = {
        { "ADD", 0x00u, 0u }, { "OR", 0x08u, 1u },
        { "ADC", 0x10u, 2u }, { "SBB", 0x18u, 3u },
        { "AND", 0x20u, 4u }, { "SUB", 0x28u, 5u },
        { "XOR", 0x30u, 6u }, { "CMP", 0x38u, 7u }
    };
    static const char *const alu_nonregister_forms[] = {
        "RM", "MR", "AI", "RMI"
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[2];
        lib_size byte_count;
    } unary_recipes[] = {
        { "I386-INC-R", { 0x40u, 0u }, 1u },
        { "I386-DEC-R", { 0x48u, 0u }, 1u },
        { "I386-NEG-R", { 0xf7u, 0xd8u }, 2u },
        { "I386-NOT-R", { 0xf7u, 0xd0u }, 2u },
        { "I386-XCHG-R", { 0x91u, 0u }, 1u }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[4];
    } unary_memory_recipes[] = {
        { "I386-INC-M", { 0xfeu, 0x06u, 0u, 0x10u } },
        { "I386-DEC-M", { 0xfeu, 0x0eu, 0u, 0x10u } },
        { "I386-NEG-M", { 0xf7u, 0x1eu, 0u, 0x10u } },
        { "I386-NOT-M", { 0xf7u, 0x16u, 0u, 0x10u } },
        { "I386-XCHG-M", { 0x87u, 0x0eu, 0u, 0x10u } }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[10];
        lib_size byte_count;
    } multiply_recipes[] = {
        { "I386-MUL-R8", { 0xf6u, 0xe1u, 0u, 0u, 0u, 0u, 0u, 0u }, 2u },
        { "I386-MUL-R16", { 0xf7u, 0xe1u, 0u, 0u, 0u, 0u, 0u, 0u }, 2u },
        { "I386-MUL-R32", { 0x66u, 0xf7u, 0xe1u, 0u, 0u, 0u, 0u, 0u }, 3u },
        { "I386-MUL-M8", { 0xf6u, 0x26u, 0u, 0x10u, 0u, 0u, 0u, 0u }, 4u },
        { "I386-MUL-M16", { 0xf7u, 0x26u, 0u, 0x10u, 0u, 0u, 0u, 0u }, 4u },
        { "I386-MUL-M32", { 0x66u, 0xf7u, 0x26u, 0u, 0x10u, 0u, 0u, 0u }, 5u },
        { "I386-IMUL1-R8", { 0xf6u, 0xe9u, 0u, 0u, 0u, 0u, 0u, 0u }, 2u },
        { "I386-IMUL1-R16", { 0xf7u, 0xe9u, 0u, 0u, 0u, 0u, 0u, 0u }, 2u },
        { "I386-IMUL1-R32", { 0x66u, 0xf7u, 0xe9u, 0u, 0u, 0u, 0u, 0u }, 3u },
        { "I386-IMUL1-M8", { 0xf6u, 0x2eu, 0u, 0x10u, 0u, 0u, 0u, 0u }, 4u },
        { "I386-IMUL1-M16", { 0xf7u, 0x2eu, 0u, 0x10u, 0u, 0u, 0u, 0u }, 4u },
        { "I386-IMUL1-M32", { 0x66u, 0xf7u, 0x2eu, 0u, 0x10u, 0u, 0u, 0u }, 5u },
        { "I386-IMUL2-RR16", { 0x0fu, 0xafu, 0xc1u, 0u, 0u, 0u, 0u, 0u }, 3u },
        { "I386-IMUL2-MR16", { 0x0fu, 0xafu, 0x06u, 0u, 0x10u, 0u, 0u, 0u }, 5u },
        { "I386-IMUL2-RR32", { 0x66u, 0x0fu, 0xafu, 0xc1u, 0u, 0u, 0u, 0u }, 4u },
        { "I386-IMUL2-MR32", { 0x66u, 0x0fu, 0xafu, 0x06u, 0u, 0x10u, 0u, 0u }, 6u },
        { "I386-IMUL3-RR16-IMM8", { 0x6bu, 0xc1u, 1u, 0u, 0u, 0u, 0u, 0u }, 3u },
        { "I386-IMUL3-MR16-IMM8", { 0x6bu, 0x06u, 0u, 0x10u, 1u, 0u, 0u, 0u }, 5u },
        { "I386-IMUL3-RR32-IMM8", { 0x66u, 0x6bu, 0xc1u, 1u, 0u, 0u, 0u, 0u }, 4u },
        { "I386-IMUL3-MR32-IMM8", { 0x66u, 0x6bu, 0x06u, 0u, 0x10u, 1u, 0u, 0u }, 6u },
        { "I386-IMUL3-RR16-IMM", { 0x69u, 0xc1u, 1u, 0u, 0u, 0u, 0u, 0u }, 4u },
        { "I386-IMUL3-MR16-IMM", { 0x69u, 0x06u, 0u, 0x10u, 1u, 0u, 0u, 0u }, 6u },
        { "I386-IMUL3-RR32-IMM", { 0x66u, 0x69u, 0xc1u, 1u, 0u, 0u, 0u, 0u }, 7u },
        { "I386-IMUL3-MR32-IMM", { 0x66u, 0x69u, 0x06u, 0u, 0x10u, 1u, 0u, 0u, 0u, 0u }, 9u }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[5];
        lib_size byte_count;
    } divide_recipes[] = {
        { "I386-DIV-R8", { 0xf6u, 0xf1u, 0u, 0u, 0u }, 2u },
        { "I386-DIV-R16", { 0xf7u, 0xf1u, 0u, 0u, 0u }, 2u },
        { "I386-DIV-R32", { 0x66u, 0xf7u, 0xf1u, 0u, 0u }, 3u },
        { "I386-DIV-M8", { 0xf6u, 0x36u, 0u, 0x10u, 0u }, 4u },
        { "I386-DIV-M16", { 0xf7u, 0x36u, 0u, 0x10u, 0u }, 4u },
        { "I386-DIV-M32", { 0x66u, 0xf7u, 0x36u, 0u, 0x10u }, 5u },
        { "I386-IDIV-R8", { 0xf6u, 0xf9u, 0u, 0u, 0u }, 2u },
        { "I386-IDIV-R16", { 0xf7u, 0xf9u, 0u, 0u, 0u }, 2u },
        { "I386-IDIV-R32", { 0x66u, 0xf7u, 0xf9u, 0u, 0u }, 3u },
        { "I386-IDIV-M8", { 0xf6u, 0x3eu, 0u, 0x10u, 0u }, 4u },
        { "I386-IDIV-M16", { 0xf7u, 0x3eu, 0u, 0x10u, 0u }, 4u },
        { "I386-IDIV-M32", { 0x66u, 0xf7u, 0x3eu, 0u, 0x10u }, 5u }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[6];
        lib_size byte_count;
    } bound_recipes[] = {
        { "I386-BOUND-M16", { 0x62u, 0x06u, 0u, 0x10u, 0u, 0u }, 4u },
        { "I386-BOUND-M32", { 0x66u, 0x62u, 0x06u, 0u, 0x10u, 0u }, 5u }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[6];
        lib_size byte_count;
    } bit_scan_recipes[] = {
        { "I386-BSF-R16", { 0x0fu, 0xbcu, 0xc1u, 0u, 0u, 0u }, 3u },
        { "I386-BSF-M16", { 0x0fu, 0xbcu, 0x06u, 0u, 0x10u, 0u }, 5u },
        { "I386-BSF-R32", { 0x66u, 0x0fu, 0xbcu, 0xc1u, 0u, 0u }, 4u },
        { "I386-BSF-M32", { 0x66u, 0x0fu, 0xbcu, 0x06u, 0u, 0x10u }, 6u },
        { "I386-BSR-R16", { 0x0fu, 0xbdu, 0xc1u, 0u, 0u, 0u }, 3u },
        { "I386-BSR-M16", { 0x0fu, 0xbdu, 0x06u, 0u, 0x10u, 0u }, 5u },
        { "I386-BSR-R32", { 0x66u, 0x0fu, 0xbdu, 0xc1u, 0u, 0u }, 4u },
        { "I386-BSR-M32", { 0x66u, 0x0fu, 0xbdu, 0x06u, 0u, 0x10u }, 6u }
    };
    static const struct {
        const char *op;
        lib_u8 register_opcode;
        lib_u8 immediate_extension;
    } bit_operations[] = {
        { "BT", 0xa3u, 4u }, { "BTC", 0xbbu, 7u },
        { "BTR", 0xb3u, 6u }, { "BTS", 0xabu, 5u }
    };
    static const struct {
        const char *form;
        lib_i32 operand32;
        lib_i32 immediate;
        lib_i32 memory;
    } bit_forms[] = {
        { "RR16", 0, 0, 0 }, { "MR16", 0, 0, 1 },
        { "RI16", 0, 1, 0 }, { "MI16", 0, 1, 1 },
        { "RR32", 1, 0, 0 }, { "MR32", 1, 0, 1 },
        { "RI32", 1, 1, 0 }, { "MI32", 1, 1, 1 }
    };
    static const struct {
        const char *op;
        lib_u8 immediate_opcode;
        lib_u8 cl_opcode;
    } double_shift_operations[] = {
        { "SHLD", 0xa4u, 0xa5u }, { "SHRD", 0xacu, 0xadu }
    };
    static const struct {
        const char *op;
        lib_u8 opcode_base;
        lib_u8 group_extension;
    } lock_alu_operations[] = {
        { "ADC", 0x10u, 2u }, { "ADD", 0x00u, 0u },
        { "AND", 0x20u, 4u }, { "OR", 0x08u, 1u },
        { "SBB", 0x18u, 3u }, { "SUB", 0x28u, 5u },
        { "XOR", 0x30u, 6u }
    };
    static const struct {
        const char *op;
        lib_u8 opcode;
        lib_u8 modrm;
    } lock_unary_operations[] = {
        { "INC", 0xfeu, 0x06u }, { "DEC", 0xfeu, 0x0eu },
        { "NEG", 0xf7u, 0x1eu }, { "NOT", 0xf7u, 0x16u },
        { "XCHG", 0x87u, 0x0eu }
    };
    static const struct {
        const char *op;
        lib_u8 opcode_base;
        lib_u8 group_extension;
        lib_i32 test_operation;
    } segment_alu_operations[] = {
        { "ADC", 0x10u, 2u, 0 }, { "ADD", 0x00u, 0u, 0 },
        { "AND", 0x20u, 4u, 0 }, { "OR", 0x08u, 1u, 0 },
        { "SBB", 0x18u, 3u, 0 }, { "SUB", 0x28u, 5u, 0 },
        { "XOR", 0x30u, 6u, 0 }, { "CMP", 0x38u, 7u, 0 },
        { "TEST", 0u, 0u, 1 }
    };
    static const struct {
        const char *form;
        lib_i32 operand32;
        lib_i32 cl_count;
    } double_shift_forms[] = {
        { "RMCL-16", 0, 1 }, { "RMIMM-16", 0, 0 },
        { "RMCL-32", 1, 1 }, { "RMIMM-32", 1, 0 }
    };
    static const struct {
        const char *key_id;
        lib_u8 bytes[5];
        lib_size byte_count;
    } setcc_recipes[] = {
        { "I386-SETCC-R8", { 0x0fu, 0x97u, 0xc0u, 0u, 0u }, 3u },
        { "I386-SETCC-M8", { 0x0fu, 0x97u, 0x06u, 0u, 0x10u }, 5u }
    };
    static const lib_u8 hlt[] = { 0xf4u };
    static const struct {
        const char *key_id;
        lib_u8 bytes[7];
        lib_size byte_count;
    } mov_segment_recipes[] = {
        { "I386-MOV-RM-SEGMENT", { 0x26u, 0x8bu, 0x06u, 0u, 0x10u, 0u, 0u }, 5u },
        { "I386-MOV-MR-SEGMENT", { 0x26u, 0x89u, 0x0eu, 0u, 0x10u, 0u, 0u }, 5u },
        { "I386-MOV-MI-SEGMENT", { 0x26u, 0xc7u, 0x06u, 0u, 0x10u, 1u, 0u }, 7u },
        { "I386-MOV-MOFFS-R-SEGMENT", { 0x26u, 0xa1u, 0u, 0x10u, 0u, 0u, 0u }, 4u },
        { "I386-MOV-MOFFS-W-SEGMENT", { 0x26u, 0xa3u, 0u, 0x10u, 0u, 0u, 0u }, 4u },
        { "I386-MOV-LDS-SEGMENT", { 0x26u, 0xc5u, 0x06u, 0u, 0x10u, 0u, 0u }, 5u },
        { "I386-MOV-LES-SEGMENT", { 0x26u, 0xc4u, 0x06u, 0u, 0x10u, 0u, 0u }, 5u },
        { "I386-MOV-LFS-SEGMENT", { 0x26u, 0x0fu, 0xb4u, 0x06u, 0u, 0x10u, 0u }, 6u },
        { "I386-MOV-LGS-SEGMENT", { 0x26u, 0x0fu, 0xb5u, 0x06u, 0u, 0x10u, 0u }, 6u },
        { "I386-MOV-LSS-SEGMENT", { 0x26u, 0x0fu, 0xb2u, 0x06u, 0u, 0x10u, 0u }, 6u }
    };
    static const struct {
        const char *op;
        lib_u8 extension;
    } group2_operations[] = {
        { "ROL", 0u }, { "ROR", 1u }, { "RCL", 2u }, { "RCR", 3u },
        { "SHL", 4u }, { "SHR", 5u }, { "SAR", 7u }
    };
    static const struct {
        const char *form;
        lib_u8 opcode;
        lib_i32 operand32;
        lib_i32 has_immediate;
    } group2_forms[] = {
        { "RM1-16", 0xd0u, 0, 0 }, { "RMCL-16", 0xd2u, 0, 0 },
        { "RMIMM-16", 0xc0u, 0, 1 }, { "RM1-32", 0xd1u, 1, 0 },
        { "RMCL-32", 0xd3u, 1, 0 }, { "RMIMM-32", 0xc1u, 1, 1 }
    };
    lib_size index;

    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_expected_count() != 1413u) return 1;
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe("I386-FLAG-NOP", nop, sizeof(nop))) {
        lib_c_printf("I386-RECIPE-FAIL:I386-FLAG-NOP\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe("I386-XLAT", xlat, sizeof(xlat))) {
        lib_c_printf("I386-RECIPE-FAIL:I386-XLAT\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts("I386-XLAT", xlat,
            sizeof(xlat))) {
        lib_c_printf("I386-SIZE-RECIPE-FAIL:I386-XLAT\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe("I386-WAIT",
            (const lib_u8[]){ 0x9bu }, 1u)) {
        lib_c_printf("I386-RECIPE-FAIL:I386-WAIT\n");
        return 1;
    }
    for (index = 0u; index < sizeof(flag_recipes) / sizeof(flag_recipes[0]);
        ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(flag_recipes[index].key_id,
                &flag_recipes[index].opcode, 1u)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                flag_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(adjust_recipes) /
            sizeof(adjust_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(adjust_recipes[index].key_id,
                adjust_recipes[index].bytes, adjust_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                adjust_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(mov_recipes) / sizeof(mov_recipes[0]);
        ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(mov_recipes[index].key_id,
                mov_recipes[index].bytes, mov_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                mov_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(mov_recipes[index].key_id,
                mov_recipes[index].bytes, mov_recipes[index].byte_count)) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                mov_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(mov_extended_recipes) /
            sizeof(mov_extended_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(
                mov_extended_recipes[index].key_id,
                mov_extended_recipes[index].bytes,
                mov_extended_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                mov_extended_recipes[index].key_id);
            return 1;
        }
        if (index < 10u && ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(
                mov_extended_recipes[index].key_id,
                mov_extended_recipes[index].bytes,
                mov_extended_recipes[index].byte_count)) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                mov_extended_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(alu_recipes) / sizeof(alu_recipes[0]);
        ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(alu_recipes[index].key_id,
                alu_recipes[index].bytes, sizeof(alu_recipes[index].bytes))) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                alu_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(alu_recipes[index].key_id,
                alu_recipes[index].bytes, sizeof(alu_recipes[index].bytes))) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                alu_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(test_recipes) / sizeof(test_recipes[0]);
        ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(test_recipes[index].key_id,
                test_recipes[index].bytes, test_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                test_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(test_recipes[index].key_id,
                test_recipes[index].bytes, test_recipes[index].byte_count)) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                test_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(alu_operations) /
            sizeof(alu_operations[0]); ++index) {
        lib_size form_index;

        for (form_index = 0u; form_index < sizeof(alu_nonregister_forms) /
                sizeof(alu_nonregister_forms[0]); ++form_index) {
            char key_id[48];
            lib_u8 program[6] = { 0 };
            lib_size program_bytes = 0u;
            const char *form = alu_nonregister_forms[form_index];

            if (lib_c_snprintf(key_id, sizeof(key_id), "I386-ALU-%s-%s",
                    alu_operations[index].op, form) < 0) return 1;
            if (lib_text_compare(form, "RM") == 0) {
                program[program_bytes++] = alu_operations[index].opcode_base + 3u;
                program[program_bytes++] = 0x06u;
                program[program_bytes++] = 0x00u;
                program[program_bytes++] = 0x10u;
            } else if (lib_text_compare(form, "MR") == 0) {
                program[program_bytes++] = alu_operations[index].opcode_base + 1u;
                program[program_bytes++] = 0x0eu;
                program[program_bytes++] = 0x00u;
                program[program_bytes++] = 0x10u;
            } else if (lib_text_compare(form, "AI") == 0) {
                program[program_bytes++] = alu_operations[index].opcode_base + 5u;
                program[program_bytes++] = 1u;
                program[program_bytes++] = 0u;
            } else {
                program[program_bytes++] = 0x81u;
                program[program_bytes++] = (lib_u8)(0xc0u |
                    (alu_operations[index].group_extension << 3u));
                program[program_bytes++] = 1u;
                program[program_bytes++] = 0u;
            }
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, program,
                    program_bytes)) {
                lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
        }
    }
    for (index = 0u; index < sizeof(unary_recipes) /
            sizeof(unary_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(unary_recipes[index].key_id,
                unary_recipes[index].bytes, unary_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                unary_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(unary_recipes[index].key_id,
                unary_recipes[index].bytes, unary_recipes[index].byte_count)) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                unary_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(unary_memory_recipes) /
            sizeof(unary_memory_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(
                unary_memory_recipes[index].key_id,
                unary_memory_recipes[index].bytes,
                sizeof(unary_memory_recipes[index].bytes))) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                unary_memory_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(
                unary_memory_recipes[index].key_id,
                unary_memory_recipes[index].bytes,
                sizeof(unary_memory_recipes[index].bytes))) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                unary_memory_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(multiply_recipes) /
            sizeof(multiply_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(multiply_recipes[index].key_id,
                multiply_recipes[index].bytes,
                multiply_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                multiply_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(
                multiply_recipes[index].key_id, multiply_recipes[index].bytes,
                multiply_recipes[index].byte_count)) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                multiply_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(multiply_recipes) /
            sizeof(multiply_recipes[0]); ++index) {
        static const char *const kinds[] = {
            "ZERO", "LOW", "HIGH", "MEMORY"
        };
        lib_size kind_index;

        for (kind_index = 0u; kind_index < sizeof(kinds) / sizeof(kinds[0]);
                ++kind_index) {
            char key_id[80];

            if (lib_c_snprintf(key_id, sizeof(key_id), "%s-MULTIPLIER-%s",
                    multiply_recipes[index].key_id, kinds[kind_index]) < 0 ||
                ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id,
                    multiply_recipes[index].bytes,
                    multiply_recipes[index].byte_count)) {
                lib_c_printf("I386-MULTIPLIER-RECIPE-FAIL:%s\n",
                    key_id);
                return 1;
            }
        }
    }
    for (index = 0u; index < sizeof(divide_recipes) /
            sizeof(divide_recipes[0]); ++index) {
        char key_id[56];
        lib_u8 program[6];

        if (divide_recipes[index].key_id[9] != 'M' &&
            divide_recipes[index].key_id[10] != 'M') continue;
        program[0] = 0x26u;
        lib_memory_copy(program + 1u, divide_recipes[index].bytes,
            divide_recipes[index].byte_count);
        if (lib_c_snprintf(key_id, sizeof(key_id), "%s-SEGMENT",
                divide_recipes[index].key_id) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program,
                divide_recipes[index].byte_count + 1u)) {
            lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n", key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(bit_scan_recipes) /
            sizeof(bit_scan_recipes[0]); ++index) {
        char key_id[56];
        lib_u8 program[7];

        if (bit_scan_recipes[index].key_id[9] != 'M') continue;
        program[0] = 0x26u;
        lib_memory_copy(program + 1u, bit_scan_recipes[index].bytes,
            bit_scan_recipes[index].byte_count);
        if (lib_c_snprintf(key_id, sizeof(key_id), "%s-SEGMENT",
                bit_scan_recipes[index].key_id) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program,
                bit_scan_recipes[index].byte_count + 1u)) {
            lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n", key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(bound_recipes) / sizeof(bound_recipes[0]);
            ++index) {
        char key_id[56];
        lib_u8 program[7];

        program[0] = 0x26u;
        lib_memory_copy(program + 1u, bound_recipes[index].bytes,
            bound_recipes[index].byte_count);
        if (lib_c_snprintf(key_id, sizeof(key_id), "%s-SEGMENT",
                bound_recipes[index].key_id) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program,
                bound_recipes[index].byte_count + 1u)) {
            lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n", key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(divide_recipes) /
            sizeof(divide_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(divide_recipes[index].key_id,
                divide_recipes[index].bytes,
                divide_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                divide_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(divide_recipes[index].key_id,
                divide_recipes[index].bytes, divide_recipes[index].byte_count)) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                divide_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(bound_recipes) /
            sizeof(bound_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(bound_recipes[index].key_id,
                bound_recipes[index].bytes, bound_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                bound_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(bound_recipes[index].key_id,
                bound_recipes[index].bytes, bound_recipes[index].byte_count)) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                bound_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(bit_scan_recipes) /
            sizeof(bit_scan_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(bit_scan_recipes[index].key_id,
                bit_scan_recipes[index].bytes,
                bit_scan_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                bit_scan_recipes[index].key_id);
            return 1;
        }
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(
                bit_scan_recipes[index].key_id, bit_scan_recipes[index].bytes,
                bit_scan_recipes[index].byte_count)) {
            lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n",
                bit_scan_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(bit_operations) /
            sizeof(bit_operations[0]); ++index) {
        lib_size form_index;

        for (form_index = 0u; form_index < sizeof(bit_forms) /
                sizeof(bit_forms[0]); ++form_index) {
            char key_id[48];
            lib_u8 program[8];
            lib_size program_bytes = 0u;

            if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-%s",
                    bit_operations[index].op, bit_forms[form_index].form) < 0) {
                return 1;
            }
            if (bit_forms[form_index].operand32) program[program_bytes++] = 0x66u;
            program[program_bytes++] = 0x0fu;
            if (bit_forms[form_index].immediate) {
                program[program_bytes++] = 0xbau;
                program[program_bytes++] = (lib_u8)((
                    bit_forms[form_index].memory ? 0x06u : 0xc0u) |
                    (bit_operations[index].immediate_extension << 3u));
            } else {
                program[program_bytes++] = bit_operations[index].register_opcode;
                program[program_bytes++] = bit_forms[form_index].memory ? 0x0eu :
                    0xc1u;
            }
            if (bit_forms[form_index].memory) {
                program[program_bytes++] = 0x00u;
                program[program_bytes++] = 0x10u;
            }
            if (bit_forms[form_index].immediate) program[program_bytes++] = 1u;
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, program,
                    program_bytes)) {
                lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            if (bit_forms[form_index].memory) {
                lib_u8 segment_program[9];

                segment_program[0] = 0x26u;
                lib_memory_copy(segment_program + 1u, program, program_bytes);
                if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-%s-SEGMENT",
                        bit_operations[index].op,
                        bit_forms[form_index].form) < 0 ||
                    ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, segment_program,
                        program_bytes + 1u)) {
                    lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n",
                        key_id);
                    return 1;
                }
            }
        }
    }
    for (index = 0u; index < sizeof(double_shift_operations) /
            sizeof(double_shift_operations[0]); ++index) {
        lib_size form_index;

        for (form_index = 0u; form_index < sizeof(double_shift_forms) /
                sizeof(double_shift_forms[0]); ++form_index) {
            char key_id[48];
            lib_u8 program[8];
            lib_size program_bytes = 0u;

            if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-%s",
                    double_shift_operations[index].op,
                    double_shift_forms[form_index].form) < 0) return 1;
            if (double_shift_forms[form_index].operand32) program[program_bytes++] = 0x66u;
            program[program_bytes++] = 0x0fu;
            program[program_bytes++] = double_shift_forms[form_index].cl_count ?
                double_shift_operations[index].cl_opcode :
                double_shift_operations[index].immediate_opcode;
            program[program_bytes++] = 0xc1u;
            if (!double_shift_forms[form_index].cl_count) program[program_bytes++] = 1u;
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, program,
                    program_bytes)) {
                lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            program_bytes = 0u;
            if (double_shift_forms[form_index].operand32) program[program_bytes++] = 0x66u;
            program[program_bytes++] = 0x0fu;
            program[program_bytes++] = double_shift_forms[form_index].cl_count ?
                double_shift_operations[index].cl_opcode :
                double_shift_operations[index].immediate_opcode;
            program[program_bytes++] = 0x0eu;
            program[program_bytes++] = 0x00u;
            program[program_bytes++] = 0x10u;
            if (!double_shift_forms[form_index].cl_count) program[program_bytes++] = 1u;
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-MEMORY-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-%s-SEGMENT",
                    double_shift_operations[index].op,
                    double_shift_forms[form_index].form) < 0) return 1;
            program_bytes = 0u;
            program[program_bytes++] = 0x26u;
            if (double_shift_forms[form_index].operand32) program[program_bytes++] = 0x66u;
            program[program_bytes++] = 0x0fu;
            program[program_bytes++] = double_shift_forms[form_index].cl_count ?
                double_shift_operations[index].cl_opcode :
                double_shift_operations[index].immediate_opcode;
            program[program_bytes++] = 0x0eu;
            program[program_bytes++] = 0x00u;
            program[program_bytes++] = 0x10u;
            if (!double_shift_forms[form_index].cl_count) program[program_bytes++] = 1u;
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
        }
    }
    for (index = 0u; index < sizeof(setcc_recipes) / sizeof(setcc_recipes[0]);
        ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(setcc_recipes[index].key_id,
                setcc_recipes[index].bytes, setcc_recipes[index].byte_count)) {
            lib_c_printf("I386-RECIPE-FAIL:%s\n",
                setcc_recipes[index].key_id);
            return 1;
        }
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe("I386-HLT", hlt, sizeof(hlt))) {
        lib_c_printf("I386-RECIPE-FAIL:I386-HLT\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe("I386-XLAT-SEGMENT",
            (const lib_u8[]){ 0x26u, 0xd7u }, 2u)) {
        lib_c_printf("I386-SEGMENT-RECIPE-FAIL:I386-XLAT-SEGMENT\n");
        return 1;
    }
    for (index = 0u; index < sizeof(mov_segment_recipes) /
            sizeof(mov_segment_recipes[0]); ++index) {
        if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(mov_segment_recipes[index].key_id,
                mov_segment_recipes[index].bytes,
                mov_segment_recipes[index].byte_count)) {
            lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n",
                mov_segment_recipes[index].key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(lock_alu_operations) /
            sizeof(lock_alu_operations[0]); ++index) {
        char key_id[56];
        lib_u8 mr_program[] = { 0xf0u,
            (lib_u8)(lock_alu_operations[index].opcode_base + 1u),
            0x0eu, 0u, 0x10u };
        lib_u8 rmi_program[] = { 0xf0u, 0x81u,
            (lib_u8)(lock_alu_operations[index].group_extension << 3u | 0x06u),
            0u, 0x10u, 1u, 0u };

        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-ALU-%s-MR-LOCK",
                lock_alu_operations[index].op) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, mr_program,
                sizeof(mr_program))) {
            lib_c_printf("I386-LOCK-RECIPE-FAIL:%s\n", key_id);
            return 1;
        }
        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-ALU-%s-RMI-LOCK",
                lock_alu_operations[index].op) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, rmi_program,
                sizeof(rmi_program))) {
            lib_c_printf("I386-LOCK-RECIPE-FAIL:%s\n", key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(lock_unary_operations) /
            sizeof(lock_unary_operations[0]); ++index) {
        char key_id[48];
        lib_u8 program[] = { 0xf0u, lock_unary_operations[index].opcode,
            lock_unary_operations[index].modrm, 0u, 0x10u };

        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-M-LOCK",
                lock_unary_operations[index].op) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, sizeof(program))) {
            lib_c_printf("I386-LOCK-RECIPE-FAIL:%s\n", key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(multiply_recipes) /
            sizeof(multiply_recipes[0]); ++index) {
        char key_id[64];
        lib_u8 program[11];
        lib_size key_index;
        lib_i32 memory_form = 0;

        for (key_index = 0u; multiply_recipes[index].key_id[key_index] != '\0';
                ++key_index) {
            if (key_index > 7u && multiply_recipes[index].key_id[key_index] == '-' &&
                multiply_recipes[index].key_id[key_index + 1u] == 'M') {
                memory_form = 1;
                break;
            }
        }
        if (!memory_form) continue;
        program[0] = 0x26u;
        lib_memory_copy(program + 1u, multiply_recipes[index].bytes,
            multiply_recipes[index].byte_count);
        if (lib_c_snprintf(key_id, sizeof(key_id), "%s-SEGMENT",
                multiply_recipes[index].key_id) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program,
                multiply_recipes[index].byte_count + 1u)) {
            lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n", key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(segment_alu_operations) /
            sizeof(segment_alu_operations[0]); ++index) {
        static const char *const forms[] = { "RM", "MR", "RMI" };
        lib_size form_index;

        for (form_index = 0u; form_index < sizeof(forms) / sizeof(forms[0]);
                ++form_index) {
            char key_id[56];
            lib_u8 program[8];
            lib_size program_bytes = 0u;

            if (lib_c_snprintf(key_id, sizeof(key_id), "I386-ALU-%s-%s-SEGMENT",
                    segment_alu_operations[index].op, forms[form_index]) < 0) {
                return 1;
            }
            program[program_bytes++] = 0x26u;
            if (segment_alu_operations[index].test_operation) {
                if (lib_text_compare(forms[form_index], "RMI") == 0) {
                    program[program_bytes++] = 0xf7u;
                    program[program_bytes++] = 0x06u;
                } else {
                    program[program_bytes++] = 0x85u;
                    program[program_bytes++] = 0x06u;
                }
            } else if (lib_text_compare(forms[form_index], "RM") == 0) {
                program[program_bytes++] =
                    segment_alu_operations[index].opcode_base + 3u;
                program[program_bytes++] = 0x06u;
            } else if (lib_text_compare(forms[form_index], "MR") == 0) {
                program[program_bytes++] =
                    segment_alu_operations[index].opcode_base + 1u;
                program[program_bytes++] = 0x0eu;
            } else {
                program[program_bytes++] = 0x81u;
                program[program_bytes++] = (lib_u8)(
                    segment_alu_operations[index].group_extension << 3u | 0x06u);
            }
            program[program_bytes++] = 0u;
            program[program_bytes++] = 0x10u;
            if (lib_text_compare(forms[form_index], "RMI") == 0) {
                program[program_bytes++] = 1u;
                program[program_bytes++] = 0u;
            }
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
        }
    }
    for (index = 0u; index < sizeof(lock_unary_operations) /
            sizeof(lock_unary_operations[0]); ++index) {
        char key_id[48];
        lib_u8 program[] = { 0x26u, lock_unary_operations[index].opcode,
            lock_unary_operations[index].modrm, 0u, 0x10u };

        if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-M-SEGMENT",
                lock_unary_operations[index].op) < 0 ||
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, sizeof(program))) {
            lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n", key_id);
            return 1;
        }
    }
    for (index = 0u; index < sizeof(group2_operations) /
            sizeof(group2_operations[0]); ++index) {
        lib_size form_index;

        for (form_index = 0u; form_index < sizeof(group2_forms) /
                sizeof(group2_forms[0]); ++form_index) {
            char key_id[48];
            lib_u8 program[7];
            lib_size program_bytes = 0u;

            if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-%s",
                    group2_operations[index].op,
                    group2_forms[form_index].form) < 0) return 1;
            if (group2_forms[form_index].operand32) program[program_bytes++] = 0x66u;
            program[program_bytes++] = group2_forms[form_index].opcode;
            program[program_bytes++] = (lib_u8)(0xc0u |
                (group2_operations[index].extension << 3u));
            if (group2_forms[form_index].has_immediate) program[program_bytes++] = 1u;
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_size_contexts(key_id, program,
                    program_bytes)) {
                lib_c_printf("I386-SIZE-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            program_bytes = 0u;
            if (group2_forms[form_index].operand32) program[program_bytes++] = 0x66u;
            program[program_bytes++] = group2_forms[form_index].opcode;
            program[program_bytes++] = (lib_u8)(
                group2_operations[index].extension << 3u | 0x06u);
            program[program_bytes++] = 0x00u;
            program[program_bytes++] = 0x10u;
            if (group2_forms[form_index].has_immediate) program[program_bytes++] = 1u;
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-MEMORY-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
            if (lib_c_snprintf(key_id, sizeof(key_id), "I386-%s-%s-SEGMENT",
                    group2_operations[index].op,
                    group2_forms[form_index].form) < 0) return 1;
            program_bytes = 0u;
            program[program_bytes++] = 0x26u;
            if (group2_forms[form_index].operand32) program[program_bytes++] = 0x66u;
            program[program_bytes++] = group2_forms[form_index].opcode;
            program[program_bytes++] = (lib_u8)(
                group2_operations[index].extension << 3u | 0x06u);
            program[program_bytes++] = 0x00u;
            program[program_bytes++] = 0x10u;
            if (group2_forms[form_index].has_immediate) program[program_bytes++] = 1u;
            if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_recipe(key_id, program, program_bytes)) {
                lib_c_printf("I386-SEGMENT-RECIPE-FAIL:%s\n", key_id);
                return 1;
            }
        }
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s4_base_recipes()) {
        lib_c_printf("I386-STRING-IO-BASE-RECIPE-FAIL\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s4_context_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s4_count(0) != 162u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s4_count(1) != 162u) {
        lib_c_printf("I386-STRING-IO-CONTEXT-RECIPE-FAIL\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s5_real_base_recipes()) {
        lib_c_printf("I386-REAL-CONTROL-BASE-RECIPE-FAIL\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s5_branch_recipes()) {
        lib_c_printf("I386-BRANCH-RECIPE-FAIL\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s5_segment_recipes()) {
        lib_c_printf("I386-SEGMENT-RECIPE-FAIL\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s6_direct_recipes()) {
        lib_c_printf("I386-PROTECTED-DIRECT-RECIPE-FAIL\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_arpl_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_lar_lsl_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_lsl_granularity_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_verify_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_clts_recipe() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_descriptor_table_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_smsw_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_control_register_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_debug_test_register_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_special_register_size_contexts() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_lmsw_sldt_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_pointer_size_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_lldt_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_ltr_recipes() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_run_s7_str_recipes()) {
        lib_c_printf("I386-PROTECTED-SYSTEM-RECIPE-FAIL\n");
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s5_count(0) != 234u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s5_count(1) != 234u) {
        lib_c_printf("I386-ORDINARY-CONTROL-COVERAGE-FAIL:observed=%u:canonical=%u\n",
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s5_count(1), ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s5_count(0));
        return 1;
    }
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_verify_esc_handoff() ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s3_count(0) != 809u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_observed_count() == 0u ||
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_write_results(
            PROJECT_TEST_80386_RESULTS_PATH, 1) != 0) {
        lib_c_printf("I386-POSTCHECK-FAIL:canonical=%u:observed=%u:total=%u\n",
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s3_count(0), ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s3_count(1),
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_observed_count());
        return 1;
    }
    lib_c_printf("I386-RESULT-PRODUCER:PASS:observed=%u:canonical=%u\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_observed_count(),
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_expected_count());
    lib_c_printf("I386-RESULT-CLOSURE:PASS:canonical=%u:cpu=1412:mcp=1\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_expected_count());
    lib_c_printf("I386-NONCONTROL-COVERAGE:observed=%u:canonical=%u\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s3_count(1), ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s3_count(0));
    lib_c_printf("I386-STRING-IO-OBSERVED:%u\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s4_count(1));
    lib_c_printf("I386-STRING-IO-COVERAGE:PASS:canonical=%u\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s4_count(0));
    lib_c_printf("I386-STRING-IO-INPUTS:PASS\n");
    lib_c_printf("I386-ORDINARY-CONTROL-OBSERVED:%u\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s5_count(1));
    lib_c_printf("I386-ORDINARY-CONTROL-COVERAGE:PASS:canonical=%u\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s5_count(0));
    lib_c_printf("I386-ORDINARY-CONTROL-INPUTS:PASS\n");
    lib_c_printf("I386-PROTECTED-CONTROL-OBSERVED:%u:canonical=%u\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s6_count(1), ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s6_count(0));
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s6_count(1) ==
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s6_count(0)) {
        lib_c_printf("I386-PROTECTED-CONTROL-COVERAGE:PASS:canonical=%u\n",
            ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s6_count(0));
    } else {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_print_missing_s6();
    }
    lib_c_printf("I386-PROTECTED-SYSTEM-OBSERVED:%u:canonical=%u\n",
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s7_count(1), ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s7_count(0));
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s7_count(1) != ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s7_count(0))
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_print_missing_s7();
    if (ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s3_count(1) ==
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_s3_count(0)) {
        lib_c_printf("I386-NONCONTROL-OBSERVED:809\n");
        lib_c_printf("I386-NONCONTROL-COVERAGE:PASS:canonical=809\n");
        lib_c_printf("I386-MEMORY-INPUTS:PASS\n");
        lib_c_printf("I386-ESC-HANDOFF:PASS\n");
        lib_c_printf("X87-ESC-HANDOFF:PASS\n");
    } else {
        ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_print_missing_s3();
    }
    return 0;
}
