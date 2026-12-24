#include "lib/types/memory_interface.h"
#include "kvm/base/mailbox_interface.h"

static lib_status kvm_base_component_notify_waiter(void *context)
{
    return lib_base_sync_event_signal(context);
}

lib_status kvm_base_component_mailboxes_select_notify(kvm_base_component_mailboxes *mailboxes,
    kvm_base_mailbox_notify_fn notify, void *context)
{
    if (mailboxes->notify != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    if (notify == LIB_NULL) {
        lib_status status = lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET,
            &mailboxes->wake);
        if (status != LIB_STATUS_OK) return status;
        notify = kvm_base_component_notify_waiter;
        context = mailboxes->wake;
    }
    mailboxes->notify = notify;
    mailboxes->notify_context = context;
    return LIB_STATUS_OK;
}

lib_status kvm_base_component_mailboxes_notify(kvm_base_component_mailboxes *mailboxes)
{
    return mailboxes->notify == LIB_NULL ? LIB_STATUS_INVALID_STATE :
        mailboxes->notify(mailboxes->notify_context);
}

lib_status kvm_base_component_mailboxes_create(kvm_base_component_mailboxes *mailboxes)
{
    lib_status status;
    lib_memory_set(mailboxes, 0, sizeof(*mailboxes));
    status = lib_base_sync_mutex_create(&mailboxes->frame_lock);
    if (status == LIB_STATUS_OK) status = lib_base_sync_mutex_create(&mailboxes->control_lock);
    if (status != LIB_STATUS_OK) kvm_base_component_mailboxes_destroy(mailboxes);
    return status;
}

void kvm_base_component_mailboxes_destroy(kvm_base_component_mailboxes *mailboxes)
{
    if (mailboxes->frames != LIB_NULL) kvm_base_frame_exchange_detach(mailboxes->frames);
    mailboxes->frames = LIB_NULL;
    lib_base_sync_event_destroy(mailboxes->wake);
    mailboxes->wake = LIB_NULL;
    lib_base_sync_mutex_destroy(mailboxes->frame_lock);
    mailboxes->frame_lock = LIB_NULL;
    lib_base_sync_mutex_destroy(mailboxes->control_lock);
    mailboxes->control_lock = LIB_NULL;
}

lib_status kvm_base_component_mailboxes_publish_frame(kvm_base_component_mailboxes *mailboxes,
    kvm_base_frame_exchange *frames)
{
    if (frames == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(mailboxes->frame_lock);
    if (mailboxes->closed || (mailboxes->frames != LIB_NULL && mailboxes->frames != frames)) {
        lib_base_sync_mutex_unlock(mailboxes->frame_lock);
        return LIB_STATUS_INVALID_STATE;
    }
    mailboxes->frames = frames;
    lib_base_sync_mutex_unlock(mailboxes->frame_lock);
    return LIB_STATUS_OK;
}

lib_status kvm_base_component_mailboxes_enqueue_control(
    kvm_base_component_mailboxes *mailboxes, const kvm_base_component_control *control)
{
    lib_status status = LIB_STATUS_OK;
    lib_base_sync_mutex_lock(mailboxes->control_lock);
    if (mailboxes->closed) {
        status = LIB_STATUS_INVALID_STATE;
    } else if (mailboxes->control_count == KVM_BASE_COMPONENT_CONTROL_CAPACITY) {
        status = LIB_STATUS_LIMIT_EXCEEDED;
    } else {
        const lib_u32 index = (mailboxes->control_head + mailboxes->control_count) %
            KVM_BASE_COMPONENT_CONTROL_CAPACITY;
        mailboxes->controls[index] = *control;
        ++mailboxes->control_count;
    }
    lib_base_sync_mutex_unlock(mailboxes->control_lock);
    return status;
}

kvm_base_control_result kvm_base_component_mailboxes_take_control(kvm_base_component_mailboxes *mailboxes,
    kvm_base_component_control *out_control)
{
    kvm_base_control_result result;
    lib_base_sync_mutex_lock(mailboxes->control_lock);
    if (mailboxes->control_count == 0u)
        result = mailboxes->closed ? KVM_BASE_CONTROL_CLOSED : KVM_BASE_CONTROL_EMPTY;
    else {
        *out_control = mailboxes->controls[mailboxes->control_head];
        mailboxes->control_head = (mailboxes->control_head + 1u) %
            KVM_BASE_COMPONENT_CONTROL_CAPACITY;
        --mailboxes->control_count;
        result = KVM_BASE_CONTROL_READY;
    }
    lib_base_sync_mutex_unlock(mailboxes->control_lock);
    return result;
}

void kvm_base_component_mailboxes_redraw_frame(kvm_base_component_mailboxes *mailboxes)
{
    lib_base_sync_mutex_lock(mailboxes->frame_lock);
    if (!mailboxes->closed && mailboxes->frames != LIB_NULL)
        kvm_base_frame_exchange_redraw(mailboxes->frames);
    lib_base_sync_mutex_unlock(mailboxes->frame_lock);
}

const void *kvm_base_component_mailboxes_take_frame(kvm_base_component_mailboxes *mailboxes,
    const void **out_previous)
{
    const void *frame;
    lib_base_sync_mutex_lock(mailboxes->frame_lock);
    frame = mailboxes->frames == LIB_NULL ? LIB_NULL :
        kvm_base_frame_exchange_take(mailboxes->frames, out_previous);
    lib_base_sync_mutex_unlock(mailboxes->frame_lock);
    return frame;
}

void kvm_base_component_mailboxes_finish_frame(kvm_base_component_mailboxes *mailboxes,
    lib_bool success)
{
    lib_base_sync_mutex_lock(mailboxes->frame_lock);
    kvm_base_frame_exchange_finish(mailboxes->frames, success);
    lib_base_sync_mutex_unlock(mailboxes->frame_lock);
}

lib_bool kvm_base_component_mailboxes_close(kvm_base_component_mailboxes *mailboxes)
{
    lib_base_sync_mutex_lock(mailboxes->frame_lock);
    lib_base_sync_mutex_lock(mailboxes->control_lock);
    lib_bool changed = !mailboxes->closed;
    mailboxes->closed = LIB_TRUE;
    lib_base_sync_mutex_unlock(mailboxes->control_lock);
    lib_base_sync_mutex_unlock(mailboxes->frame_lock);
    return changed;
}
