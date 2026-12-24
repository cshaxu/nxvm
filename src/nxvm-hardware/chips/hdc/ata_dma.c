#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/hdc/hdc.h"

static lib_status nxvm_hardware_chips_hdc_dma_media(nxvm_hardware_chips_hdc_device *hdc, lib_u8 *data, lib_bool read)
{
    const lib_size size = sizeof(hdc->data.record.data);
    while (hdc->data.sectors_remaining) {
        if (read) {
            if (!nxvm_hardware_chips_hdc_load_sector(hdc)) return LIB_STATUS_IO_ERROR;
            lib_memory_copy(data, hdc->data.record.data, size);
        } else {
            lib_memory_copy(hdc->data.record.data, data, size);
            if (!nxvm_hardware_chips_hdc_store_sector(hdc)) return LIB_STATUS_IO_ERROR;
        }
        data += size;
        nxvm_hardware_chips_hdc_complete_data_sector(hdc);
        if (hdc->data.sectors_remaining && !nxvm_hardware_chips_hdc_advance_sector(hdc))
            return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_chips_hdc_service_ata_dma(nxvm_hardware_chips_hdc_device *hdc, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced)
{
    if (!hdc || !staging || !transfer || !serviced) return LIB_STATUS_INVALID_ARGUMENT;
    *serviced = hdc->data.phase == NXVM_HARDWARE_CHIPS_HDC_PHASE_ATA_DMA;
    if (!*serviced) return LIB_STATUS_OK;

    const lib_bool read = hdc->data.last_command == NXVM_HARDWARE_CHIPS_HDC_COMMAND_READ_DMA ||
        hdc->data.last_command == 0x25u;
    const lib_u32 bytes = (lib_u32)hdc->data.sectors_remaining * 512u;
    lib_status status = bytes <= capacity ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
    if (status == LIB_STATUS_OK && !read)
        status = transfer(context, LIB_FALSE, staging, bytes);
    if (status == LIB_STATUS_OK) {
        status = nxvm_hardware_chips_hdc_dma_media(hdc, staging, read);
        if (status != LIB_STATUS_OK) return status; /* Media failure already raised IRQ. */
        if (read) status = transfer(context, LIB_TRUE, staging, bytes);
    }
    if (status == LIB_STATUS_OK) nxvm_hardware_chips_hdc_complete(hdc, LIB_TRUE);
    else nxvm_hardware_chips_hdc_fail(hdc, NXVM_HARDWARE_CHIPS_HDC_ERROR_ABORT);
    return status;
}
