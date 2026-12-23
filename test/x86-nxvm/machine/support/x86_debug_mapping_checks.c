#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-debug/product/protocol_interface.h"
#include "x86-nxvm/machine/lifecycle.h"
#include "x86-nxvm/machine/debug_adapter.h"
#include "x86-nxvm/machine/machine_private.h"
#include "emulator_machine_fixture_interface.h"
#include "session_cases_interface.h"

static lib_i32 vm_debug_execute(x86_nxvm_machine *machine,
    const emulator_machine_debug_lease *lease,
    const x86_debug_request *request,
    x86_debug_response *result)
{
    lib_size response_size = 0u;

    return emulator_machine_debug_execute_with_lease(machine->executor, lease,
        request, sizeof(*request), result, sizeof(*result), &response_size) ==
            LIB_STATUS_OK && response_size == sizeof(*result);
}

static lib_i32 vm_debug_wait_paused(const x86_nxvm_machine *machine,
    const vm_test_emulator_machine_state_waiter *waiter)
{
    return vm_test_emulator_machine_wait_state(machine, waiter,
        EMULATOR_MACHINE_PAUSED, 2000u);
}

static lib_bool check_linear_batches(x86_nxvm_machine *machine,
    const emulator_machine_debug_lease *lease)
{
    x86_debug_response result;
    x86_debug_request request = {
        .operation = X86_DEBUG_FILL_LINEAR, .address = 0x600u,
        .bytes = X86_DEBUG_TRANSFER_BYTES
    };
    for (lib_u32 i = 0; i < request.bytes; ++i) request.data[i] = (lib_u8)i;
    if (!vm_debug_execute(machine, lease, &request, &result)) return LIB_FALSE;

    /* Overlap in both directions. A forward-only copy would repeat byte zero. */
    request.operation = X86_DEBUG_MOVE_LINEAR;
    request.second_address = 0x601u;
    if (!vm_debug_execute(machine, lease, &request, &result)) return LIB_FALSE;
    request.address = 0x601u;
    request.second_address = 0x600u;
    if (!vm_debug_execute(machine, lease, &request, &result)) return LIB_FALSE;
    request.operation = X86_DEBUG_DUMP_LINEAR;
    request.address = 0x600u;
    if (!vm_debug_execute(machine, lease, &request, &result) ||
        result.bytes != request.bytes ||
        lib_memory_compare(request.data, result.data, request.bytes)) return LIB_FALSE;

    request.operation = X86_DEBUG_COMPARE_LINEAR;
    request.second_address = 0x601u;
    if (!vm_debug_execute(machine, lease, &request, &result)) return LIB_FALSE;
    for (lib_u32 i = 0; i < request.bytes; ++i) {
        lib_u32 next = i + 1u < request.bytes ? i + 1u : i;
        if (result.data[2u * i] != i || result.data[2u * i + 1u] != next) return LIB_FALSE;
    }

    /* A two-byte pattern starts only in the last of 32 windows. */
    request.operation = X86_DEBUG_WRITE_LINEAR;
    request.address = 0x620u;
    request.bytes = X86_DEBUG_BYTES;
    lib_memory_set(request.data, 0, sizeof(request.data));
    request.data[31] = 0x5au;
    if (!vm_debug_execute(machine, lease, &request, &result)) return LIB_FALSE;
    request.address = 0x640u;
    request.bytes = 1u;
    request.data[0] = 0xabu;
    if (!vm_debug_execute(machine, lease, &request, &result)) return LIB_FALSE;
    request.operation = X86_DEBUG_SEARCH_LINEAR;
    request.address = 0x620u;
    request.bytes = 2u;
    request.windows = X86_DEBUG_SEARCH_WINDOWS;
    request.data[0] = 0x5au;
    request.data[1] = 0xabu;
    return vm_debug_execute(machine, lease, &request, &result) && result.value == 0x80000000u;
}

