C_ASSERT(sizeof(app_runos_board_packet) == 36);

/* Read the transfer serial before ACK can promote a posted submission. */
static ULONG app_runos_addon_wddm_read_irq(PULONG control, BOOLEAN snapshot, PULONG serial)
{
    ULONG causes;
    if (snapshot) {
        ULONG value = READ_REGISTER_ULONG(control + APP_RUNOS_BOARD_IRQ_SNAPSHOT);
        causes = value & APP_RUNOS_BOARD_IRQ_CAUSES;
        *serial = (value >> APP_RUNOS_BOARD_SERIAL_SHIFT) & APP_RUNOS_BOARD_SERIAL_MAX;
    } else {
        causes = READ_REGISTER_ULONG(control + APP_RUNOS_BOARD_PENDING) &
            READ_REGISTER_ULONG(control + APP_RUNOS_BOARD_MASK);
        *serial = 0;
    }
    if ((causes & APP_RUNOS_BOARD_COMPLETE) && !*serial)
        *serial = READ_REGISTER_ULONG(control + APP_RUNOS_BOARD_FENCE);
    return causes;
}

/* Serialized with the adapter ISR. Each slot names a KMD-owned DMA
 * buffer. Only issued slots are owned by hardware. */
typedef struct app_runos_addon_wddm_submission {
    ULONG physical, fence, packets;
} app_runos_addon_wddm_submission;

static VOID app_runos_addon_wddm_issue(PULONG control, const app_runos_addon_wddm_submission *item,
    BOOLEAN packed, BOOLEAN next)
{
    if (packed && !(item->physical & APP_RUNOS_BOARD_PACKET_MASK) && item->packets <= APP_RUNOS_BOARD_PACKET_MASK) {
        ULONG reg = next ? APP_RUNOS_BOARD_PACKED_NEXT : APP_RUNOS_BOARD_PACKED_SUBMIT;
        WRITE_REGISTER_ULONG(control + reg, item->physical | item->packets);
    } else {
        ULONG count = next ? APP_RUNOS_BOARD_NEXT_COUNT : APP_RUNOS_BOARD_PACKET_COUNT;
        ULONG submit = next ? APP_RUNOS_BOARD_NEXT_SUBMIT : APP_RUNOS_BOARD_SUBMIT;
        WRITE_REGISTER_ULONG(control + count, item->packets);
        WRITE_REGISTER_ULONG(control + submit, item->physical);
    }
}

typedef struct app_runos_addon_wddm_queue {
    app_runos_addon_wddm_submission *entries;
    UINT limit, head, count, transfers, issued;
    ULONG completed, preemption;
    BOOLEAN preempting;
} app_runos_addon_wddm_queue;

/* A reset cancels outstanding transfers, never advances a Windows fence.
 * The board's transfer counter restarts at zero on negotiation. */
static VOID app_runos_addon_wddm_cancel(app_runos_addon_wddm_queue *queue)
{
    queue->preempting = FALSE;
    queue->head = queue->count = queue->issued = queue->transfers = 0;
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
    if (queue->issued) --queue->issued;
    --queue->count;
    return TRUE;
}

/* Drain posted buffers only. Cancel the unissued tail. */
static BOOLEAN app_runos_addon_wddm_request_preempt(app_runos_addon_wddm_queue *queue, ULONG id)
{
    if (queue->preempting) return FALSE;
    queue->preemption = id;
    queue->preempting = TRUE;
    if (queue->count) queue->count = queue->issued ? queue->issued : 1;
    return TRUE;
}
