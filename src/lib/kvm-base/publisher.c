#include "lib/kvm-base/publisher_interface.h"

void kvm_publisher_dispose(kvm_publisher *publisher)
{
    kvm_frame_exchange_destroy(publisher->frames);
    kvm_frame_exchange_destroy(publisher->console_frames);
    base_sync_mutex_destroy(publisher->frame_lock);
}

lib_status kvm_publisher_initialize(kvm_publisher *publisher)
{
    *publisher = (kvm_publisher){0};
    lib_status status = base_sync_mutex_create(&publisher->frame_lock);
    if (status == LIB_STATUS_OK)
        status = kvm_frame_exchange_create(sizeof(kvm_window_frame_storage),
            kvm_window_frame_retire, &publisher->frames);
    if (status == LIB_STATUS_OK)
        status = kvm_frame_exchange_create(sizeof(kvm_console_text_frame), kvm_console_frame_retire,
            &publisher->console_frames);
    if (status != LIB_STATUS_OK) kvm_publisher_dispose(publisher);
    return status;
}

static void invalidate(void *context)
{
    kvm_publisher *publisher = context;
    base_sync_mutex_lock(publisher->frame_lock);
    kvm_frame_exchange_invalidate(publisher->frames);
    kvm_frame_exchange_invalidate(publisher->console_frames);
    publisher->published_frame_run_generation = 0u;
    publisher->published_frame_graphics = LIB_FALSE;
    base_sync_mutex_unlock(publisher->frame_lock);
}

static lib_status capture(void *context, lib_u32 generation, kvm_frame_fill fill,
    void *source, const kvm_window_frame **published)
{
    kvm_publisher *publisher = context;
    kvm_window_frame_storage *storage;
    kvm_window_frame *frame;
    kvm_console_text_frame *console;
    lib_status status;
    lib_bool produced = LIB_FALSE;
    *published = LIB_NULL;
    storage = kvm_frame_exchange_writer(publisher->frames);
    frame = &storage->frame;
    console = kvm_frame_exchange_writer(publisher->console_frames);
    status = fill(source, storage, console, &produced);
    if (status != LIB_STATUS_OK || !produced) return status;
    status = kvm_window_frame_validate(frame);
    if (status != LIB_STATUS_OK) return status;
    lib_bool publish_console = frame->graphics == LIB_NULL;
    if (frame->graphics && publisher->console_status_source &&
        !(publisher->fixed_console_status && publisher->published_frame_graphics)) {
        status = publisher->console_status_source(publisher->console_status_context, console);
        if (status != LIB_STATUS_OK) return status;
        publish_console = LIB_TRUE;
    }
    if (publish_console) {
        status = kvm_console_text_frame_validate(console);
        if (status != LIB_STATUS_OK) return status;
    }
    base_sync_mutex_lock(publisher->frame_lock);
    frame->sequence = publisher->published_frame_sequence + 1u;
    if (frame->sequence == 0u) frame->sequence = 1u;
    kvm_frame_exchange_publish(publisher->frames);
    if (publish_console)
        kvm_frame_exchange_publish(publisher->console_frames);
    else if (!publisher->console_status_source)
        kvm_frame_exchange_invalidate(publisher->console_frames);
    publisher->published_frame_sequence = frame->sequence;
    publisher->published_frame_run_generation = generation;
    publisher->published_frame_graphics = frame->graphics != LIB_NULL;
    base_sync_mutex_unlock(publisher->frame_lock);
    *published = frame;
    return LIB_STATUS_OK;
}

kvm_frame_output kvm_publisher_output(kvm_publisher *publisher)
{
    return (kvm_frame_output){ publisher, capture, invalidate };
}

typedef struct kvm_publisher_frame_copy {
    kvm_window_frame_storage *destination;
    lib_bool copied;
} kvm_publisher_frame_copy;

static void kvm_publisher_copy_latest_frame(void *opaque, const void *frame)
{
    kvm_publisher_frame_copy *copy = opaque;
    copy->copied = kvm_window_frame_copy(copy->destination, frame);
}

lib_bool kvm_publisher_copy_published_frame(kvm_publisher *publisher, lib_u32 run_generation,
    kvm_window_frame_storage *destination)
{
    kvm_publisher_frame_copy copy = { destination, LIB_FALSE };
    if (publisher == LIB_NULL || destination == LIB_NULL) return LIB_FALSE;
    base_sync_mutex_lock(publisher->frame_lock);
    if (publisher->published_frame_run_generation == run_generation)
        (void)kvm_frame_exchange_observe_latest(publisher->frames,
            kvm_publisher_copy_latest_frame, &copy);
    base_sync_mutex_unlock(publisher->frame_lock);
    return copy.copied;
}

void kvm_publisher_set_console_status_source(kvm_publisher *publisher,
    lib_status (*produce)(void *context, kvm_console_text_frame *frame), void *context, lib_bool fixed)
{
    if (publisher == LIB_NULL) return;
    publisher->console_status_source = produce;
    publisher->console_status_context = context;
    publisher->fixed_console_status = fixed;
}

lib_bool kvm_publisher_read_presentation(kvm_publisher *publisher,
    lib_u32 run_generation, lib_u32 *out_sequence, lib_bool *out_graphics)
{
    lib_bool available;
    if (publisher == LIB_NULL || out_sequence == LIB_NULL || out_graphics == LIB_NULL)
        return LIB_FALSE;
    base_sync_mutex_lock(publisher->frame_lock);
    available = publisher->published_frame_run_generation == run_generation;
    if (available) {
        *out_sequence = publisher->published_frame_sequence;
        *out_graphics = publisher->published_frame_graphics;
    }
    base_sync_mutex_unlock(publisher->frame_lock);
    return available;
}

lib_u32 kvm_publisher_published_frame_sequence(const kvm_publisher *publisher)
{
    lib_u32 sequence;
    if (publisher == LIB_NULL) return 0u;
    base_sync_mutex_lock(publisher->frame_lock);
    sequence = publisher->published_frame_sequence;
    base_sync_mutex_unlock(publisher->frame_lock);
    return sequence;
}

lib_u32 kvm_publisher_published_frame_run_generation(const kvm_publisher *publisher)
{
    lib_u32 generation;
    if (publisher == LIB_NULL) return 0u;
    base_sync_mutex_lock(publisher->frame_lock);
    generation = publisher->published_frame_run_generation;
    base_sync_mutex_unlock(publisher->frame_lock);
    return generation;
}
