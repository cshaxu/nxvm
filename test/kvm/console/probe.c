#include "kvm/console/console.h"
#include "probe_interface.h"

lib_u32 kvm_console_test_frames, kvm_console_test_joined, kvm_console_test_key;
kvm_base_component_delivery kvm_console_test_delivery;
lib_status kvm_console_test_join_status;
static kvm_console *kvm_console_test_active;

void kvm_console_test_block(lib_bool blocked)
{
    kvm_console_test_active->base.mailboxes.closed = blocked;
}

static lib_status kvm_console_test_notify(void *context)
{
    kvm_console *console = context;
    kvm_base_component_control control;
    if (!console->base.mailboxes.closed && !kvm_base_component_take_control(&console->base, &control))
        ++kvm_console_test_frames;
    return LIB_STATUS_OK;
}

lib_status kvm_console_worker_start(kvm_console *console)
{
    kvm_console_test_active = console;
    kvm_console_test_delivery = console->base.delivery;
    kvm_console_test_key = console->base.hotkey_matcher.registry.entries[0].key;
    console->base.mailboxes.notify = kvm_console_test_notify;
    console->base.mailboxes.notify_context = console;
    return LIB_STATUS_OK;
}

lib_status kvm_console_worker_join(kvm_console *console)
{
    (void)console;
    ++kvm_console_test_joined;
    kvm_console_test_active = LIB_NULL;
    return kvm_console_test_join_status;
}
