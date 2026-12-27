#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"



#include "x86-core-base/machine/debug_interface.h"
#include "executor_fixture.h"

typedef struct x86_core_soft_test_machine_debug_port_probe { lib_status status; lib_u32 value; } x86_core_soft_test_machine_debug_port_probe;
static lib_status x86_core_soft_test_machine_debug_port_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{ (void)tick; x86_core_soft_test_machine_debug_port_probe *probe = owner; (void)port; if (probe->status != LIB_STATUS_OK) return probe->status; *out_value = probe->value; return LIB_STATUS_OK; }
static lib_status x86_core_soft_test_machine_debug_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{ (void)access_bytes; x86_core_soft_test_machine_debug_port_probe *probe = owner; (void)port; if (probe->status != LIB_STATUS_OK) return probe->status; probe->value = value; return LIB_STATUS_OK; }

static lib_i32 x86_core_soft_test_machine_debug_observation_contract(x86_core_base_machine_context *machine)
{
    const lib_u8 bytes[2] = {0x12u, 0x34u};
    lib_u8 actual[2] = {0};
    lib_u32 base = 0u, address = 0u;
    lib_i32 size = -1;
    lib_u8 enabled = LIB_FALSE;
    if (x86_core_base_machine_debug_get_code_base(machine, &base) != LIB_STATUS_OK || base != 0xffff0000u ||
        x86_core_base_machine_debug_get_code_default_size(machine, &size) != LIB_STATUS_OK || size != 0 ||
        x86_core_base_machine_debug_get_code_base(machine, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_debug_get_code_default_size(machine, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_debug_write_linear(machine, 0x100u, bytes, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_real(machine, 0x10u, 0u, actual, 1u) != LIB_STATUS_OK || actual[0] != bytes[0] ||
        x86_core_base_machine_debug_write_real(machine, 0x10u, 1u, bytes + 1u, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_linear(machine, 0x100u, actual, 2u) != LIB_STATUS_OK ||
        lib_memory_compare(actual, bytes, sizeof(bytes)) != 0) return 1;
    for (lib_u32 kind = X86_CORE_BASE_CPU_DEBUG_WATCH_READ; kind <= X86_CORE_BASE_CPU_DEBUG_WATCH_EXECUTE; ++kind) {
        const x86_core_base_cpu_debug_watch_kind watch = (x86_core_base_cpu_debug_watch_kind)kind;
        if (x86_core_base_machine_debug_set_watchpoint(machine, watch, 0x12340000u + kind) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_get_watchpoint(machine, watch, &enabled, &address) != LIB_STATUS_OK ||
            !enabled || address != 0x12340000u + kind ||
            x86_core_base_machine_debug_clear_watchpoint(machine, watch) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_get_watchpoint(machine, watch, &enabled, &address) != LIB_STATUS_OK ||
            enabled || address != 0x12340000u + kind) return 1;
    }
    address = 0xfeedu;
    enabled = LIB_TRUE;
    if (x86_core_base_machine_debug_get_watchpoint(machine, (x86_core_base_cpu_debug_watch_kind)3,
            &enabled, &address) != LIB_STATUS_INVALID_ARGUMENT || !enabled || address != 0xfeedu ||
        x86_core_base_machine_debug_get_watchpoint(machine, X86_CORE_BASE_CPU_DEBUG_WATCH_READ,
            LIB_NULL, &address) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_debug_get_watchpoint(machine, X86_CORE_BASE_CPU_DEBUG_WATCH_READ,
            &enabled, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT) return 1;
    return 0;
}

static lib_bool x86_core_soft_test_machine_debug_cached_segment_patch(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 1024u * 1024u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX};
    const x86_core_base_machine_memory_alias_config alias = {
        0xffff0000u, 0x000f0000u, 0x00010000u};
    const lib_u8 code[] = {0x0fu, 0x01u, 0x16u, 0u, 2u, 0xa0u, 0x1du, 0x30u};
    const lib_u8 gdtr[] = {31u, 0u, 0u, 0x30u, 0u, 0u};
    const lib_u8 descriptors[] = {
        0xffu, 0xffu, 0u, 0u, 0u, 0x9bu, 0u, 0u,
        0xffu, 0xffu, 0u, 0u, 0u, 0x93u, 0u, 0u,
        0xffu, 0xffu, 0u, 0u, 0u, 0x92u, 0u, 0u};
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_register_patch patch = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_CS] = 0u, [X86_CORE_BASE_CPU_DEBUG_EIP] = 0x100u}};
    lib_bool valid = LIB_FALSE;
    lib_u32 value;
    lib_u8 byte;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (x86_core_base_machine_install_memory_aliases(machine, &alias, 1u, LIB_FALSE) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x100u, code, sizeof(code)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x200u, gdtr, sizeof(gdtr)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x3008u, descriptors, sizeof(descriptors)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(machine, &patch) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET) goto done;
    patch = (x86_core_base_cpu_debug_register_patch){
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
        .values = {[X86_CORE_BASE_CPU_DEBUG_CS] = 8u, [X86_CORE_BASE_CPU_DEBUG_DS] = 0x10u,
            [X86_CORE_BASE_CPU_DEBUG_SS] = 0x10u, [X86_CORE_BASE_CPU_DEBUG_CR0] = 0x11u}};
    if (x86_core_base_machine_debug_patch_registers(machine, &patch) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, &value) != LIB_STATUS_OK ||
        (value & 0xffu) != 0x92u) goto done;
    patch = (x86_core_base_cpu_debug_register_patch){
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS),
        .values = {[X86_CORE_BASE_CPU_DEBUG_ES] = 0x18u, [X86_CORE_BASE_CPU_DEBUG_SS] = 0x20u}};
    if (x86_core_base_machine_debug_patch_registers(machine, &patch) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_debug_read_memory(machine, 0x301du, &byte, 1u) != LIB_STATUS_OK ||
        byte != 0x92u) goto done;
    patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES);
    if (x86_core_base_machine_debug_patch_registers(machine, &patch) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_memory(machine, 0x301du, &byte, 1u) != LIB_STATUS_OK ||
        byte != 0x93u) goto done;
    patch = (x86_core_base_cpu_debug_register_patch){
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x105u}};
    valid = x86_core_base_machine_debug_patch_registers(machine, &patch) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_step(machine, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, &value) == LIB_STATUS_OK &&
        (value & 0xffu) == 0x93u;