static lib_bool check_batch_bounds(x86_nxvm_machine *machine,
    const emulator_machine_debug_lease *lease)
{
    static const x86_debug_request invalid[] = {
        {.operation = X86_DEBUG_SEARCH_LINEAR, .bytes = 1u},
        {.operation = X86_DEBUG_SEARCH_LINEAR, .bytes = 1u, .windows = X86_DEBUG_SEARCH_WINDOWS + 1u},
        {.operation = X86_DEBUG_SEARCH_LINEAR, .address = LIB_UINT32_MAX - 1u, .bytes = 2u, .windows = 2u},
        {.operation = X86_DEBUG_FILL_LINEAR},
        {.operation = X86_DEBUG_DUMP_LINEAR, .bytes = X86_DEBUG_TRANSFER_BYTES + 1u},
        {.operation = X86_DEBUG_COMPARE_LINEAR, .address = LIB_UINT32_MAX, .bytes = 2u},
        {.operation = X86_DEBUG_MOVE_LINEAR, .second_address = LIB_UINT32_MAX, .bytes = 2u}
    };
    for (lib_size i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        x86_debug_response response;
        lib_size size = sizeof(response);
        lib_status status = emulator_machine_debug_execute_with_lease(machine->executor,
            lease, &invalid[i], sizeof(invalid[i]), &response, sizeof(response), &size);
        if (status != LIB_STATUS_INVALID_ARGUMENT || size != 0u) return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_i32 test_x86_nxvm_check_x86_debug_mapping(test_x86_nxvm_session_factory *create)
{
    x86_nxvm_machine *machine = LIB_NULL;
    vm_test_emulator_machine_state_waiter waiter = {0};
    emulator_machine_debug_lease lease;
    x86_debug_response result;
    lib_u32 register_id;
    lib_u32 watch_address;
    lib_u8 watch_enabled;
    lib_u8 byte = 0x5au;
    x86_nxvm_machine_debug_stop_reason stop_reason;
    lib_u64 executed;
    lib_size response_size;
    x86_core_machine *saved_core_machine;

    if (create(LIB_NULL, &machine) !=
            LIB_STATUS_OK || machine == LIB_NULL ||
        vm_test_emulator_machine_bind(machine, &vm_test_publisher) != LIB_STATUS_OK ||
        vm_test_emulator_machine_state_waiter_initialize(machine, &waiter) !=
            LIB_STATUS_OK) return 1;
    if (!emulator_machine_reset(machine->executor) ||
        !vm_debug_wait_paused(machine, &waiter))
        goto failed;
    /* Force a Core-originated classification through the adapter.  The
     * paused Common lease prevents concurrent Core use; restore before any
     * normal request or teardown. */
    saved_core_machine = machine->x86_core_machine;
    machine->x86_core_machine = LIB_NULL;
    if (x86_core_machine_debug_read_register(machine->x86_core_machine,
            X86_CORE_CPU_DEBUG_EAX, &register_id) != LIB_STATUS_INVALID_ARGUMENT) {
        machine->x86_core_machine = saved_core_machine;
        goto failed;
    }
    response_size = sizeof(result);
    if (x86_nxvm_machine_debug_execute(machine, &(x86_debug_request) {
            .operation = X86_DEBUG_READ_REGISTER,
            .register_id = X86_CORE_CPU_DEBUG_EAX
        }, sizeof(x86_debug_request), &result, sizeof(result), &response_size) !=
            LIB_STATUS_INVALID_ARGUMENT || response_size != 0u) {
        machine->x86_core_machine = saved_core_machine;
        goto failed;
    }
    machine->x86_core_machine = saved_core_machine;
    if (emulator_machine_debug_acquire(machine->executor, &lease) != LIB_STATUS_OK)
        goto failed;
    if (!check_linear_batches(machine, &lease) || !check_batch_bounds(machine, &lease)) goto failed;
    for (register_id = X86_CORE_CPU_DEBUG_EAX;
         register_id < X86_CORE_CPU_DEBUG_REGISTER_COUNT; ++register_id) {
        x86_debug_request read = {
            .operation = X86_DEBUG_READ_REGISTER,
            .register_id = register_id
        };
        x86_debug_request write = {
            .operation = X86_DEBUG_WRITE_REGISTER,
            .register_id = register_id
        };

        if (!vm_debug_execute(machine, &lease, &read, &result)) goto failed;
        write.address = result.value;
        if (!vm_debug_execute(machine, &lease, &write, &result)) goto failed;
    }
    if (!vm_debug_execute(machine, &lease, &(x86_debug_request){
            .operation = X86_DEBUG_WRITE_REAL,
            .segment = 0u,
            .offset = 0x500u,
            .bytes = 1u,
            .data = { byte }
        }, &result) || !vm_debug_execute(machine, &lease,
            &(x86_debug_request){
                .operation = X86_DEBUG_READ_REAL,
                .segment = 0u,
                .offset = 0x500u,
                .bytes = 1u
            }, &result) || result.data[0] != byte) goto failed;
    if (!vm_debug_execute(machine, &lease, &(x86_debug_request){
            .operation = X86_DEBUG_SET_WATCH,
            .watch_kind = X86_DEBUG_WATCH_READ,
            .address = 0x600u
        }, &result) || x86_core_machine_debug_get_watchpoint(machine->x86_core_machine,
            X86_CORE_CPU_DEBUG_WATCH_READ, &watch_enabled, &watch_address) !=
            LIB_STATUS_OK || !watch_enabled || watch_address != 0x600u)
        goto failed;
    if (!vm_debug_execute(machine, &lease, &(x86_debug_request){
            .operation = X86_DEBUG_CLEAR_WATCH,
            .watch_kind = X86_DEBUG_WATCH_READ
        }, &result) || x86_core_machine_debug_get_watchpoint(machine->x86_core_machine,
            X86_CORE_CPU_DEBUG_WATCH_READ, &watch_enabled, &watch_address) !=
            LIB_STATUS_OK || watch_enabled)
        goto failed;
    if (!vm_debug_execute(machine, &lease, &(x86_debug_request){
            .operation = X86_DEBUG_SET_WATCH,
            .watch_kind = X86_DEBUG_WATCH_WRITE,
            .address = 0x700u
        }, &result) || !vm_debug_execute(machine, &lease,
            &(x86_debug_request){
                .operation = X86_DEBUG_GET_WATCH,
                .watch_kind = X86_DEBUG_WATCH_WRITE
            }, &result) || !result.enabled || result.value != 0x700u)
        goto failed;
    if (!vm_debug_execute(machine, &lease, &(x86_debug_request){
            .operation = X86_DEBUG_SET_EXECUTION_PLAN,
            .execution_kind = X86_DEBUG_EXECUTION_TRACE,
            .instruction_count = 5u
        }, &result) || machine->debug.plan.kind !=
            X86_DEBUG_EXECUTION_TRACE ||
        machine->debug.plan.remaining != 5u ||
        x86_nxvm_machine_debug_limit_instruction_budget(&machine->debug, 256u) != 5u)
        goto failed;
    x86_nxvm_machine_debug_complete_run(&machine->debug, 2u);
    if (machine->debug.plan.remaining != 3u ||
        x86_nxvm_machine_debug_completion_pending(&machine->debug, &stop_reason))
        goto failed;
    x86_nxvm_machine_debug_complete_run(&machine->debug, 3u);
    if (!x86_nxvm_machine_debug_completion_pending(&machine->debug, &stop_reason) ||
        stop_reason != X86_NXVM_MACHINE_DEBUG_STOP_TRACE ||
        !x86_nxvm_machine_debug_take_completion(&machine->debug, &stop_reason,
            &executed) || stop_reason != X86_NXVM_MACHINE_DEBUG_STOP_TRACE || executed != 5u)
        goto failed;
    if (!vm_debug_execute(machine, &lease, &(x86_debug_request){
            .operation = X86_DEBUG_SET_EXECUTION_PLAN,
            .execution_kind = X86_DEBUG_EXECUTION_BREAK_LINEAR,
            .address = 0x1234u
        }, &result)) goto failed;
    machine->debug.observation_valid = LIB_TRUE;
    machine->debug.observation.cs_base = 0x1000u;
    machine->debug.observation.eip = 0x234u;
    x86_nxvm_machine_debug_complete_run(&machine->debug, 7u);
    if (!x86_nxvm_machine_debug_breakpoint_due(&machine->debug)) goto failed;
    x86_nxvm_machine_debug_complete_breakpoint(&machine->debug);
    if (!x86_nxvm_machine_debug_take_completion(&machine->debug, &stop_reason,
            &executed) || stop_reason != X86_NXVM_MACHINE_DEBUG_STOP_BREAKPOINT ||
        executed != 7u) goto failed;
    if (!vm_debug_execute(machine, &lease, &(x86_debug_request){
            .operation = X86_DEBUG_CLEAR_EXECUTION_PLAN
        }, &result) || machine->debug.plan.kind !=
            X86_DEBUG_EXECUTION_NONE) goto failed;
    machine->debug.observation_valid = LIB_TRUE;
    machine->debug.observation.memory_access_count = 1u;
    machine->debug.observation.memory_accesses[0] =
        (x86_core_cpu_debug_memory_access) {
            .write = LIB_TRUE,
            .linear = 0x4567u,
            .bytes = 1u,
            .data = 0x5au
        };
    machine->debug.observation.watch_hit = LIB_TRUE;
    machine->debug.observation.watch_kind = X86_CORE_CPU_DEBUG_WATCH_WRITE;
    machine->debug.observation.watch_address = 0x4567u;
    x86_nxvm_machine_debug_complete_watchpoint(&machine->debug);
    if (!vm_debug_execute(machine, &lease, &(x86_debug_request){
            .operation = X86_DEBUG_GET_EXECUTION_RESULT
        }, &result) || !result.enabled || !result.observation.watch_hit ||
        result.observation.watch_kind != X86_DEBUG_WATCH_WRITE ||
        result.observation.watch_address != 0x4567u ||
        result.observation.count != 1u || !result.observation.accesses[0].write ||
        result.observation.accesses[0].linear != 0x4567u ||
        result.observation.accesses[0].data != 0x5au) goto failed;
    if (!emulator_machine_stop(machine->executor)) goto failed;
    if (emulator_machine_debug_execute_with_lease(machine->executor, &lease,
            &(x86_debug_request){
                .operation = X86_DEBUG_READ_REGISTER,
                .register_id = X86_CORE_CPU_DEBUG_EIP
            }, sizeof(x86_debug_request), &result, sizeof(result),
            &(lib_size){0u}) != LIB_STATUS_INVALID_STATE) goto failed;
    vm_test_emulator_machine_unbind(machine, &vm_test_publisher);
    vm_test_emulator_machine_state_waiter_finalize(&waiter);
    if (x86_nxvm_machine_destroy(machine) != LIB_STATUS_OK) return 1;
    lib_c_printf("VM-X86-DEBUG-MAPPING:OK\n");
    return 0;

failed:
    vm_test_emulator_machine_unbind(machine, &vm_test_publisher);
    vm_test_emulator_machine_state_waiter_finalize(&waiter);
    x86_nxvm_machine_destroy(machine);
    return 1;
}
