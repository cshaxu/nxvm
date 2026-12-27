/* One contiguous MDL run per descriptor. The scheduler can split an
 * upload across submissions. The device sees only kernel-built records. */
typedef struct app_runos_addon_wddm_upload {
    ULONG version, size, operation, source, offset, bytes;
    ULONG rows, pitch, source_pitch;
} app_runos_addon_wddm_upload;

/* Serialized with the adapter ISR. Each slot names a KMD-owned DMA
 * buffer. Hardware takes just the head until the matching completion. */
typedef struct app_runos_addon_wddm_submission {
    ULONG physical, fence, packets;
} app_runos_addon_wddm_submission;

typedef struct app_runos_addon_wddm_queue {
    app_runos_addon_wddm_submission *entries;
    UINT limit, head, count, transfers;
    ULONG completed, preemption;
    BOOLEAN preempting;
} app_runos_addon_wddm_queue;

/* A reset cancels outstanding transfers, never advances a Windows fence.
 * The board's transfer counter restarts at zero on negotiation. */
static VOID app_runos_addon_wddm_cancel(app_runos_addon_wddm_queue *queue)
{
    queue->preempting = FALSE;
    queue->head = queue->count = queue->transfers = 0;
}

static NTSTATUS app_runos_addon_wddm_reserve(app_runos_addon_wddm_queue *queue, UINT required)
{
    const SIZE_T bytes = sizeof(*queue->entries);
    if (!required || required > MAXULONG / bytes) return STATUS_INVALID_PARAMETER;
    queue->entries = ExAllocatePoolWithTag(NonPagedPool, required * bytes, 'QBVR');
    if (!queue->entries) return STATUS_INSUFFICIENT_RESOURCES;
    app_runos_addon_wddm_cancel(queue);
    queue->limit = required;
    queue->completed = 0;
    return STATUS_SUCCESS;
}

static VOID app_runos_addon_wddm_release(app_runos_addon_wddm_queue *queue)
{
    if (queue->entries) ExFreePoolWithTag(queue->entries, 'QBVR');
    RtlZeroMemory(queue, sizeof(*queue));
}

static __inline BOOLEAN app_runos_addon_wddm_enqueue(app_runos_addon_wddm_queue *queue,
    app_runos_addon_wddm_submission entry)
{
    UINT tail;
    if (queue->preempting || queue->count == queue->limit) return FALSE;
    tail = queue->head + queue->count;
    if (tail >= queue->limit) tail -= queue->limit;
    queue->entries[tail] = entry;
    ++queue->count;
    return TRUE;
}

static __inline BOOLEAN app_runos_addon_wddm_retire(app_runos_addon_wddm_queue *queue, ULONG serial)
{
    if (!queue->count || serial != queue->transfers + 1u) return FALSE;
    queue->transfers = serial;
    queue->completed = queue->entries[queue->head].fence;
    if (++queue->head == queue->limit) queue->head = 0;
    --queue->count;
    return TRUE;
}

/* Finish the single in-flight DMA buffer. Later entries never reach BAR3. */
static BOOLEAN app_runos_addon_wddm_request_preempt(app_runos_addon_wddm_queue *queue, ULONG id)
{
    if (queue->preempting) return FALSE;
    queue->preemption = id;
    queue->preempting = TRUE;
    if (queue->count) queue->count = 1;
    return TRUE;
}