done:
    x86_core_base_machine_destroy(machine);
    return valid;
}

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_state cpu;
    x86_core_base_cpu_debug_instruction_observation observation;
    x86_core_base_cpu_debug_register_patch patch = {0};
    x86_core_base_machine_run_result result;
    x86_core_base_machine_run_budget budget = { 2u, 0u };
    lib_u32 value;
    lib_u8 byte = 0x5au;
    lib_u8 nop = 0x90u;
    lib_u8 read_moffs[] = {0xa0u, 0x00u, 0x00u};
    lib_u8 write_moffs[] = {0xa2u, 0x00u, 0x00u};
    x86_core_soft_test_machine_debug_port_probe port_probe = {LIB_STATUS_OK, 0x11u};
    x86_core_base_machine_port_provider port_provider = {x86_core_soft_test_machine_debug_port_read, x86_core_soft_test_machine_debug_port_write};

    if (!x86_core_soft_test_machine_debug_cached_segment_patch() ||
        x86_core_soft_test_machine_create_executor(16u * 1024u * 1024u, &machine) != LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e0u,
            &port_provider, &port_probe) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_cpu(machine, &cpu) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_debug_capture_instruction_observation(machine,
            &observation) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0u, &byte, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xffff0u, &nop, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xffff1u, &nop, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_cpu(machine, &cpu) != LIB_STATUS_OK ||
        cpu.cs != 0xf000u || cpu.eip != 0xfff0u ||
        x86_core_base_machine_debug_read_memory(machine, 0u, &byte, 1u) != LIB_STATUS_OK ||
        byte != 0x5au ||
        x86_core_base_machine_debug_capture_instruction_observation(machine,
            &observation) != LIB_STATUS_OK || observation.cs != 0xf000u ||
        observation.cs_base != 0xffff0000u || observation.eip != 0xfff0u ||
        observation.instruction_byte_count >
            X86_CORE_BASE_CPU_DEBUG_INSTRUCTION_BYTES ||
        observation.memory_access_count >
            X86_CORE_BASE_CPU_DEBUG_MEMORY_ACCESS_CAPACITY ||
        x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        x86_core_base_machine_debug_continue(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }

    if (x86_core_soft_test_machine_debug_observation_contract(machine)) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    port_probe.status = LIB_STATUS_INTERNAL_ERROR;
    value = 0xdeadbeefu;
    if (x86_core_base_machine_debug_read_port(machine, 0x00e0u, &value) !=
            LIB_STATUS_INTERNAL_ERROR || value != 0xdeadbeefu ||
        x86_core_base_machine_debug_write_port(machine, 0x00e0u, 0x55u) !=
            LIB_STATUS_INTERNAL_ERROR) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    port_probe.status = LIB_STATUS_OK;
    if (x86_core_base_machine_debug_read_port(machine, 0x00e0u, &value) !=
            LIB_STATUS_OK || value != 0x11u ||
        x86_core_base_machine_debug_write_port(machine, 0x00e0u, 0x55u) !=
            LIB_STATUS_OK || port_probe.value != 0x55u) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }

    patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX);
    patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = 0x12345678u;
    patch.values[X86_CORE_BASE_CPU_DEBUG_EBX] = 0x87654321u;
    if (x86_core_base_machine_debug_patch_registers(machine, &patch) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            &value) != LIB_STATUS_OK || value != 0x12345678u ||
        x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX,
            &value) != LIB_STATUS_OK || value != 0x87654321u) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    patch.mask |= 0x80000000u;
    patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = 0u;
    if (x86_core_base_machine_debug_patch_registers(machine, &patch) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            &value) != LIB_STATUS_OK || value != 0x12345678u) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }

    if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xffff0u, &nop, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_set_watchpoint(machine, X86_CORE_BASE_CPU_DEBUG_WATCH_EXECUTE,
            0xfffffff0u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_PAUSED ||
        x86_core_base_machine_debug_capture_instruction_observation(machine,
        &observation) != LIB_STATUS_OK || !observation.watch_hit ||
        observation.watch_kind != X86_CORE_BASE_CPU_DEBUG_WATCH_EXECUTE ||
        observation.watch_address != 0xfffffff0u ||
        x86_core_base_machine_debug_clear_watchpoint(machine,
            X86_CORE_BASE_CPU_DEBUG_WATCH_EXECUTE) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0u, &byte, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xffff0u, read_moffs,
            sizeof(read_moffs)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_set_watchpoint(machine, X86_CORE_BASE_CPU_DEBUG_WATCH_READ,
            0u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_PAUSED ||
        x86_core_base_machine_debug_capture_instruction_observation(machine,
            &observation) != LIB_STATUS_OK || !observation.watch_hit ||
        observation.watch_kind != X86_CORE_BASE_CPU_DEBUG_WATCH_READ ||
        observation.watch_address != 0u ||
        x86_core_base_machine_debug_clear_watchpoint(machine,
            X86_CORE_BASE_CPU_DEBUG_WATCH_READ) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xffff0u, write_moffs,
            sizeof(write_moffs)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_set_watchpoint(machine, X86_CORE_BASE_CPU_DEBUG_WATCH_WRITE,
            0u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_PAUSED ||
        x86_core_base_machine_debug_capture_instruction_observation(machine,
            &observation) != LIB_STATUS_OK || !observation.watch_hit ||
        observation.watch_kind != X86_CORE_BASE_CPU_DEBUG_WATCH_WRITE ||
        observation.watch_address != 0u ||
        x86_core_base_machine_debug_clear_watchpoint(machine,
            X86_CORE_BASE_CPU_DEBUG_WATCH_WRITE) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }

    x86_core_base_machine_destroy(machine);
    lib_c_printf("DEBUG:OK\n");
    return 0;
}
