#ifndef KVM_CONSOLE_INTERFACE_H
#define KVM_CONSOLE_INTERFACE_H

#include "lib/console/console_interface.h"
#include "kvm/base/component_interface.h"
#include "kvm/base/frame_exchange_interface.h"
#include "kvm/base/console_frame_interface.h"

typedef struct kvm_console kvm_console;

typedef kvm_base_component_options kvm_console_options;

/* On failure *out_console remains NULL. A live worker that cannot be joined is
 * an internal fatal failure: the process exits without returning a half object. */
lib_status kvm_console_create(const kvm_console_options *options,
    const kvm_base_component_delivery *delivery, kvm_console **out_console);
/* Notify after committing a validated Console frame. The exchange supplies
 * a kvm_types_text_frame, including a status page for graphics.
 * The consumer retains displayed input until successful finish; activation can redraw
 * it without a new publication. No separate historical frame is retained.
 * The exchange stays fixed through destroy, including a cleanup-error return.
 * Notifications after closure return INVALID_STATE. */
lib_status kvm_console_publish_frame(kvm_console *console, kvm_base_frame_exchange *frames);
/* Same FIFO barrier as kvm_base_component_request_ack. ACK reports INVALID_STATE
 * when the latest frame was skipped for lack of a current output binding. */
lib_status kvm_console_request_ack(kvm_console *console);
/* Same checked destruction contract as kvm_base_component_destroy. */
lib_status kvm_console_destroy(kvm_console *console);
/* Borrowed logical Console object. The application passes it to the broker for
 * Current Console registration before it permits raw input. */
lib_console *kvm_console_get_console(const kvm_console *console);

#endif
