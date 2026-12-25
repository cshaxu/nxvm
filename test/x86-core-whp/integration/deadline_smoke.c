#include "lib/types/test_interface.h"
#include "lib/types/win32/clock_interface.h"
#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include <winhvplatform.h>

/* Deliver timer wakes at chosen VP boundaries. Real partition, reset,
 * deletion and final HLT. The other returns model external cancellations. */
static PTP_TIMER_CALLBACK x86_core_whp_test_integration_wake;
static void *x86_core_whp_test_integration_owner;
static lib_u64 x86_core_whp_test_integration_now;
static lib_u64 x86_core_whp_test_integration_due;
static lib_u32 x86_core_whp_test_integration_arms;
static lib_u32 x86_core_whp_test_integration_kicks;
static lib_u32 x86_core_whp_test_integration_drains;
static lib_u32 x86_core_whp_test_integration_deletes;
static lib_bool x86_core_whp_test_integration_reject_delete;
static enum { X86_CORE_WHP_TEST_INTEGRATION_PASS, X86_CORE_WHP_TEST_INTEGRATION_EARLY, X86_CORE_WHP_TEST_INTEGRATION_EXPIRE, X86_CORE_WHP_TEST_INTEGRATION_FAIL_KICK, X86_CORE_WHP_TEST_INTEGRATION_HALT, X86_CORE_WHP_TEST_INTEGRATION_PORT_EXIT } x86_core_whp_test_integration_action;

static WHV_PARTITION_HANDLE x86_core_whp_test_integration_partition;
static lib_bool x86_core_whp_test_integration_shadow;
static lib_u32 x86_core_whp_test_integration_writes;
static lib_u32 x86_core_whp_test_integration_completions;

static lib_status x86_core_whp_test_integration_write_byte(void *context, lib_u16 port, lib_u8 width,
    lib_bool write, lib_u32 *value)
{
    (void)context;
    lib_test_assert(port == 0x80u && width == 1u && write && *value == 42u);
    ++x86_core_whp_test_integration_writes;
    return LIB_STATUS_OK;
}

static void x86_core_whp_test_integration_complete(void *context, lib_u16 port, lib_u8 width, lib_bool write)
{
    (void)context;
    lib_test_assert(port == 0x80u && width == 1u && write && x86_core_whp_test_integration_writes == 1u);
    ++x86_core_whp_test_integration_completions;
}

/* Synthetic exit, real VP registers. Cancellation must preserve the
 * trap and pending IRQ. Only the instruction shadow is consumed. */
static void x86_core_whp_test_integration_check_interrupted_port(x86_core_base_executor *vp, lib_bool in_shadow)
{
    x86_core_whp_test_integration_shadow = in_shadow;
    x86_core_whp_test_integration_writes = x86_core_whp_test_integration_completions = 0u;
    x86_core_base_run_result out;
    x86_core_whp_test_integration_action = X86_CORE_WHP_TEST_INTEGRATION_PORT_EXIT;
    lib_test_assert(x86_core_base_executor_run(vp, 500u, &out) == LIB_STATUS_OK);
    lib_test_assert(out.reason == X86_CORE_BASE_EXIT_TRANSFER);
    x86_core_whp_test_integration_action = X86_CORE_WHP_TEST_INTEGRATION_PASS;
    lib_test_assert(x86_core_base_executor_run(vp, 500u, &out) == LIB_STATUS_OK);
    lib_test_assert(out.reason == X86_CORE_BASE_EXIT_CANCELLED);
    const WHV_REGISTER_NAME ids[] = {WHvRegisterInterruptState,
        WHvRegisterPendingInterruption, WHvRegisterPendingEvent, WHvX64RegisterRip};
    WHV_REGISTER_VALUE v[4];
    lib_test_assert(SUCCEEDED(WHvGetVirtualProcessorRegisters(x86_core_whp_test_integration_partition, 0u, ids, 4u, v)));
    lib_test_assert(v[0].InterruptState.NmiMasked && !v[0].InterruptState.InterruptShadow);
    lib_test_assert(v[1].PendingInterruption.InterruptionPending == !x86_core_whp_test_integration_shadow);
    if (!x86_core_whp_test_integration_shadow) lib_test_assert(v[1].PendingInterruption.InterruptionVector == 32u);
    lib_test_assert(v[2].ExceptionEvent.EventPending && v[2].ExceptionEvent.Vector == 1u);
    lib_test_assert(v[3].Reg64 == 2u && x86_core_whp_test_integration_writes == 1u && x86_core_whp_test_integration_completions == 1u);
}

