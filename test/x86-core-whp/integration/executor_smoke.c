#include "lib/base/sync_interface.h"
#include "lib/types/test.h"
#include "lib/types/win32/memory.h"
#include "x86-core-base/executor_interface.h"

typedef struct fixture {
    x86_core_executor *executor;
    base_sync_event *entered;
    base_sync_event *release;
    lib_u32 writes;
    lib_u32 completions;
    lib_status status;
    x86_core_exit reason;
} fixture;

static lib_status transfer(void *owner, lib_u16 port, lib_u8 width,
    lib_bool write, lib_u32 *value)
{
    fixture *test = owner;
    if (!write) {
        lib_test_assert(test->completions == 1u && port == 0x81u && width == 1u);
        *value = 0x1234u;
        return LIB_STATUS_OK;
    }
    if (port == 0x82u) {
        lib_test_assert(base_sync_event_signal(test->entered) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_wait(test->release, 5000u) == BASE_SYNC_WAIT_SIGNALED);
        return LIB_STATUS_OK;
    }
    lib_test_assert(port == 0x80u && width == 2u && *value == 42u);
    return ++test->writes == 1u ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
}

static void complete(void *owner, lib_u16 port, lib_u8 width, lib_bool write)
{
    fixture *test = owner;
    lib_test_assert(port == 0x80u + test->completions);
    lib_test_assert(width == (port == 0x80u ? 2u : 1u));
    lib_test_assert(write == (port != 0x81u));
    ++test->completions;
}

static void run(void *owner, const base_sync_task *task)
{
    fixture *test = owner;
    (void)task;
    test->status = x86_core_executor_run(test->executor, &test->reason);
}

int main(void)
{
    /* Set AX=42, store x87 1+1, OUT AX, LGDT, enable PE and jump to 8:40. */
    static const lib_u8 real[] = {
        0xb8,0x29,0,0x40,0xdb,0xe3,0xd9,0xe8,0xd9,0xe8,0xde,0xc1,0xdb,0x1e,0,2,
        0xe7,0x80,0x0f,1,0x16,0,3,0x0f,0x20,0xc0,0x0c,1,0x0f,0x22,0xc0,0xea,0x40,0,8,0
    };
    static const lib_u8 gdtr[] = {15,0,0x10,3,0,0};
    static const lib_u8 code[] = {0xff,0xff,0,0,0,0x9b,0,0};
    /* Protected-mode IN AL must retain all other EAX bytes. */
    static const lib_u8 protected_code[] = {
        0x66,0xb8,0x78,0x56,0x34,0x12,0xe4,0x81,0x66,0xa3,4,2,0xf4
    };
    static const lib_u8 handoff[] = {0xe6,0x82,0xf4};
    lib_u8 *ram = lib_win32_virtual_alloc(LIB_NULL, 4096u,
        LIB_WIN32_MEM_RESERVE | LIB_WIN32_MEM_COMMIT, LIB_WIN32_PAGE_READWRITE);
    x86_core_region region = {0u, 4096u, lib_pointer_to_uptr(ram), LIB_TRUE};
    fixture test = {0};
    x86_core_plan plan = {&region, 1u, 0u, 0u, &test, {transfer, complete}};
    lib_u32 result[2];
    base_sync_task *worker;
    x86_core_exit reason;

    lib_test_assert(ram != LIB_NULL);
    lib_memory_copy(ram, real, sizeof(real));
    lib_memory_copy(ram + 0x300, gdtr, sizeof(gdtr));
    lib_memory_copy(ram + 0x318, code, sizeof(code));
    lib_memory_copy(ram + 0x40, protected_code, sizeof(protected_code));
    plan.ports.complete = LIB_NULL;
    lib_test_assert(x86_core_executor_create(&plan, &test.executor) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(test.executor == LIB_NULL);
    plan.ports.complete = complete;
    lib_test_assert(x86_core_executor_create(&plan, &test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_executor_run(test.executor, &reason) == LIB_STATUS_OK);
    lib_test_assert(reason == X86_CORE_EXIT_HALT && test.writes == 1u);
    lib_memory_copy(result, ram + 0x200, sizeof(result));
    lib_test_assert(result[0] == 2u && result[1] == 0x12345634u);

    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(x86_core_executor_run(test.executor, &reason) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(x86_core_executor_run(test.executor, &reason) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(test.writes == 2u && test.completions == 2u);

    lib_memory_copy(ram, handoff, sizeof(handoff));
    lib_test_assert(x86_core_executor_reset(test.executor) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &test.entered) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &test.release) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_create(run, &test, &worker) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(test.entered, 5000u) == BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(x86_core_executor_cancel(test.executor) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_signal(test.release) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_destroy(worker) == LIB_STATUS_OK);
    lib_test_assert(test.status == LIB_STATUS_OK && test.reason == X86_CORE_EXIT_CANCELLED);
    lib_test_assert(test.completions == 3u);
    base_sync_event_destroy(test.release);
    base_sync_event_destroy(test.entered);
    lib_test_assert(x86_core_executor_destroy(test.executor) == LIB_STATUS_OK);
    lib_test_assert(lib_win32_virtual_free(ram, 0u, LIB_WIN32_MEM_RELEASE));
    return 0;
}
