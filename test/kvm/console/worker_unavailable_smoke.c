#include "lib/types/test_interface.h"
#include "kvm/console/console.h"

static lib_status kvm_console_test_unavailable(lib_base_sync_task_entry entry, void *context, lib_base_sync_task **out_task)
{
    (void)entry; (void)context; (void)out_task;
    return LIB_STATUS_UNSUPPORTED;
}
#define lib_base_sync_task_create kvm_console_test_unavailable
#include "kvm/console/worker.c"

static lib_bool kvm_console_test_input(void *context, const kvm_types_input_event *event)
{ (void)context; (void)event; lib_test_assert(0); return LIB_FALSE; }
static void kvm_console_test_failure(void *context, lib_u64 source, lib_status status)
{ (void)context; (void)source; (void)status; lib_test_assert(0); }

static void kvm_console_test_reject(const kvm_console_options *options,
    const kvm_base_component_delivery *delivery)
{
    kvm_console *console = (void *)&console;
    lib_test_assert(kvm_console_create(options, delivery, &console) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(console == LIB_NULL);
}

int main(void)
{
    kvm_console_options options = {0};
    kvm_base_component_delivery callbacks = { .input_sink = kvm_console_test_input, .failure_sink = kvm_console_test_failure };
    kvm_console_test_reject(LIB_NULL, &callbacks);
    kvm_console_test_reject(&options, LIB_NULL);
    kvm_console_test_reject(&options, &(kvm_base_component_delivery){ .failure_sink = kvm_console_test_failure });
    kvm_console_test_reject(&options, &(kvm_base_component_delivery){ .input_sink = kvm_console_test_input });
    for (lib_u32 i = 0u; i < 2u; ++i) {
        kvm_console *console = (void *)&console;
        lib_test_assert(kvm_console_create(&options, &callbacks, &console) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(console == LIB_NULL);
        lib_test_assert(kvm_console_destroy(console) == LIB_STATUS_OK);
    }
    return 0;
}
