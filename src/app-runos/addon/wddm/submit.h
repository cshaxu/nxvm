typedef struct app_runos_addon_wddm_submit_args {
    app_runos_addon_wddm_adapter *adapter;
    app_runos_addon_wddm_submission item;
} app_runos_addon_wddm_submit_args;

static VOID app_runos_addon_wddm_kick(app_runos_addon_wddm_adapter *adapter)
{
    app_runos_addon_wddm_queue *queue = &adapter->queue;
    while (queue->issued < queue->count && queue->issued < adapter->queue_depth) {
        const app_runos_addon_wddm_submission *item = &queue->entries[(queue->head + queue->issued) % queue->limit];
        const ULONG count = queue->issued ? APP_RUNOS_BOARD_NEXT_COUNT : APP_RUNOS_BOARD_PACKET_COUNT;
        const ULONG submit = queue->issued ? APP_RUNOS_BOARD_NEXT_SUBMIT : APP_RUNOS_BOARD_SUBMIT;
        WRITE_REGISTER_ULONG(adapter->control + count, item->packets);
        WRITE_REGISTER_ULONG(adapter->control + submit, item->physical);
        ++queue->issued;
    }
}

static BOOLEAN app_runos_addon_wddm_submit_locked(PVOID context)
{
    app_runos_addon_wddm_submit_args *args = context;
    app_runos_addon_wddm_adapter *adapter = args->adapter;
    if (!app_runos_addon_wddm_enqueue(&adapter->queue, args->item)) return FALSE;
    app_runos_addon_wddm_kick(adapter);
    return TRUE;
}

static NTSTATUS app_runos_addon_wddm_submit(HANDLE context, const DXGKARG_SUBMITCOMMAND *args)
{
    app_runos_addon_wddm_adapter *adapter = context;
    app_runos_addon_wddm_submit_args submit;
    UINT begin = args->DmaBufferSubmissionStartOffset;
    UINT end = args->DmaBufferSubmissionEndOffset;
    ULONG base = args->DmaBufferPhysicalAddress.LowPart;
    BOOLEAN accepted;
    NTSTATUS status;
    if (args->Flags.Flip ||
        args->Flags.NullRendering || args->DmaBufferSegmentId || args->DmaBufferPhysicalAddress.HighPart)
        return STATUS_NOT_SUPPORTED;
    if (begin > end || (begin == end && !args->Flags.Paging) ||
        end > args->DmaBufferSize || end > adapter->dma_bytes || (end && end - 1u > MAXULONG - base) ||
        (end - begin) % sizeof(app_runos_board_packet)) return STATUS_INVALID_PARAMETER;
    submit.adapter = adapter;
    submit.item.physical = base + begin;
    submit.item.packets = (end - begin) / sizeof(app_runos_board_packet);
    submit.item.fence = args->SubmissionFenceId;
    status = adapter->kernel.DxgkCbSynchronizeExecution(adapter->kernel.DeviceHandle,
        app_runos_addon_wddm_submit_locked, &submit, 0, &accepted);
    if (!NT_SUCCESS(status)) return status;
    return accepted ? STATUS_SUCCESS : STATUS_DEVICE_BUSY;
}

static VOID app_runos_addon_wddm_notify_preempt(app_runos_addon_wddm_adapter *adapter)
{
    DXGKARGCB_NOTIFY_INTERRUPT_DATA event = {0};
    event.InterruptType = DXGK_INTERRUPT_DMA_PREEMPTED;
    event.DmaPreempted.PreemptionFenceId = adapter->queue.preemption;
    event.DmaPreempted.LastCompletedFenceId = adapter->queue.completed;
    adapter->queue.preempting = FALSE;
    adapter->kernel.DxgkCbNotifyInterrupt(adapter->kernel.DeviceHandle, &event);
}

static BOOLEAN app_runos_addon_wddm_preempt_locked(PVOID context)
{
    app_runos_addon_wddm_submit_args *args = context;
    app_runos_addon_wddm_adapter *adapter = args->adapter;
    if (!app_runos_addon_wddm_request_preempt(&adapter->queue, args->item.fence)) return FALSE;
    if (!adapter->queue.count) {
        app_runos_addon_wddm_notify_preempt(adapter);
        adapter->kernel.DxgkCbQueueDpc(adapter->kernel.DeviceHandle);
    }
    return TRUE;
}

static NTSTATUS app_runos_addon_wddm_preempt(HANDLE context, const DXGKARG_PREEMPTCOMMAND *request)
{
    app_runos_addon_wddm_adapter *adapter = context;
    app_runos_addon_wddm_submit_args args;
    BOOLEAN accepted;
    NTSTATUS status;
    if (request->NodeOrdinal || request->EngineOrdinal) return STATUS_INVALID_PARAMETER;
    args.adapter = adapter;
    args.item.fence = request->PreemptionFenceId;
    status = adapter->kernel.DxgkCbSynchronizeExecution(adapter->kernel.DeviceHandle,
        app_runos_addon_wddm_preempt_locked, &args, 0, &accepted);
    if (!NT_SUCCESS(status)) return status;
    return accepted ? STATUS_SUCCESS : STATUS_DEVICE_BUSY;
}
