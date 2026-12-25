#include "lib/types/test_interface.h"
#include "lib/types/win32/clock_interface.h"
#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include <winhvplatform.h>

/* Deliver timer wakes at chosen VP boundaries. Real partition, reset,
 * deletion and final HLT. The other returns model external cancellations. */
static PTP_TIMER_CALLBACK wake;
static void *owner;
static lib_u64 now;
static lib_u64 due;
static lib_u32 arms, kicks, drains, deletes;
static lib_bool reject_delete;
static enum { PASS, EARLY, EXPIRE, FAIL_KICK, HALT, PORT_EXIT } action;

static WHV_PARTITION_HANDLE partition;
static lib_bool shadow;
static lib_u32 writes, completions;

static lib_status write_byte(void *context, lib_u16 port, lib_u8 width,
    lib_bool write, lib_u32 *value)
{
    (void)context;
    lib_test_assert(port == 0x80u && width == 1u && write && *value == 42u);
    ++writes;
    return LIB_STATUS_OK;
}

static void complete(void *context, lib_u16 port, lib_u8 width, lib_bool write)
{
    (void)context;
    lib_test_assert(port == 0x80u && width == 1u && write && writes == 1u);
    ++completions;
}

/* Synthetic exit, real VP registers. Cancellation must preserve the
 * trap and pending IRQ. Only the instruction shadow is consumed. */
static void check_interrupted_port(x86_core_base_executor *vp, lib_bool in_shadow)
{
    shadow = in_shadow;
    writes = completions = 0u;
    x86_core_base_run_result out;
    action = PORT_EXIT;
    lib_test_assert(x86_core_base_executor_run(vp, 500u, &out) == LIB_STATUS_OK);
    lib_test_assert(out.reason == X86_CORE_BASE_EXIT_TRANSFER);
    action = PASS;
    lib_test_assert(x86_core_base_executor_run(vp, 500u, &out) == LIB_STATUS_OK);
    lib_test_assert(out.reason == X86_CORE_BASE_EXIT_CANCELLED);
    const WHV_REGISTER_NAME ids[] = {WHvRegisterInterruptState,
        WHvRegisterPendingInterruption, WHvRegisterPendingEvent, WHvX64RegisterRip};
    WHV_REGISTER_VALUE v[4];
    lib_test_assert(SUCCEEDED(WHvGetVirtualProcessorRegisters(partition, 0u, ids, 4u, v)));
    lib_test_assert(v[0].InterruptState.NmiMasked && !v[0].InterruptState.InterruptShadow);
    lib_test_assert(v[1].PendingInterruption.InterruptionPending == !shadow);
    if (!shadow) lib_test_assert(v[1].PendingInterruption.InterruptionVector == 32u);
    lib_test_assert(v[2].ExceptionEvent.EventPending && v[2].ExceptionEvent.Vector == 1u);
    lib_test_assert(v[3].Reg64 == 2u && writes == 1u && completions == 1u);
}

static BOOL WINAPI count(LARGE_INTEGER *out)
{
    out->QuadPart = (lib_i64)now;
    return TRUE;
}

static BOOL WINAPI frequency(LARGE_INTEGER *out)
{
    out->QuadPart = 10000000;
    return TRUE;
}

static PTP_TIMER WINAPI create(PTP_TIMER_CALLBACK callback, void *context,
    PTP_CALLBACK_ENVIRON environment)
{
    lib_test_assert(environment == LIB_NULL);
    wake = callback;
    owner = context;
    return (PTP_TIMER)context;
}

static void fire(void)
{
    due = 0u;
    wake(LIB_NULL, owner, (PTP_TIMER)owner);
}

static void WINAPI schedule(PTP_TIMER timer, PFILETIME time, DWORD period, DWORD tolerance)
{
    lib_test_assert(timer == owner && !period && !tolerance);
    if (time == LIB_NULL) {
        due = 0u;
        return;
    }
    ++arms;
    due = now - (((lib_u64)time->dwHighDateTime << 32u) | time->dwLowDateTime);
    lib_test_assert(due > now);
}

static void WINAPI drain(PTP_TIMER timer, BOOL cancel)
{
    lib_test_assert(timer == owner && cancel && !due);
    ++drains;
    fire(); /* A callback already dispatched when the timer was disarmed. */
}

static void WINAPI close_timer(PTP_TIMER timer)
{
    lib_test_assert(timer == owner && drains == deletes && !due);
    owner = LIB_NULL;
}

BOOL (WINAPI *__wrap___imp_QueryPerformanceCounter)(LARGE_INTEGER *) = count;
BOOL (WINAPI *__wrap___imp_QueryPerformanceFrequency)(LARGE_INTEGER *) = frequency;
PTP_TIMER (WINAPI *__wrap___imp_CreateThreadpoolTimer)(PTP_TIMER_CALLBACK, void *,
    PTP_CALLBACK_ENVIRON) = create;
void (WINAPI *__wrap___imp_SetThreadpoolTimer)(PTP_TIMER, PFILETIME, DWORD, DWORD) = schedule;
void (WINAPI *__wrap___imp_WaitForThreadpoolTimerCallbacks)(PTP_TIMER, BOOL) = drain;
void (WINAPI *__wrap___imp_CloseThreadpoolTimer)(PTP_TIMER) = close_timer;

