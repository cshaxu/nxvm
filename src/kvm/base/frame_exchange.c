#include "lib/types/memory_interface.h"
#include "kvm/base/frame_exchange.h"
#include "lib/base/sync_interface.h"

typedef struct kvm_base_frame_slot {
    void *data;
    const void *view;
} kvm_base_frame_slot;

/* Invalidation ends a generation, not the lifetime of already borrowed data. */
typedef struct kvm_base_frame_pin {
    const void *data;
    lib_bool stale;
} kvm_base_frame_pin;

struct kvm_base_frame_exchange {
    lib_base_sync_mutex *lock;
    kvm_base_frame_exchange *peer;
    kvm_base_frame_slot slots[6];
    lib_u32 count;
    kvm_base_frame_slot *writer;
    const void *pending;
    kvm_base_frame_pin processing;
    kvm_base_frame_pin displayed;
    const void *latest;
    kvm_base_frame_exchange_retire retire;
};

static lib_bool kvm_base_frame_exchange_held(const kvm_base_frame_exchange *reader, const void *frame)
{
    return frame == reader->latest || frame == reader->processing.data || frame == reader->displayed.data;
}

/* The latest slot plus two pins per reader leave at least one writer. A
 * pending redraw always refers to latest, never another historical input.
 * Do not touch the producer's writer while it fills outside the lock. */
static void kvm_base_frame_exchange_reclaim(kvm_base_frame_exchange *exchange)
{
    kvm_base_frame_slot *next = exchange->writer;
    for (lib_u32 i = 0u; i < exchange->count; ++i) {
        kvm_base_frame_slot *slot = &exchange->slots[i];
        if (slot == exchange->writer || kvm_base_frame_exchange_held(exchange, slot->data) ||
            (slot->view && kvm_base_frame_exchange_held(exchange->peer, slot->view))) continue;
        slot->view = LIB_NULL;
        if (exchange->retire) exchange->retire(slot->data, exchange->latest);
        if (!next) next = slot;
    }
    if (!exchange->writer) exchange->writer = next;
}

static void kvm_base_frame_exchange_retire_free(kvm_base_frame_exchange *exchange)
{
    kvm_base_frame_exchange_reclaim(exchange);
    if (exchange->peer) kvm_base_frame_exchange_reclaim(exchange->peer);
}

static void kvm_base_frame_exchange_release_storage(kvm_base_frame_exchange *exchange)
{
    if (exchange == LIB_NULL) return;
    for (lib_u32 i = 0u; i < exchange->count; ++i) {
        void *data = exchange->slots[i].data;
        if (data && exchange->retire) exchange->retire(data, LIB_NULL);
        lib_release(data);
    }
    lib_release(exchange);
}

void kvm_base_frame_exchange_destroy(kvm_base_frame_exchange *exchange)
{
    if (!exchange) return;
    lib_base_sync_mutex_destroy(exchange->lock);
    kvm_base_frame_exchange_release_storage(exchange->peer);
    kvm_base_frame_exchange_release_storage(exchange);
}

