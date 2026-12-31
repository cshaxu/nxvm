#include "probe.h"
#include "lib/types/win32/clock_interface.h"
#include <winhvplatform.h>

/* Diagnostic link only. Tag precisely the display loan. Never replace
 * the Machine mapper or query the partition while the VP is running. */
static WHV_PARTITION_HANDLE app_default_test_diagnostic_linear_active;
static lib_u32 app_default_test_diagnostic_linear_exits;

HRESULT WINAPI __real_WHvMapGpaRange(WHV_PARTITION_HANDLE, void *, WHV_GUEST_PHYSICAL_ADDRESS,
    UINT64, WHV_MAP_GPA_RANGE_FLAGS);
HRESULT WINAPI __wrap_WHvMapGpaRange(WHV_PARTITION_HANDLE partition, void *memory,
    WHV_GUEST_PHYSICAL_ADDRESS start, UINT64 bytes, WHV_MAP_GPA_RANGE_FLAGS flags)
{
    if (start == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE && bytes == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES) {
        lib_test_assert(flags & WHvMapGpaRangeFlagWrite);
        flags |= WHvMapGpaRangeFlagTrackDirtyPages;
        app_default_test_diagnostic_linear_active = partition;
    }
    return __real_WHvMapGpaRange(partition, memory, start, bytes, flags);
}

HRESULT WINAPI __real_WHvRunVirtualProcessor(WHV_PARTITION_HANDLE, UINT32, void *, UINT32);
HRESULT WINAPI __wrap_WHvRunVirtualProcessor(WHV_PARTITION_HANDLE partition, UINT32 index,
    void *buffer, UINT32 bytes)
{
    HRESULT hr = __real_WHvRunVirtualProcessor(partition, index, buffer, bytes);
    const WHV_RUN_VP_EXIT_CONTEXT *event = buffer;
    if (SUCCEEDED(hr) && event->ExitReason == WHvRunVpExitReasonMemoryAccess &&
        event->MemoryAccess.Gpa >= APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE &&
        event->MemoryAccess.Gpa < APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE + APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES) ++app_default_test_diagnostic_linear_exits;
    return hr;
}

x86_core_base_machine_executor_config app_default_test_diagnostic_linear_probe_config(void)
{
    app_default_test_diagnostic_linear_active = LIB_NULL;
    app_default_test_diagnostic_linear_exits = 0u;
    return (x86_core_base_machine_executor_config){
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE,
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 10000000u}
    };
}

void app_default_test_diagnostic_linear_probe_collect(app_default_test_diagnostic_linear_linear_surface *s, lib_bool mapped)
{
    lib_c_printf("display exits %u, device stores %u\n", app_default_test_diagnostic_linear_exits, s->transfers);
    if (!mapped) {
        lib_test_assert(app_default_test_diagnostic_linear_exits == 4096u && s->transfers == 4096u);
        app_default_test_diagnostic_linear_exits = 0u;
        return;
    }
    lib_test_assert(app_default_test_diagnostic_linear_active && app_default_test_diagnostic_linear_exits == 0u && s->transfers == 0u);
    for (lib_u32 pass = 0u; pass < 2u; ++pass) {
        UINT64 bits[APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_PAGES / 64] = {0};
        lib_test_assert(SUCCEEDED(WHvQueryGpaRangeDirtyBitmap(app_default_test_diagnostic_linear_active, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE,
            APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES, bits, sizeof(bits))));
        for (lib_u32 i = 0u; i < APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_PAGES / 64u; ++i) {
            lib_test_assert(bits[i] == (i == 0u && !pass ? 15u : 0u));
            s->dirty[i] |= bits[i];
        }
    }
    app_default_test_diagnostic_linear_exits = 0u;
}