static BOOL WINAPI x86_core_whp_test_integration_count(LARGE_INTEGER *out)
{
    out->QuadPart = (lib_i64)x86_core_whp_test_integration_now;
    return TRUE;
}

static BOOL WINAPI x86_core_whp_test_integration_frequency(LARGE_INTEGER *out)
{
    out->QuadPart = 10000000;
    return TRUE;
}

static PTP_TIMER WINAPI x86_core_whp_test_integration_create(PTP_TIMER_CALLBACK callback, void *context,
    PTP_CALLBACK_ENVIRON environment)
{
    lib_test_assert(environment == LIB_NULL);
    x86_core_whp_test_integration_wake = callback;
    x86_core_whp_test_integration_owner = context;
    return (PTP_TIMER)context;
}

static void x86_core_whp_test_integration_fire(void)
{
    x86_core_whp_test_integration_due = 0u;
    x86_core_whp_test_integration_wake(LIB_NULL, x86_core_whp_test_integration_owner, (PTP_TIMER)x86_core_whp_test_integration_owner);
}

static void WINAPI x86_core_whp_test_integration_schedule(PTP_TIMER timer, PFILETIME time, DWORD period, DWORD tolerance)
{
    lib_test_assert(timer == x86_core_whp_test_integration_owner && !period && !tolerance);
    if (time == LIB_NULL) {
        x86_core_whp_test_integration_due = 0u;
        return;
    }
    ++x86_core_whp_test_integration_arms;
    x86_core_whp_test_integration_due = x86_core_whp_test_integration_now - (((lib_u64)time->dwHighDateTime << 32u) | time->dwLowDateTime);
    lib_test_assert(x86_core_whp_test_integration_due > x86_core_whp_test_integration_now);
}

static void WINAPI x86_core_whp_test_integration_drain(PTP_TIMER timer, BOOL cancel)
{
    lib_test_assert(timer == x86_core_whp_test_integration_owner && cancel && !x86_core_whp_test_integration_due);
    ++x86_core_whp_test_integration_drains;
    x86_core_whp_test_integration_fire(); /* A callback already dispatched when the timer was disarmed. */
}

static void WINAPI x86_core_whp_test_integration_close_timer(PTP_TIMER timer)
{
    lib_test_assert(timer == x86_core_whp_test_integration_owner && x86_core_whp_test_integration_drains == x86_core_whp_test_integration_deletes && !x86_core_whp_test_integration_due);
    x86_core_whp_test_integration_owner = LIB_NULL;
}

BOOL (WINAPI *__wrap___imp_QueryPerformanceCounter)(LARGE_INTEGER *) = x86_core_whp_test_integration_count;
BOOL (WINAPI *__wrap___imp_QueryPerformanceFrequency)(LARGE_INTEGER *) = x86_core_whp_test_integration_frequency;
PTP_TIMER (WINAPI *__wrap___imp_CreateThreadpoolTimer)(PTP_TIMER_CALLBACK, void *,
    PTP_CALLBACK_ENVIRON) = x86_core_whp_test_integration_create;
void (WINAPI *__wrap___imp_SetThreadpoolTimer)(PTP_TIMER, PFILETIME, DWORD, DWORD) = x86_core_whp_test_integration_schedule;
void (WINAPI *__wrap___imp_WaitForThreadpoolTimerCallbacks)(PTP_TIMER, BOOL) = x86_core_whp_test_integration_drain;
void (WINAPI *__wrap___imp_CloseThreadpoolTimer)(PTP_TIMER) = x86_core_whp_test_integration_close_timer;

