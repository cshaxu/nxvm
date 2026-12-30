#include "lib/types/memory_interface.h"
#include "pc_interface.h"
#include "ibmpc-hardware/board-base/plan_topology_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "ibmpc-hardware/chips/rtc146818/rtc146818_interface.h"
#include "ata.h"
#include "media_interface.h"
#include "ibmpc-hardware/board-base/floppy_interface.h"
#include "profile_interface.h"
#include "video.h"

#define DLL_RUNOS_BOARD_RTC_HZ 32768u

static lib_u8 dll_runos_board_packed_bcd(lib_u16 value)
{
    return (lib_u8)((value / 10u) * 16u + value % 10u);
}

static void dll_runos_board_configure_kit(ibmpc_hardware_board_base_plan_topology *topology, ibmpc_hardware_board_base_media_registry *media)
{
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result;
    if (ibmpc_hardware_board_base_media_query(media, DLL_RUNOS_BOARD_KIT_ID, &info, &result) != LIB_STATUS_OK) return;
    topology->fdc_drives = (ibmpc_hardware_board_base_fdc_drive_bindings){
        .media_id = {DLL_RUNOS_BOARD_KIT_ID}, .installed_mask = 1u, .double_sided_mask = 1u,
        .cylinder_count = {80u}, .channel = ibmpc_hardware_board_base_floppy_channel_get(IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K)
    };
    ibmpc_hardware_board_base_rtc_cmos_config *rtc = &topology->rtc_cmos;
    rtc->defaults[rtc->default_count++] = (ibmpc_hardware_board_base_rtc_default_byte){0x10u, 0x40u};
    rtc->defaults[rtc->default_count++] = (ibmpc_hardware_board_base_rtc_default_byte){0x14u, 0x07u};
}

static lib_status dll_runos_board_seed_clock(ibmpc_hardware_board_base_state *board, const dll_runos_board_calendar *local)
{
    /* Preserve alarms and the power-on 24-hour BCD control registers. */
    lib_u8 rtc[IBMPC_HARDWARE_CHIPS_RTC146818_REG_D + 1u];
    lib_status status = ibmpc_hardware_board_base_capture_rtc(board, rtc, sizeof(rtc));
    if (status != LIB_STATUS_OK) return status;
    rtc[IBMPC_HARDWARE_CHIPS_RTC146818_SECOND] = dll_runos_board_packed_bcd(local->second);
    rtc[IBMPC_HARDWARE_CHIPS_RTC146818_MINUTE] = dll_runos_board_packed_bcd(local->minute);
    rtc[IBMPC_HARDWARE_CHIPS_RTC146818_HOUR] = dll_runos_board_packed_bcd(local->hour);
    rtc[IBMPC_HARDWARE_CHIPS_RTC146818_DAY_WEEK] = dll_runos_board_packed_bcd(local->weekday);
    rtc[IBMPC_HARDWARE_CHIPS_RTC146818_DAY_MONTH] = dll_runos_board_packed_bcd(local->day);
    rtc[IBMPC_HARDWARE_CHIPS_RTC146818_MONTH] = dll_runos_board_packed_bcd(local->month);
    rtc[IBMPC_HARDWARE_CHIPS_RTC146818_YEAR] = dll_runos_board_packed_bcd(local->year % 100u);
    return ibmpc_hardware_board_base_restore_rtc(board, rtc, sizeof(rtc));
}