HRESULT WINAPI __real_WHvDeleteVirtualProcessor(WHV_PARTITION_HANDLE, UINT32);
HRESULT WINAPI __wrap_WHvDeleteVirtualProcessor(WHV_PARTITION_HANDLE vm, UINT32 id)
{
    ++deletes;
    lib_test_assert(drains == deletes && !due);
    return reject_delete ? E_FAIL : __real_WHvDeleteVirtualProcessor(vm, id);
}

HRESULT WINAPI __wrap_WHvCancelRunVirtualProcessor(WHV_PARTITION_HANDLE vm, UINT32 id,
    UINT32 flags)
{
    lib_test_assert(vm != LIB_NULL && !id && !flags);
    ++kicks;
    return action == FAIL_KICK ? E_FAIL : S_OK;
}

HRESULT WINAPI __real_WHvRunVirtualProcessor(WHV_PARTITION_HANDLE, UINT32, void *, UINT32);
HRESULT WINAPI __wrap_WHvRunVirtualProcessor(WHV_PARTITION_HANDLE vm, UINT32 id,
    void *context, UINT32 bytes)
{
    lib_test_assert(due > now);
    if (action == HALT) return __real_WHvRunVirtualProcessor(vm, id, context, bytes);
    if (action == PORT_EXIT) {
        partition = vm;
        /* WHP accepts an external interrupt only with IF and no shadow. */
        const WHV_REGISTER_NAME ids[] = {WHvX64RegisterRflags, WHvRegisterInterruptState,
            WHvRegisterPendingInterruption};
        WHV_REGISTER_VALUE v[3] = {0};
        v[0].Reg64 = 0x302u;
        v[1].InterruptState.NmiMasked = 1u;
        v[1].InterruptState.InterruptShadow = shadow;
        v[2].PendingInterruption.InterruptionPending = !shadow;
        v[2].PendingInterruption.InterruptionVector = 32u;
        lib_test_assert(SUCCEEDED(WHvSetVirtualProcessorRegisters(vm, id, ids, 3u, v)));
        WHV_RUN_VP_EXIT_CONTEXT *io = context;
        *io = (WHV_RUN_VP_EXIT_CONTEXT){.ExitReason = WHvRunVpExitReasonX64IoPortAccess};
        io->VpContext.InstructionLength = 2u;
        io->VpContext.Cs.Limit = 65535u;
        io->VpContext.Rflags = v[0].Reg64;
        io->VpContext.ExecutionState.InterruptionPending = !shadow;
        io->VpContext.ExecutionState.InterruptShadow = shadow;
        io->IoPortAccess.PortNumber = 0x80u;
        io->IoPortAccess.Rax = 42u;
        io->IoPortAccess.AccessInfo.AccessSize = 1u;
        io->IoPortAccess.AccessInfo.IsWrite = 1u;
        return S_OK;
    }
    if (action != PASS) {
        now = due;
        fire();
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
        .ports = {write_byte, complete}};
    x86_core_base_executor *vp;
    x86_core_base_run_result out;
    lib_test_assert(x86_core_base_executor_create(&plan, &vp) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_executor_run(vp, 100u, &out) == LIB_STATUS_OK);
    lib_test_assert(due == 1000u && arms == 1u && !drains);
    now = 100u;
    action = EARLY;
    lib_test_assert(x86_core_base_executor_run(vp, 500u, &out) == LIB_STATUS_OK);
    lib_test_assert(now == 1000u && due == 5100u && arms == 2u && !kicks);
    action = EXPIRE;
    lib_test_assert(x86_core_base_executor_run(vp, 10u, &out) == LIB_STATUS_OK);
    lib_test_assert(now == 1100u && !due && arms == 3u && kicks == 1u);
    action = PASS;
    lib_test_assert(x86_core_base_executor_run(vp, LIB_UINT32_MAX, &out) == LIB_STATUS_OK);
    lib_test_assert(due == now + (lib_u64)LIB_UINT32_MAX * 10u);
    now = due;
    fire();
    lib_test_assert(!due && kicks == 1u);
    action = FAIL_KICK;
    lib_test_assert(x86_core_base_executor_run(vp, 1u, &out) == LIB_STATUS_IO_ERROR);
    lib_test_assert(kicks == 2u && x86_core_base_executor_reset(vp) == LIB_STATUS_OK);
    check_interrupted_port(vp, LIB_TRUE);
    lib_test_assert(x86_core_base_executor_reset(vp) == LIB_STATUS_OK);
    check_interrupted_port(vp, LIB_FALSE);
    lib_test_assert(x86_core_base_executor_reset(vp) == LIB_STATUS_OK);
    action = HALT;
    lib_test_assert(x86_core_base_executor_run(vp, 500u, &out) == LIB_STATUS_OK);
    lib_test_assert(out.reason == X86_CORE_BASE_EXIT_HALT_MASKED && due);
    reject_delete = LIB_TRUE;
    lib_test_assert(x86_core_base_executor_destroy(vp) == LIB_STATUS_IO_ERROR);
    reject_delete = LIB_FALSE;
    lib_test_assert(x86_core_base_executor_destroy(vp) == LIB_STATUS_OK);
    lib_test_assert(!owner && kicks == 2u && drains == 5u);
    x86_core_base_machine_memory_map_destroy(map);
    return 0;
}