static lib_status kvm_base_frame_exchange_create_exchange(lib_size frame_size, kvm_base_frame_exchange_retire retire,
    lib_u32 count, kvm_base_frame_exchange *owner, kvm_base_frame_exchange **out_exchange)
{
    kvm_base_frame_exchange *exchange = lib_allocate_zero(1u, sizeof(*exchange));
    lib_status status = LIB_STATUS_OK;
    if (exchange == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    exchange->retire = retire;
    exchange->count = count;
    exchange->peer = owner;
    if (owner) exchange->lock = owner->lock;
    else status = lib_base_sync_mutex_create(&exchange->lock);
    for (lib_u32 i = 0u; status == LIB_STATUS_OK && i < count; ++i) {
        exchange->slots[i].data = lib_allocate_zero(1u, frame_size);
        if (!exchange->slots[i].data) status = LIB_STATUS_NO_MEMORY;
    }
    if (status != LIB_STATUS_OK) {
        if (!owner) lib_base_sync_mutex_destroy(exchange->lock);
        kvm_base_frame_exchange_release_storage(exchange);
        return status;
    }
    exchange->writer = &exchange->slots[0];
    *out_exchange = exchange;
    return LIB_STATUS_OK;
}

lib_status kvm_base_frame_exchange_create(lib_size frame_size, kvm_base_frame_exchange_retire retire,
    kvm_base_frame_exchange **out_exchange)
{
    if (out_exchange == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_exchange = LIB_NULL;
    if (frame_size == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    return kvm_base_frame_exchange_create_exchange(frame_size, retire, 4u, LIB_NULL, out_exchange);
}

lib_status kvm_base_frame_exchange_create_pair(lib_size size, kvm_base_frame_exchange_retire retire,
    lib_size auxiliary_size, kvm_base_frame_exchange_retire auxiliary_retire,
    kvm_base_frame_exchange **out_primary, kvm_base_frame_exchange **out_secondary)
{
    *out_primary = *out_secondary = LIB_NULL;
    lib_status status = kvm_base_frame_exchange_create_exchange(size, retire, 6u, LIB_NULL, out_primary);
    if (status == LIB_STATUS_OK) {
        status = kvm_base_frame_exchange_create_exchange(auxiliary_size, auxiliary_retire, 4u, *out_primary, out_secondary);
        if (status == LIB_STATUS_OK) (*out_primary)->peer = *out_secondary;
        else {
            kvm_base_frame_exchange_destroy(*out_primary);
            *out_primary = LIB_NULL;
        }
    }
    return status;
}

void *kvm_base_frame_exchange_writer(kvm_base_frame_exchange *exchange)
{ return exchange->writer->data; }

static void kvm_base_frame_exchange_commit_writer(kvm_base_frame_exchange *exchange)
{
    exchange->latest = exchange->pending = exchange->writer->data;
    exchange->writer = LIB_NULL;
}

void kvm_base_frame_exchange_publish(kvm_base_frame_exchange *exchange)
{
    lib_base_sync_mutex_lock(exchange->lock);
    kvm_base_frame_exchange_commit_writer(exchange);
    kvm_base_frame_exchange_retire_free(exchange);
    lib_base_sync_mutex_unlock(exchange->lock);
}

void kvm_base_frame_exchange_publish_pair(kvm_base_frame_exchange *primary, const void *view, lib_bool update)
{
    kvm_base_frame_exchange *secondary = primary->peer;
    lib_base_sync_mutex_lock(primary->lock);
    if (view == secondary->writer->data) kvm_base_frame_exchange_commit_writer(secondary);
    else if (update) {
        primary->writer->view = view;
        secondary->latest = secondary->pending = view;
    }
    kvm_base_frame_exchange_commit_writer(primary);
    kvm_base_frame_exchange_retire_free(primary);
    lib_base_sync_mutex_unlock(primary->lock);
}

const void *kvm_base_frame_exchange_take(kvm_base_frame_exchange *exchange, const void **out_previous)
{
    const void *frame = LIB_NULL;
    if (out_previous != LIB_NULL) *out_previous = LIB_NULL;
    lib_base_sync_mutex_lock(exchange->lock);
    if (!exchange->processing.data && exchange->pending) {
        frame = exchange->pending;
        exchange->processing = (kvm_base_frame_pin){ frame, LIB_FALSE };
        exchange->pending = LIB_NULL;
        if (out_previous && !exchange->displayed.stale) *out_previous = exchange->displayed.data;
    }
    lib_base_sync_mutex_unlock(exchange->lock);
    return frame;
}

void kvm_base_frame_exchange_finish(kvm_base_frame_exchange *exchange, lib_bool success)
{
    lib_base_sync_mutex_lock(exchange->lock);
    if (exchange->processing.data) {
        if (success)
            exchange->displayed = exchange->processing;
        else if (exchange->latest == exchange->processing.data)
            exchange->pending = exchange->latest;
        exchange->processing = (kvm_base_frame_pin){0};
    }
    kvm_base_frame_exchange_retire_free(exchange);
    lib_base_sync_mutex_unlock(exchange->lock);
}

void kvm_base_frame_exchange_redraw(kvm_base_frame_exchange *exchange)
{
    lib_base_sync_mutex_lock(exchange->lock);
    exchange->pending = exchange->latest;
    lib_base_sync_mutex_unlock(exchange->lock);
}

void kvm_base_frame_exchange_detach(kvm_base_frame_exchange *exchange)
{
    lib_base_sync_mutex_lock(exchange->lock);
    exchange->processing = exchange->displayed = (kvm_base_frame_pin){0};
    exchange->pending = exchange->latest;
    kvm_base_frame_exchange_retire_free(exchange);
    lib_base_sync_mutex_unlock(exchange->lock);
}

lib_bool kvm_base_frame_exchange_observe_latest(kvm_base_frame_exchange *exchange,
    kvm_base_frame_exchange_latest_observer observer, void *context)
{
    const void *latest;
    if (exchange == LIB_NULL || observer == LIB_NULL) return LIB_FALSE;
    lib_base_sync_mutex_lock(exchange->lock);
    latest = exchange->latest;
    if (latest != LIB_NULL) observer(context, latest);
    lib_base_sync_mutex_unlock(exchange->lock);
    return latest != LIB_NULL;
}

static void kvm_base_frame_exchange_invalidate_reader(kvm_base_frame_exchange *reader)
{
    reader->pending = reader->latest = LIB_NULL;
    reader->processing.stale = reader->displayed.stale = LIB_TRUE;
}

void kvm_base_frame_exchange_invalidate(kvm_base_frame_exchange *exchange)
{
    lib_base_sync_mutex_lock(exchange->lock);
    kvm_base_frame_exchange_invalidate_reader(exchange);
    if (exchange->peer) kvm_base_frame_exchange_invalidate_reader(exchange->peer);
    kvm_base_frame_exchange_retire_free(exchange);
    lib_base_sync_mutex_unlock(exchange->lock);
}
