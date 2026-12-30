C_ASSERT(sizeof(dll_runos_board_packet) == 36);

/* Serialized with the adapter ISR. Each slot names a KMD-owned DMA
 * buffer. Only issued slots are owned by hardware. */
typedef struct dll_runos_addon_wddm_submission {
    ULONG physical, fence, packets;
} dll_runos_addon_wddm_submission;

typedef struct dll_runos_addon_wddm_queue {
    dll_runos_addon_wddm_submission *entries;
    UINT limit, head, count, transfers, issued;
    ULONG completed, preemption;
    BOOLEAN preempting;
} dll_runos_addon_wddm_queue;

/* A reset cancels outstanding transfers, never advances a Windows fence.
 * The board's transfer counter restarts at zero on negotiation. */
static VOID dll_runos_addon_wddm_cancel(dll_runos_addon_wddm_queue *queue)
{
    queue->preempting = FALSE;
    queue->head = queue->count = queue->issued = queue->transfers = 0;
}

static NTSTATUS dll_runos_addon_wddm_reserve(dll_runos_addon_wddm_queue *queue, UINT required)
{
    const SIZE_T bytes = sizeof(*queue->entries);
    if (!required || required > MAXULONG / bytes) return STATUS_INVALID_PARAMETER;
    queue->entries = ExAllocatePoolWithTag(NonPagedPool, required * bytes, 'QBVR');
    if (!queue->entries) return STATUS_INSUFFICIENT_RESOURCES;
    dll_runos_addon_wddm_cancel(queue);
    queue->limit = required;
    queue->completed = 0;
    return STATUS_SUCCESS;
}

static VOID dll_runos_addon_wddm_release(dll_runos_addon_wddm_queue *queue)
{
    if (queue->entries) ExFreePoolWithTag(queue->entries, 'QBVR');
    RtlZeroMemory(queue, sizeof(*queue));
}

static __inline BOOLEAN dll_runos_addon_wddm_enqueue(dll_runos_addon_wddm_queue *queue,
    dll_runos_addon_wddm_submission entry)
{
    UINT tail;
    if (queue->preempting || queue->count == queue->limit) return FALSE;
    tail = queue->head + queue->count;
    if (tail >= queue->limit) tail -= queue->limit;
    queue->entries[tail] = entry;
    ++queue->count;
    return TRUE;
}

static __inline BOOLEAN dll_runos_addon_wddm_retire(dll_runos_addon_wddm_queue *queue, ULONG serial)
{
    if (!queue->count || serial != queue->transfers + 1u) return FALSE;
    queue->transfers = serial;
    queue->completed = queue->entries[queue->head].fence;
    if (++queue->head == queue->limit) queue->head = 0;
    if (queue->issued) --queue->issued;
    --queue->count;
    return TRUE;
}

/* Drain posted buffers only. Cancel the unissued tail. */
static BOOLEAN dll_runos_addon_wddm_request_preempt(dll_runos_addon_wddm_queue *queue, ULONG id)
{
    if (queue->preempting) return FALSE;
    queue->preemption = id;
    queue->preempting = TRUE;
    if (queue->count) queue->count = queue->issued ? queue->issued : 1;
    return TRUE;
}