HRESULT WINAPI __real_WHvDeleteVirtualProcessor(WHV_PARTITION_HANDLE, UINT32);
HRESULT WINAPI __wrap_WHvDeleteVirtualProcessor(WHV_PARTITION_HANDLE vm, UINT32 id)
{
    ++x86_core_whp_test_integration_deletes;
    lib_test_assert(x86_core_whp_test_integration_drains == x86_core_whp_test_integration_deletes && !x86_core_whp_test_integration_due);
    return x86_core_whp_test_integration_reject_delete ? E_FAIL : __real_WHvDeleteVirtualProcessor(vm, id);
}

HRESULT WINAPI __wrap_WHvCancelRunVirtualProcessor(WHV_PARTITION_HANDLE vm, UINT32 id,
    UINT32 flags)
{
    lib_test_assert(vm != LIB_NULL && !id && !flags);
    ++x86_core_whp_test_integration_kicks;
    return x86_core_whp_test_integration_action == X86_CORE_WHP_TEST_INTEGRATION_FAIL_KICK ? E_FAIL : S_OK;
}

HRESULT WINAPI __real_WHvRunVirtualProcessor(WHV_PARTITION_HANDLE, UINT32, void *, UINT32);
HRESULT WINAPI __wrap_WHvRunVirtualProcessor(WHV_PARTITION_HANDLE vm, UINT32 id,
    void *context, UINT32 bytes)
{
    lib_test_assert(x86_core_whp_test_integration_due > x86_core_whp_test_integration_now);
    if (x86_core_whp_test_integration_action == X86_CORE_WHP_TEST_INTEGRATION_HALT) return __real_WHvRunVirtualProcessor(vm, id, context, bytes);
    if (x86_core_whp_test_integration_action == X86_CORE_WHP_TEST_INTEGRATION_PORT_EXIT) {
        x86_core_whp_test_integration_partition = vm;
        /* WHP accepts an external interrupt only with IF and no shadow. */
        const WHV_REGISTER_NAME ids[] = {WHvX64RegisterRflags, WHvRegisterInterruptState,
            WHvRegisterPendingInterruption};
        WHV_REGISTER_VALUE v[3] = {0};
        v[0].Reg64 = 0x302u;
        v[1].InterruptState.NmiMasked = 1u;
        v[1].InterruptState.InterruptShadow = x86_core_whp_test_integration_shadow;
        v[2].PendingInterruption.InterruptionPending = !x86_core_whp_test_integration_shadow;
        v[2].PendingInterruption.InterruptionVector = 32u;
        lib_test_assert(SUCCEEDED(WHvSetVirtualProcessorRegisters(vm, id, ids, 3u, v)));
        WHV_RUN_VP_EXIT_CONTEXT *io = context;
        *io = (WHV_RUN_VP_EXIT_CONTEXT){.ExitReason = WHvRunVpExitReasonX64IoPortAccess};
        io->VpContext.InstructionLength = 2u;
        io->VpContext.Cs.Limit = 65535u;
        io->VpContext.Rflags = v[0].Reg64;
        io->VpContext.ExecutionState.InterruptionPending = !x86_core_whp_test_integration_shadow;
        io->VpContext.ExecutionState.InterruptShadow = x86_core_whp_test_integration_shadow;
        io->IoPortAccess.PortNumber = 0x80u;
        io->IoPortAccess.Rax = 42u;
        io->IoPortAccess.AccessInfo.AccessSize = 1u;
        io->IoPortAccess.AccessInfo.IsWrite = 1u;
        return S_OK;
    }
    if (x86_core_whp_test_integration_action != X86_CORE_WHP_TEST_INTEGRATION_PASS) {
        x86_core_whp_test_integration_now = x86_core_whp_test_integration_due;
        x86_core_whp_test_integration_fire();
    }
    WHV_RUN_VP_EXIT_CONTEXT *event = context;
    *event = (WHV_RUN_VP_EXIT_CONTEXT){.ExitReason = WHvRunVpExitReasonCanceled};
    return S_OK;
}

