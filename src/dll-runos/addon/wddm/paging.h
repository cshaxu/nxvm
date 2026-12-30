static NTSTATUS dll_runos_addon_wddm_transfer(const dll_runos_addon_wddm_adapter *adapter,
    DXGKARG_BUILDPAGINGBUFFER *args, dll_runos_board_packet *packet)
{
    MDL *mdl;
    const PFN_NUMBER *pages;
    ULONG progress = args->MultipassOffset;
    ULONG length, offset;
    LARGE_INTEGER vram;
    if (!args->Transfer.Source.SegmentId && args->Transfer.Destination.SegmentId == 1) {
        packet->operation = DLL_RUNOS_BOARD_UPLOAD;
        mdl = args->Transfer.Source.pMdl;
        vram = args->Transfer.Destination.SegmentAddress;
    } else if (args->Transfer.Source.SegmentId == 1 && !args->Transfer.Destination.SegmentId) {
        packet->operation = DLL_RUNOS_BOARD_READBACK;
        mdl = args->Transfer.Destination.pMdl;
        vram = args->Transfer.Source.SegmentAddress;
    } else return STATUS_NOT_SUPPORTED;
    length = args->Transfer.TransferSize;
    if (!mdl || !length || progress >= length || (progress & (PAGE_SIZE - 1)) ||
        MmGetMdlByteOffset(mdl) || length > MmGetMdlByteCount(mdl) ||
        args->Transfer.MdlOffset > (MmGetMdlByteCount(mdl) - length) / PAGE_SIZE)
        return STATUS_INVALID_PARAMETER;
    offset = vram.LowPart;
    if (vram.HighPart || offset >= adapter->capacity ||
        args->Transfer.TransferOffset > adapter->capacity - offset ||
        length > adapter->capacity - offset - args->Transfer.TransferOffset)
        return STATUS_INVALID_PARAMETER;
    pages = MmGetMdlPfnArray(mdl) + args->Transfer.MdlOffset + progress / PAGE_SIZE;
    if (*pages > (MAXULONG >> PAGE_SHIFT)) return STATUS_NOT_SUPPORTED;
    packet->source = *pages << PAGE_SHIFT;
    packet->offset = offset + args->Transfer.TransferOffset + progress;
    packet->bytes = min(length - progress, PAGE_SIZE);
    while (packet->bytes < length - progress) {
        ULONG next = packet->bytes / PAGE_SIZE;
        if (pages[next] != *pages + next || pages[next] > (MAXULONG >> PAGE_SHIFT)) break;
        packet->bytes += min(length - progress - packet->bytes, PAGE_SIZE);
    }
    if (progress + packet->bytes == length) return STATUS_SUCCESS;
    args->MultipassOffset = progress + packet->bytes;
    return STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER;
}

static NTSTATUS dll_runos_addon_wddm_paging(HANDLE context, DXGKARG_BUILDPAGINGBUFFER *args)
{
    const dll_runos_addon_wddm_adapter *adapter = context;
    dll_runos_board_packet packet = {DLL_RUNOS_BOARD_PROTOCOL, sizeof(packet)};
    NTSTATUS status = STATUS_SUCCESS;
    /* Linear surfaces own no compression tags or cached host copies.
     * Discard drops contents, not the allocation or its queued fence. */
    if (args->Operation == DXGK_OPERATION_DISCARD_CONTENT)
        return args->DiscardContent.SegmentId == 1 ? STATUS_SUCCESS : STATUS_NOT_SUPPORTED;
    if (args->DmaSize < sizeof(packet)) return STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER;
    do {
        switch (args->Operation) {
        case DXGK_OPERATION_TRANSFER:
            status = dll_runos_addon_wddm_transfer(adapter, args, &packet);
            if (!NT_SUCCESS(status) && status != STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER) return status;
            break;
        case DXGK_OPERATION_FILL:
            if (args->Fill.Destination.SegmentId != 1) return STATUS_NOT_SUPPORTED;
            packet.operation = DLL_RUNOS_BOARD_FILL;
            packet.offset = args->Fill.Destination.SegmentAddress.LowPart;
            packet.source = args->Fill.FillPattern;
            packet.bytes = args->Fill.FillSize;
            if (args->Fill.Destination.SegmentAddress.HighPart || !packet.bytes ||
                ((packet.offset | packet.bytes) & 3u) || packet.offset >= adapter->capacity ||
                packet.bytes > adapter->capacity - packet.offset) return STATUS_INVALID_PARAMETER;
            break;
        default:
            return STATUS_NOT_SUPPORTED;
        }
        RtlCopyMemory(args->pDmaBuffer, &packet, sizeof(packet));
        args->pDmaBuffer = (PUCHAR)args->pDmaBuffer + sizeof(packet);
        args->DmaSize -= sizeof(packet);
    } while (status == STATUS_GRAPHICS_INSUFFICIENT_DMA_BUFFER && args->DmaSize >= sizeof(packet));
    return status;
}
