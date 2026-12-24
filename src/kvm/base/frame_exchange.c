#include "lib/types/memory_interface.h"
#include "kvm/base/frame_exchange.h"
#include "lib/base/sync_interface.h"

typedef struct frame_slot {
    void *data;
    const void *view;
} frame_slot;

/* Invalidation ends a generation, not the lifetime of already borrowed data. */
typedef struct frame_pin {
    const void *data;
    lib_bool stale;
} frame_pin;

struct kvm_frame_exchange {
    base_sync_mutex *lock;
    kvm_frame_exchange *peer;
    frame_slot slots[6];
    lib_u32 count;
    frame_slot *writer;
    const void *pending;
    frame_pin processing;
    frame_pin displayed;
    const void *latest;
    kvm_frame_exchange_retire retire;
};

static lib_bool held(const kvm_frame_exchange *reader, const void *frame)
{
    return frame == reader->latest || frame == reader->processing.data || frame == reader->displayed.data;
}

/* The latest slot plus two pins per reader leave at least one writer. A
 * pending redraw always refers to latest, never another historical input.
 * Do not touch the producer's writer while it fills outside the lock. */
static void reclaim(kvm_frame_exchange *exchange)
{
    frame_slot *next = exchange->writer;
    for (lib_u32 i = 0u; i < exchange->count; ++i) {
        frame_slot *slot = &exchange->slots[i];
        if (slot == exchange->writer || held(exchange, slot->data) ||
            (slot->view && held(exchange->peer, slot->view))) continue;
        slot->view = LIB_NULL;
        if (exchange->retire) exchange->retire(slot->data, exchange->latest);
        if (!next) next = slot;
    }
    if (!exchange->writer) exchange->writer = next;
}

static void kvm_frame_exchange_retire_free(kvm_frame_exchange *exchange)
{
    reclaim(exchange);
    if (exchange->peer) reclaim(exchange->peer);
}

static void release_storage(kvm_frame_exchange *exchange)
{
    if (exchange == LIB_NULL) return;
    for (lib_u32 i = 0u; i < exchange->count; ++i) {
        void *data = exchange->slots[i].data;
        if (data && exchange->retire) exchange->retire(data, LIB_NULL);
        lib_release(data);
    }
    lib_release(exchange);
}

void kvm_frame_exchange_destroy(kvm_frame_exchange *exchange)
{
    if (!exchange) return;
    base_sync_mutex_destroy(exchange->lock);
    release_storage(exchange->peer);
    release_storage(exchange);
}

