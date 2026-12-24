#include "kvm/base/publisher_interface.h"
#include "kvm/base/frame_exchange.h"

void kvm_base_publisher_dispose(kvm_base_publisher *publisher)
{
    kvm_base_frame_exchange_destroy(publisher->frames);
    lib_base_sync_mutex_destroy(publisher->frame_lock);
}

lib_status kvm_base_publisher_initialize(kvm_base_publisher *publisher)
{
    *publisher = (kvm_base_publisher){0};
    lib_status status = lib_base_sync_mutex_create(&publisher->frame_lock);
    if (status == LIB_STATUS_OK)
        status = kvm_base_frame_exchange_create_pair(sizeof(kvm_types_window_frame_storage),
            kvm_base_window_frame_retire, &publisher->frames, sizeof(kvm_types_text_frame),
            kvm_base_console_frame_retire, &publisher->console_frames);
    if (status != LIB_STATUS_OK) kvm_base_publisher_dispose(publisher);
    return status;
}

static void kvm_base_publisher_invalidate(void *context)
{
    kvm_base_publisher *publisher = context;
    lib_base_sync_mutex_lock(publisher->frame_lock);
    kvm_base_frame_exchange_invalidate(publisher->frames);
    publisher->published_frame_kind = KVM_BASE_PUBLICATION_NONE;
    publisher->published_console_sequence = 0u;
    lib_base_sync_mutex_unlock(publisher->frame_lock);
}

static lib_status kvm_base_publisher_capture(void *context, lib_u32 generation, kvm_types_frame_fill fill,
    void *source, const kvm_types_window_frame **out_published)
{
    kvm_base_publisher *publisher = context;
    kvm_types_window_frame_storage *storage;
    kvm_types_window_frame *frame;
    const kvm_types_text_frame *view;
    lib_status status;
    lib_bool produced = LIB_FALSE;
    *out_published = LIB_NULL;
    storage = kvm_base_frame_exchange_writer(publisher->frames);
    frame = &storage->frame;
    status = fill(source, storage, &produced);
    if (status != LIB_STATUS_OK || !produced) return status;
    status = kvm_base_window_frame_validate(frame);
    if (status != LIB_STATUS_OK) return status;
    view = frame->text;
    if (frame->graphics && publisher->console_status_source &&
        !(publisher->fixed_console_status && publisher->published_frame_kind == KVM_BASE_PUBLICATION_GRAPHICS)) {
        kvm_types_text_frame *console = kvm_base_frame_exchange_writer(publisher->console_frames);
        status = publisher->console_status_source(publisher->console_status_context, console);
        if (status != LIB_STATUS_OK) return status;
        view = console;
        status = kvm_base_text_frame_validate(console);
        if (status != LIB_STATUS_OK) return status;
    }
    lib_base_sync_mutex_lock(publisher->frame_lock);
    frame->sequence = publisher->published_frame_sequence + 1u;
    if (frame->sequence == 0u) frame->sequence = 1u;
    lib_bool update = view != LIB_NULL || !publisher->console_status_source;
    kvm_base_frame_exchange_publish_pair(publisher->frames, view, update);
    publisher->published_frame_sequence = frame->sequence;
    if (update) publisher->published_console_sequence = view ? frame->sequence : 0u;
    publisher->published_frame_run_generation = generation;
    publisher->published_frame_kind = frame->graphics ? KVM_BASE_PUBLICATION_GRAPHICS : KVM_BASE_PUBLICATION_TEXT;
    lib_base_sync_mutex_unlock(publisher->frame_lock);
    *out_published = frame;
    return LIB_STATUS_OK;
}

kvm_types_frame_output kvm_base_publisher_output(kvm_base_publisher *publisher)
{
    return (kvm_types_frame_output){ .capture = kvm_base_publisher_capture, .invalidate = kvm_base_publisher_invalidate, .context = publisher };
}

typedef struct kvm_base_publisher_frame_copy {
    kvm_types_window_frame_storage *destination;
    lib_bool copied;
} kvm_base_publisher_frame_copy;

static void kvm_base_publisher_copy_latest_frame(void *opaque, const void *frame)
{
    kvm_base_publisher_frame_copy *copy = opaque;
    copy->copied = kvm_base_window_frame_copy(copy->destination, frame);
}

lib_bool kvm_base_publisher_copy_published_frame(kvm_base_publisher *publisher, lib_u32 run_generation,
    kvm_types_window_frame_storage *destination)
{
    kvm_base_publisher_frame_copy copy = { destination, LIB_FALSE };
    if (publisher == LIB_NULL || destination == LIB_NULL) return LIB_FALSE;
    lib_base_sync_mutex_lock(publisher->frame_lock);
    if (publisher->published_frame_run_generation == run_generation)
        (void)kvm_base_frame_exchange_observe_latest(publisher->frames,
            kvm_base_publisher_copy_latest_frame, &copy);
    lib_base_sync_mutex_unlock(publisher->frame_lock);
    return copy.copied;
}

void kvm_base_publisher_set_console_status_source(kvm_base_publisher *publisher,
    lib_status (*produce)(void *context, kvm_types_text_frame *frame), void *context, lib_bool fixed)
{
    if (publisher == LIB_NULL) return;
    publisher->console_status_source = produce;
    publisher->console_status_context = context;
    publisher->fixed_console_status = fixed;
}

lib_u32 kvm_base_publisher_console_sequence(kvm_base_publisher *publisher)
{
    lib_base_sync_mutex_lock(publisher->frame_lock);
    lib_u32 sequence = publisher->published_console_sequence;
    lib_base_sync_mutex_unlock(publisher->frame_lock);
    return sequence;
}

lib_bool kvm_base_publisher_read_presentation(kvm_base_publisher *publisher,
    lib_u32 run_generation, lib_u32 *out_sequence, lib_bool *out_graphics)
{
    lib_bool available;
    if (publisher == LIB_NULL || out_sequence == LIB_NULL || out_graphics == LIB_NULL)
        return LIB_FALSE;
    lib_base_sync_mutex_lock(publisher->frame_lock);
    available = publisher->published_frame_kind != KVM_BASE_PUBLICATION_NONE &&
        publisher->published_frame_run_generation == run_generation;
    if (available) {
        *out_sequence = publisher->published_frame_sequence;
        *out_graphics = publisher->published_frame_kind == KVM_BASE_PUBLICATION_GRAPHICS;
    }
    lib_base_sync_mutex_unlock(publisher->frame_lock);
    return available;
}