int main(void)
{
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(4096u,
        (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, LIB_NULL, LIB_NULL);
    lib_test_assert(map != LIB_NULL);
    x86_core_base_machine_memory_freeze_mappings(map);
    lib_u8 *ram = lib_uptr_to_pointer(x86_core_base_machine_memory_map_storage(map).backing);
    ram[0] = 0xf4u;
    const x86_core_base_plan plan = {.memory = map, .ticks_per_second = 10000000u,
        .ports = {x86_core_whp_test_integration_write_byte, x86_core_whp_test_integration_complete}};
    x86_core_base_executor *vp;
    x86_core_base_run_result out;
    lib_test_assert(x86_core_base_executor_create(&plan, &vp) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_executor_run(vp, 100u, &out) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_due == 1000u && x86_core_whp_test_integration_arms == 1u && !x86_core_whp_test_integration_drains);
    x86_core_whp_test_integration_now = 100u;
    x86_core_whp_test_integration_action = X86_CORE_WHP_TEST_INTEGRATION_EARLY;
    lib_test_assert(x86_core_base_executor_run(vp, 500u, &out) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_now == 1000u && x86_core_whp_test_integration_due == 5100u && x86_core_whp_test_integration_arms == 2u && !x86_core_whp_test_integration_kicks);
    x86_core_whp_test_integration_action = X86_CORE_WHP_TEST_INTEGRATION_EXPIRE;
    lib_test_assert(x86_core_base_executor_run(vp, 10u, &out) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_now == 1100u && !x86_core_whp_test_integration_due && x86_core_whp_test_integration_arms == 3u && x86_core_whp_test_integration_kicks == 1u);
    x86_core_whp_test_integration_action = X86_CORE_WHP_TEST_INTEGRATION_PASS;
    lib_test_assert(x86_core_base_executor_run(vp, LIB_UINT32_MAX, &out) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_due == x86_core_whp_test_integration_now + (lib_u64)LIB_UINT32_MAX * 10u);
    x86_core_whp_test_integration_now = x86_core_whp_test_integration_due;
    x86_core_whp_test_integration_fire();
    lib_test_assert(!x86_core_whp_test_integration_due && x86_core_whp_test_integration_kicks == 1u);
    x86_core_whp_test_integration_action = X86_CORE_WHP_TEST_INTEGRATION_FAIL_KICK;
    lib_test_assert(x86_core_base_executor_run(vp, 1u, &out) == LIB_STATUS_IO_ERROR);
    lib_test_assert(x86_core_whp_test_integration_kicks == 2u && x86_core_base_executor_reset(vp) == LIB_STATUS_OK);
    x86_core_whp_test_integration_check_interrupted_port(vp, LIB_TRUE);
    lib_test_assert(x86_core_base_executor_reset(vp) == LIB_STATUS_OK);
    x86_core_whp_test_integration_check_interrupted_port(vp, LIB_FALSE);
    lib_test_assert(x86_core_base_executor_reset(vp) == LIB_STATUS_OK);
    x86_core_whp_test_integration_action = X86_CORE_WHP_TEST_INTEGRATION_HALT;
    lib_test_assert(x86_core_base_executor_run(vp, 500u, &out) == LIB_STATUS_OK);
    lib_test_assert(out.reason == X86_CORE_BASE_EXIT_HALT_MASKED && x86_core_whp_test_integration_due);
    x86_core_whp_test_integration_reject_delete = LIB_TRUE;
    lib_test_assert(x86_core_base_executor_destroy(vp) == LIB_STATUS_IO_ERROR);
    x86_core_whp_test_integration_reject_delete = LIB_FALSE;
    lib_test_assert(x86_core_base_executor_destroy(vp) == LIB_STATUS_OK);
    lib_test_assert(!x86_core_whp_test_integration_owner && x86_core_whp_test_integration_kicks == 2u && x86_core_whp_test_integration_drains == 5u);
    x86_core_base_machine_memory_map_destroy(map);
    return 0;
}
