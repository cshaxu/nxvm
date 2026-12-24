#include "lib/types/memory_interface.h"
#include "kvm/console/console.h"

static void kvm_console_component_dispose(kvm_base_component *base)
{
    kvm_console *console = (kvm_console *)base;
    kvm_base_component_mailboxes_destroy(&console->base.mailboxes);
    lib_console_release(console->logical_console);
    lib_release(console->mapped_cells);
    lib_release(console);
}

static lib_status kvm_console_component_stop(kvm_base_component *base)
{ return kvm_console_worker_join((kvm_console *)base); }

lib_status kvm_console_create(const kvm_console_options *options,
    const kvm_base_component_delivery *delivery, kvm_console **out_console)
{
    kvm_console *console;
    lib_status status;

    if (out_console == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_console = LIB_NULL;
    if (options == LIB_NULL ||
        !delivery || !delivery->input_sink || !delivery->failure_sink)
        return LIB_STATUS_INVALID_ARGUMENT;
    console = lib_allocate_zero(1u, sizeof(*console));
    if (console == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = kvm_base_component_initialize(&console->base, options, delivery, KVM_TYPES_INPUT_CONSOLE,
        kvm_console_component_stop, kvm_console_component_dispose);
    if (status == LIB_STATUS_OK)
        status = kvm_base_component_mailboxes_select_notify(&console->base.mailboxes,
            LIB_NULL, LIB_NULL);
    if (status == LIB_STATUS_OK)
        status = lib_console_create(&console->logical_console);
    if (status == LIB_STATUS_OK) status = kvm_console_worker_start(console);
    if (status != LIB_STATUS_OK) {
        kvm_console_component_dispose(&console->base);
        return status;
    }
    *out_console = console;
    return LIB_STATUS_OK;
}

lib_status kvm_console_publish_frame(kvm_console *console, kvm_base_frame_exchange *frames)
{
    return kvm_base_component_publish_frame((kvm_base_component *)console, frames);
}

lib_status kvm_console_request_ack(kvm_console *console)
{
    return kvm_base_component_request_ack((kvm_base_component *)console);
}

lib_status kvm_console_destroy(kvm_console *console)
{
    return kvm_base_component_destroy((kvm_base_component *)console);
}

lib_console *kvm_console_get_console(const kvm_console *console)
{
    return console == LIB_NULL ? LIB_NULL : console->logical_console;
}
