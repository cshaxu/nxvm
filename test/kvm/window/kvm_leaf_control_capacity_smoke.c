#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/window/window.h"


typedef struct kvm_window_test_leaf_probe {
    lib_u32 failures;
    lib_status last_failure;
} kvm_window_test_leaf_probe;

static lib_bool kvm_window_test_leaf_input(void *opaque, const kvm_types_input_event *event)
{ (void)opaque; (void)event; return LIB_TRUE; }

static void kvm_window_test_leaf_failure(void *opaque, lib_u64 identity, lib_status status)
{
    kvm_window_test_leaf_probe *probe = (kvm_window_test_leaf_probe *)opaque;
    (void)identity;
    lib_test_assert(probe != LIB_NULL);
    ++probe->failures;
    probe->last_failure = status;
}

static lib_status kvm_window_test_leaf_stop(kvm_base_component *component)
{ (void)component; return LIB_STATUS_OK; }

static void kvm_window_test_leaf_dispose(kvm_base_component *component)
{ kvm_base_component_mailboxes_destroy(&component->mailboxes); }

static void kvm_window_test_leaf_drain(kvm_base_component *component, lib_u32 kind)
{
    kvm_base_component_control control;
    lib_u32 count = 0u;

    while (kvm_base_component_mailboxes_take_control(&component->mailboxes, &control) == KVM_BASE_CONTROL_READY) {
        lib_test_assert(control.kind == kind);
        lib_test_assert(control.payload[0] == 'x');
        ++count;
    }
    lib_test_assert(count == KVM_BASE_COMPONENT_CONTROL_CAPACITY);
}

static void kvm_window_test_check_capture_transitions(void)
{
    const kvm_window_mode modes[] = {
        { LIB_FALSE, LIB_FALSE }, { LIB_FALSE, LIB_TRUE },
        { LIB_TRUE, LIB_TRUE }, { LIB_TRUE, LIB_FALSE }
    };
    for (lib_u32 from = 0; from < 4; ++from)
        for (lib_u32 to = 0; to < 4; ++to)
            lib_test_assert(kvm_window_should_capture(modes[from], modes[to]) ==
                (to == 3 && from != 3));
}