lib_status dll_runos_board_pc_create(x86_core_base_machine_context **out, ibmpc_hardware_board_base_state **board,
    ibmpc_hardware_board_base_media_registry *media, lib_u32 sectors, lib_u32 memory_bytes,
    const dll_runos_board_calendar *local, const lib_u8 *font,
    dll_runos_board_power *power, ibmpc_hardware_board_base_pic_irq_source **optical_irq)
{
    const lib_u32 high_blocks = (memory_bytes - 0x1000000u) >> 16;
    /* CMOS advertises 640 KiB conventional RAM, the
     * saturated legacy KiB counts and 64 KiB blocks beyond 16 MiB. */
    ibmpc_hardware_board_base_plan_topology topology = {
        .display_present = LIB_TRUE,
        .display = dll_runos_board_video,
        /* Port B and PIT/speaker wiring only, without RAM parity monitoring. */
        .planar_parity_present = LIB_TRUE,
        .planar_parity = {.port = IBMPC_HARDWARE_BOARD_BASE_PC_AT_PORT_B},
        /* Legacy ISA PnP probes DOR even without a floppy drive. The SMC
         * controller has fixed READY inputs and reports reset on IRQ6. */
        .fdc_present = media != LIB_NULL,
        .fdc = {
            .dor_port = 0x3f2u, .status_port = 0x3f4u, .data_port = 0x3f5u,
            .direction_port = 0x3f7u, .control_port = 0x3f7u,
            .irq = DLL_RUNOS_BOARD_FDC_IRQ, .dma_channel = DLL_RUNOS_BOARD_FDC_DMA,
            .ready_mask = 0x0fu, .dor_readable = LIB_TRUE,
            .model = IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR,
            .clock_ticks_per_second = DLL_RUNOS_BOARD_TICKS_PER_SECOND
        },
        .dma_present = LIB_TRUE,
        .dma = {
            .fdc_channel = media ? DLL_RUNOS_BOARD_FDC_DMA : IBMPC_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND,
            .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
            .cascade_channel = DLL_RUNOS_BOARD_DMA_CASCADE,
            .refresh_disconnected = LIB_TRUE
        },
        .rtc_cmos_present = LIB_TRUE,
        .rtc_cmos = {
            .index_port = 0x70u, .data_port = 0x71u, .irq = 8u, .nmi_mask_bit = 0x80u,
            .ticks_per_second = DLL_RUNOS_BOARD_RTC_HZ,
            .extended_registers = LIB_TRUE,
            .defaults = {
                {IBMPC_HARDWARE_BOARD_BASE_RTC_BASEMEM_LSB, 0x80u},
                {IBMPC_HARDWARE_BOARD_BASE_RTC_BASEMEM_MSB, 0x02u},
                {IBMPC_HARDWARE_BOARD_BASE_RTC_EXTMEM_LSB, 0xffu},
                {IBMPC_HARDWARE_BOARD_BASE_RTC_EXTMEM_MSB, 0xffu},
                {0x30u, 0xffu}, {0x31u, 0xffu},
                {0x32u, dll_runos_board_packed_bcd(local->year / 100u)},
                {0x34u, (lib_u8)high_blocks},
                {0x35u, (lib_u8)(high_blocks >> 8)}
            },
            .default_count = 9u,
            .derive_configuration_checksum = LIB_TRUE
        }
    };
    if (font) {
        topology.display.text_glyphs.present = LIB_TRUE;
        lib_memory_copy(topology.display.text_glyphs.bytes, font, sizeof(topology.display.text_glyphs.bytes));
    }
    if (media) {
        dll_runos_board_ata_configure(&topology, sectors);
        dll_runos_board_configure_kit(&topology, media);
    }
    const lib_u32 hz = (lib_u32)dll_runos_board_profile.time_axis.ticks_per_second;
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = memory_bytes,
        .retirement_time_contract = dll_runos_board_profile.retirement_time_contract,
        .required_capabilities = dll_runos_board_profile.required_capabilities |
            X86_CORE_BASE_MACHINE_CAP_LOCAL_APIC,
        .service_reset = dll_runos_board_profile.service_reset,
        .protected_data_reload_policy = dll_runos_board_profile.protected_data_reload_policy,
        .time_axis = dll_runos_board_profile.time_axis,
        .clock_plan = {
            .vadp = {DLL_RUNOS_BOARD_VIDEO_DOT_HZ, hz, 0u},
            .pit = {1193182u, hz, 0u}, .rtc = {DLL_RUNOS_BOARD_RTC_HZ, hz, 0u},
            .dma = {4772728u, hz, 0u}, .kbc = {1000000u, hz, 0u}
        },
        .pic_topology = IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED,
        .dma_controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        /* Space consecutive scan bytes on the 1 MHz controller clock. */
        .kbc_serial_delivery_ticks = 1000u,
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042,
        .display_topology = IBMPC_HARDWARE_BOARD_BASE_DISPLAY_TOPOLOGY_VADP,
        /* The App supplies the reset alias when mapping its firmware. */
        .system_facade = IBMPC_HARDWARE_BOARD_BASE_SYSTEM_FACADE_NONE,
        .system_control_port_present = LIB_TRUE,
        .a20_wrap_policy = IBMPC_HARDWARE_BOARD_BASE_A20_WRAP_FIRST_TO_SECOND_MIB
    };
    ibmpc_hardware_board_base_plan *plan;
    *board = LIB_NULL;
    *out = LIB_NULL;
    lib_status status = ibmpc_hardware_board_base_plan_create(&config, &plan);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_plan_set_topology(plan, &topology);
    dll_runos_board_profile_inputs inputs = {power, optical_irq};
    if (status == LIB_STATUS_OK && (power || optical_irq))
        status = ibmpc_hardware_board_base_plan_bind_profile_factory(plan, dll_runos_board_profile_bind, &inputs);
    if (status == LIB_STATUS_OK && media) status = dll_runos_board_ata_attach(plan, media);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_create_from_plan(plan, out, board);
    ibmpc_hardware_board_base_plan_destroy(plan);
    if (status == LIB_STATUS_OK) status = dll_runos_board_seed_clock(*board, local);
    return status;
}

/* The reset control register shares the PCI configuration address range.
 * Only a byte system-reset command ends the current Machine generation. */
static lib_status dll_runos_board_reset_control(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    (void)port;
    if (bytes != 1u || !(value & 4u)) return LIB_STATUS_OK;
    if (!(value & 2u)) {
        x86_core_base_machine_signal_processor_reset(owner);
        return LIB_STATUS_OK;
    }
    return x86_core_base_machine_request_stop(owner);
}

lib_status dll_runos_board_pc_install_reset_control(x86_core_base_machine_context *core)
{
    const x86_core_base_machine_port_route route = {
        .address = 0xcf9u, .write = dll_runos_board_reset_control, .owner = core
    };
    return x86_core_base_machine_install_port_routes(core, &route, 1u);
}
