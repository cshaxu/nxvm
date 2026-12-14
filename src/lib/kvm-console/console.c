#include "lib/kvm-console/console.h"

static void kvm_console_component_dispose(kvm_component *base)
{
    kvm_console *console = (kvm_console *)base;
    if (console == LIB_NULL) return;
    kvm_component_mailboxes_destroy(&console->base.mailboxes);
    if (console->logical_console != LIB_NULL) {
        /* The worker (or failed start) already detached and drained its sink. */
        lib_console_release(console->logical_console);
    }
    lib_release(console->mapped_cells);
    lib_release(console);
}

static lib_status kvm_console_component_stop(kvm_component *base)
{ return kvm_console_worker_join((kvm_console *)base); }

lib_status kvm_console_create(kvm_console **out_console,
    const kvm_console_options *options)
{
    kvm_console *console;
    lib_status status;

    if (out_console == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_console = LIB_NULL;
    if (options == LIB_NULL ||
        options->input_sink == LIB_NULL || options->failure_sink == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    console = lib_allocate_zero(1u, sizeof(*console));
    if (console == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = kvm_component_initialize(&console->base, options,
        kvm_console_component_stop, kvm_console_component_dispose);
    if (status == LIB_STATUS_OK)
        status = kvm_component_mailboxes_select_notify(&console->base.mailboxes,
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

lib_status kvm_console_publish_frame(kvm_console *console, kvm_frame_exchange *frames)
{
    if (console == LIB_NULL || frames == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return kvm_component_publish_frame(&console->base, frames);
}

lib_status kvm_console_destroy(kvm_console *console)
{
    return console == LIB_NULL ? LIB_STATUS_OK : kvm_component_destroy(&console->base);
}

lib_console *kvm_console_get_console(const kvm_console *console)
{
    return console == LIB_NULL ? LIB_NULL : console->logical_console;
}