static lib_status create_exchange(lib_size frame_size, kvm_frame_exchange_retire retire,
    kvm_frame_exchange **out_exchange, lib_u32 count, kvm_frame_exchange *owner)
{
    kvm_frame_exchange *exchange = lib_allocate_zero(1u, sizeof(*exchange));
    lib_status status = LIB_STATUS_OK;
    if (exchange == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    exchange->retire = retire;
    exchange->count = count;
    exchange->peer = owner;
    if (owner) exchange->lock = owner->lock;
    else status = base_sync_mutex_create(&exchange->lock);
    for (lib_u32 i = 0u; status == LIB_STATUS_OK && i < count; ++i) {
        exchange->slots[i].data = lib_allocate_zero(1u, frame_size);
        if (!exchange->slots[i].data) status = LIB_STATUS_NO_MEMORY;
    }
    if (status != LIB_STATUS_OK) {
        if (!owner) base_sync_mutex_destroy(exchange->lock);
        release_storage(exchange);
        return status;
    }
    exchange->writer = &exchange->slots[0];
    *out_exchange = exchange;
    return LIB_STATUS_OK;
}

lib_status kvm_frame_exchange_create(lib_size frame_size, kvm_frame_exchange_retire retire,
    kvm_frame_exchange **out_exchange)
{
    if (out_exchange == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_exchange = LIB_NULL;
    if (frame_size == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    return create_exchange(frame_size, retire, out_exchange, 4u, LIB_NULL);
}

lib_status kvm_frame_exchange_create_pair(lib_size size, kvm_frame_exchange_retire retire,
    kvm_frame_exchange **primary, lib_size auxiliary_size, kvm_frame_exchange_retire auxiliary_retire,
    kvm_frame_exchange **secondary)
{
    *primary = *secondary = LIB_NULL;
    lib_status status = create_exchange(size, retire, primary, 6u, LIB_NULL);
    if (status == LIB_STATUS_OK) {
        status = create_exchange(auxiliary_size, auxiliary_retire, secondary, 4u, *primary);
        if (status == LIB_STATUS_OK) (*primary)->peer = *secondary;
        else {
            kvm_frame_exchange_destroy(*primary);
            *primary = LIB_NULL;
        }
    }
    return status;
}

void *kvm_frame_exchange_writer(kvm_frame_exchange *exchange)
{ return exchange->writer->data; }

static void commit_writer(kvm_frame_exchange *exchange)
{
    exchange->latest = exchange->pending = exchange->writer->data;
    exchange->writer = LIB_NULL;
}

void kvm_frame_exchange_publish(kvm_frame_exchange *exchange)
{
    base_sync_mutex_lock(exchange->lock);
    commit_writer(exchange);
    kvm_frame_exchange_retire_free(exchange);
    base_sync_mutex_unlock(exchange->lock);
}

void kvm_frame_exchange_publish_pair(kvm_frame_exchange *primary, const void *view, lib_bool update)
{
    kvm_frame_exchange *secondary = primary->peer;
    base_sync_mutex_lock(primary->lock);
    if (view == secondary->writer->data) commit_writer(secondary);
    else if (update) {
        primary->writer->view = view;
        secondary->latest = secondary->pending = view;
    }
    commit_writer(primary);
    kvm_frame_exchange_retire_free(primary);
    base_sync_mutex_unlock(primary->lock);
}

const void *kvm_frame_exchange_take(kvm_frame_exchange *exchange, const void **out_previous)
{
    const void *frame = LIB_NULL;
    if (out_previous != LIB_NULL) *out_previous = LIB_NULL;
    base_sync_mutex_lock(exchange->lock);
    if (!exchange->processing.data && exchange->pending) {
        frame = exchange->pending;
        exchange->processing = (frame_pin){ frame, LIB_FALSE };
        exchange->pending = LIB_NULL;
        if (out_previous && !exchange->displayed.stale) *out_previous = exchange->displayed.data;
    }
    base_sync_mutex_unlock(exchange->lock);
    return frame;
}

void kvm_frame_exchange_finish(kvm_frame_exchange *exchange, lib_bool success)
{
    base_sync_mutex_lock(exchange->lock);
    if (exchange->processing.data) {
        if (success)
            exchange->displayed = exchange->processing;
        else if (exchange->latest == exchange->processing.data)
            exchange->pending = exchange->latest;
        exchange->processing = (frame_pin){0};
    }
    kvm_frame_exchange_retire_free(exchange);
    base_sync_mutex_unlock(exchange->lock);
}

void kvm_frame_exchange_redraw(kvm_frame_exchange *exchange)
{
    base_sync_mutex_lock(exchange->lock);
    exchange->pending = exchange->latest;
    base_sync_mutex_unlock(exchange->lock);
}

void kvm_frame_exchange_detach(kvm_frame_exchange *exchange)
{
    base_sync_mutex_lock(exchange->lock);
    exchange->processing = exchange->displayed = (frame_pin){0};
    exchange->pending = exchange->latest;
    kvm_frame_exchange_retire_free(exchange);
    base_sync_mutex_unlock(exchange->lock);
}

lib_bool kvm_frame_exchange_observe_latest(kvm_frame_exchange *exchange,
    kvm_frame_exchange_latest_observer observer, void *context)
{
    const void *latest;
    if (exchange == LIB_NULL || observer == LIB_NULL) return LIB_FALSE;
    base_sync_mutex_lock(exchange->lock);
    latest = exchange->latest;
    if (latest != LIB_NULL) observer(context, latest);
    base_sync_mutex_unlock(exchange->lock);
    return latest != LIB_NULL;
}

static void invalidate_reader(kvm_frame_exchange *reader)
{
    reader->pending = reader->latest = LIB_NULL;
    reader->processing.stale = reader->displayed.stale = LIB_TRUE;
}

void kvm_frame_exchange_invalidate(kvm_frame_exchange *exchange)
{
    base_sync_mutex_lock(exchange->lock);
    invalidate_reader(exchange);
    if (exchange->peer) invalidate_reader(exchange->peer);
    kvm_frame_exchange_retire_free(exchange);
    base_sync_mutex_unlock(exchange->lock);
}
