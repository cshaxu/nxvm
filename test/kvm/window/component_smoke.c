#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"
#include "kvm/window/window.h"
#include "probe_interface.h"

static lib_bool kvm_window_test_input(void *context, const kvm_types_input_event *event)
{ (void)context; (void)event; lib_test_assert(0); return LIB_FALSE; }
static void kvm_window_test_failure(void *context, lib_u64 source, lib_status status)
{ (void)context; (void)source; (void)status; lib_test_assert(0); }

static void kvm_window_test_reject(const kvm_window_options *options,
    const kvm_base_component_delivery *delivery, const char *title)
{
    kvm_window *window = (void *)&window;
    lib_test_assert(kvm_window_create(options, delivery, title, LIB_FALSE, &window) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(window == LIB_NULL);
}

int main(void)
{
    kvm_base_component_delivery callbacks = { .input_sink = kvm_window_test_input, .failure_sink = kvm_window_test_failure };
    kvm_window_options options = {0};
    kvm_window_test_reject(LIB_NULL, &callbacks, "fixture");
    kvm_window_test_reject(&options, LIB_NULL, "fixture");
    kvm_window_test_reject(&options, &(kvm_base_component_delivery){ .failure_sink = kvm_window_test_failure }, "fixture");
    kvm_window_test_reject(&options, &(kvm_base_component_delivery){ .input_sink = kvm_window_test_input }, "fixture");
    kvm_window_test_reject(&options, &callbacks, LIB_NULL);
    kvm_window_test_reject(&(kvm_window_options){ .content_policy = (kvm_types_window_content_policy)2 },
        &callbacks, "fixture");
    char title[] = "caller title";
    kvm_window *created;
    lib_test_assert(kvm_window_create(&options, &callbacks, title, LIB_FALSE, &created) == LIB_STATUS_OK);
    title[0] = 'X';
    lib_test_assert(!lib_text_compare(created->initial_title, "caller title"));
    lib_test_assert(kvm_window_destroy(created) == LIB_STATUS_OK);
    kvm_window_test_probe.start_status = LIB_STATUS_UNSUPPORTED;
    for (lib_u32 i = 0u; i < 2u; ++i) {
        kvm_window *window = (void *)&window;
        lib_test_assert(kvm_window_create(&options, &callbacks, "fixture", LIB_FALSE, &window) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(window == LIB_NULL);
        lib_test_assert(kvm_window_destroy(window) == LIB_STATUS_OK);
    }
    return 0;
}
