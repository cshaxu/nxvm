#include "lib/types/memory_interface.h"
#include "ata.h"
#include "ibmpc-hardware/board-base/plan_topology_interface.h"
#include "resources_interface.h"

ibmpc_hardware_board_base_media_geometry dll_runos_board_ata_geometry(lib_u32 sectors)
{
    /* CHS describes whole cylinders only. LBA retains the full extent. */
    const lib_u32 spt = sectors < 63u ? sectors : 63u;
    const lib_u32 tracks = sectors / spt;
    const lib_u32 heads = tracks < 16u ? tracks : 16u;
    const lib_u32 cylinders = tracks / heads;
    return (ibmpc_hardware_board_base_media_geometry) {
        .logical_sector_count = sectors,
        .bytes_per_sector = 512u,
        .cylinders = cylinders > LIB_UINT16_MAX ? LIB_UINT16_MAX : cylinders,
        .heads = heads,
        .sectors_per_track = spt
    };
}

void dll_runos_board_ata_configure(ibmpc_hardware_board_base_plan_topology *topology, lib_u32 sectors)
{
    ibmpc_hardware_board_base_rtc_cmos_config *rtc = &topology->rtc_cmos;
    const ibmpc_hardware_board_base_media_geometry geometry = dll_runos_board_ata_geometry(sectors);
    const lib_u8 low = (lib_u8)geometry.cylinders;
    const lib_u8 high = (lib_u8)(geometry.cylinders >> 8);
    /* AT type 47, no write precompensation, landing zone after last cylinder. */
    const ibmpc_hardware_board_base_rtc_default_byte defaults[] = {
        {IBMPC_HARDWARE_BOARD_BASE_RTC_TYPE_DISK_FIXED, 0xf0u},
        {IBMPC_HARDWARE_BOARD_BASE_RTC_TYPE_DISK_FIXED_EXTENDED_0, 47u},
        {0x1bu, low}, {0x1cu, high}, {0x1du, (lib_u8)geometry.heads},
        {0x1eu, 0xffu}, {0x1fu, 0xffu},
        {0x20u, geometry.heads > 8u ? 0xc8u : 0xc0u},
        {0x21u, low}, {0x22u, high}, {0x23u, (lib_u8)geometry.sectors_per_track},
        /* SeaBIOS CMOS translation for the primary master. */
        {0x39u, geometry.cylinders > 1024u ? 1u : 0u}
    };
    lib_memory_copy(&rtc->defaults[rtc->default_count], defaults, sizeof(defaults));
    rtc->default_count += sizeof(defaults) / sizeof(defaults[0]);
}

lib_status dll_runos_board_ata_attach(ibmpc_hardware_board_base_plan *plan, ibmpc_hardware_board_base_media_registry *registry)
{
    static const ibmpc_hardware_board_base_hdc_config hdc = {
        .protocol = IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
        .irq = DLL_RUNOS_BOARD_ATA_IRQ,
        /* Allow 100 us between PIO sectors. Immediate completion caused
         * SP2 Setup to exhaust the system volume with empty logs. */
        .service.next_sector_ticks = DLL_RUNOS_BOARD_TICKS_PER_SECOND / 10000u,
        .service.immediate_polled_read = LIB_TRUE,
        .bus.task_file = {IBMPC_HARDWARE_BOARD_BASE_HDC_PRIMARY_PORTS, .lba28_supported = LIB_TRUE, .ata_dma = LIB_TRUE,
            .lba48_supported = LIB_TRUE}
    };
    lib_status status = ibmpc_hardware_board_base_plan_bind_media_registry(plan, registry);
    if (status != LIB_STATUS_OK) return status;
    return ibmpc_hardware_board_base_plan_configure_hdc(plan, DLL_RUNOS_BOARD_ATA_MEDIA_ID,
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, &hdc);
}