int main(void)
{
    /* Each leaf embeds a complete copied-frame mailbox; keep these out of the
       small default Windows test-thread stack. */
    static kvm_window window;
    kvm_base_component_options options = {0};
    kvm_base_component_delivery callbacks = { 0 };
    kvm_window_test_leaf_probe window_probe = { 0 };
    lib_u32 index;

    callbacks.input_sink = kvm_window_test_leaf_input;
    callbacks.failure_sink = kvm_window_test_leaf_failure;
    kvm_window_test_check_capture_transitions();
    lib_test_assert(kvm_window_set_title(LIB_NULL, "title") == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_window_set_frozen(LIB_NULL, LIB_TRUE) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_window_set_fullscreen(LIB_NULL, LIB_TRUE) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_window_release_mouse(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    callbacks.failure_context = &window_probe;
    lib_test_assert(kvm_base_component_initialize(&window.base, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_window_test_leaf_stop, kvm_window_test_leaf_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&window.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    {
        kvm_base_component_control taken;
        char oversized[KVM_WINDOW_TITLE_CAPACITY+1u];
        lib_test_assert(kvm_window_set_title(&window, "") == LIB_STATUS_OK);
        lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes, &taken) == KVM_BASE_CONTROL_READY);
        lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_TITLE && taken.payload[0] == 0u);
        lib_memory_set(oversized,'x',sizeof(oversized));
        oversized[sizeof(oversized)-1u]='\0';
        lib_test_assert(kvm_window_set_title(&window,oversized)==LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(kvm_window_set_title(&window,"\xed\xa0\x80")==LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes,&taken) == KVM_BASE_CONTROL_EMPTY);
        lib_test_assert(kvm_window_set_title(&window,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5")==LIB_STATUS_OK);
        lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes,&taken) == KVM_BASE_CONTROL_READY);
        lib_test_assert(lib_text_compare((char *)taken.payload,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5")==0);
        oversized[KVM_WINDOW_TITLE_CAPACITY-1u]='\0';
        lib_test_assert(kvm_window_set_title(&window,oversized)==LIB_STATUS_OK);
        lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes,&taken) == KVM_BASE_CONTROL_READY);
        lib_test_assert(lib_memory_compare(taken.payload, oversized, KVM_WINDOW_TITLE_CAPACITY) == 0);
        kvm_window_options invalid_options={0};
        invalid_options.component=options;
        kvm_window *invalid_window=&window;
        lib_test_assert(kvm_window_create(&invalid_options, &callbacks, "\xc0\xaf", LIB_FALSE,
            &invalid_window)==LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(invalid_window==LIB_NULL && window_probe.failures==0u);
    }
    for (index = 0u; index < KVM_BASE_COMPONENT_CONTROL_CAPACITY; ++index)
        lib_test_assert(kvm_window_set_title(&window, "x") == LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_title(&window, "x") == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(window_probe.failures == 0u);
    lib_test_assert(kvm_window_request_ack(&window) == LIB_STATUS_LIMIT_EXCEEDED);
    kvm_window_test_leaf_drain(&window.base, KVM_WINDOW_CONTROL_SET_TITLE);

    /* Freeze uses the final ordinary slot, not a two-record transaction. */
    {
        kvm_base_component_control taken;
        for (index = 0u; index + 1u < KVM_BASE_COMPONENT_CONTROL_CAPACITY; ++index)
            lib_test_assert(kvm_window_set_title(&window, "x") == LIB_STATUS_OK);
        lib_test_assert(kvm_window_set_frozen(&window, 2u) == LIB_STATUS_OK);
        lib_test_assert(kvm_window_set_frozen(&window, LIB_TRUE) == LIB_STATUS_LIMIT_EXCEEDED);
        for (index = 0u; index + 1u < KVM_BASE_COMPONENT_CONTROL_CAPACITY; ++index) {
            lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes, &taken) == KVM_BASE_CONTROL_READY);
            lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_TITLE);
        }
        lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes,
            &taken) == KVM_BASE_CONTROL_READY);
        lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_FROZEN);
        lib_test_assert(taken.payload[0] == LIB_TRUE);
        lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes,
            &taken) == KVM_BASE_CONTROL_EMPTY);
        lib_test_assert(kvm_window_set_frozen(&window, LIB_FALSE) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes,
            &taken) == KVM_BASE_CONTROL_READY);
        lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_FROZEN);
        lib_test_assert(taken.payload[0] == LIB_FALSE);
        lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes,
            &taken) == KVM_BASE_CONTROL_EMPTY);
    }

    lib_test_assert(kvm_window_destroy(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_publish_frame(LIB_NULL, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_window_request_ack(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_window_request_ack(&window) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_request_stop(&window.base) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window) == LIB_STATUS_INVALID_STATE);
    kvm_base_component_control next;
    lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes, &next) == KVM_BASE_CONTROL_READY);
    lib_test_assert(next.kind == KVM_BASE_COMPONENT_CONTROL_REQUEST_ACK);
    for (index = 0u; index < sizeof(next.payload); ++index)
        lib_test_assert(next.payload[index] == 0u);
    lib_test_assert(kvm_base_component_mailboxes_take_control(&window.base.mailboxes, &next) ==
        KVM_BASE_CONTROL_CLOSED);

    /* These are synthetic leaf storage objects: no native worker was started,
       so capacity cleanup destroys only the manually initialized mailboxes.
       Real close/destroy ordering is covered by the retirement barrier test. */
    kvm_base_component_mailboxes_destroy(&window.base.mailboxes);
    return 0;
}
