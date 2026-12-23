#include "pc_interface.h"
#include "x86-nxvm/board-base/plan_topology_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "x86-nxvm/chips/rtc146818/rtc146818_interface.h"
#include "ata.h"
#include "media_interface.h"
#include "x86-nxvm/board-base/floppy_interface.h"
#include "profile_interface.h"
#include "video.h"

#define RTC_HZ 32768u

static lib_u8 packed_bcd(lib_u16 value)
{
    return (lib_u8)((value / 10u) * 16u + value % 10u);
}

static void configure_kit(x86_nxvm_board_plan_topology *topology, x86_nxvm_board_media_registry *media)
{
    x86_nxvm_board_media_info info;
    x86_nxvm_board_media_result result;
    if (x86_nxvm_board_media_query(media, RUNOS_KIT_ID, &info, &result) != LIB_STATUS_OK) return;
    topology->fdc_drives = (x86_nxvm_board_fdc_drive_bindings){
        .media_id = {RUNOS_KIT_ID}, .installed_mask = 1u, .double_sided_mask = 1u,
        .cylinder_count = {80u}, .channel = x86_nxvm_board_floppy_channel_get(X86_NXVM_BOARD_FLOPPY_35_1440K)
    };
    x86_nxvm_board_rtc_cmos_config *rtc = &topology->rtc_cmos;
    rtc->defaults[rtc->default_count++] = (x86_nxvm_board_rtc_default_byte){0x10u, 0x40u};
    rtc->defaults[rtc->default_count++] = (x86_nxvm_board_rtc_default_byte){0x14u, 0x07u};
}

static lib_status seed_clock(x86_nxvm_board_state *board, const runos_calendar *local)
{
    /* Preserve alarms and the power-on 24-hour BCD control registers. */
    lib_u8 rtc[X86_RTC_REG_D + 1u];
    lib_status status = x86_nxvm_board_capture_rtc(board, rtc, sizeof(rtc));
    if (status != LIB_STATUS_OK) return status;
    rtc[X86_RTC_SECOND] = packed_bcd(local->second);
    rtc[X86_RTC_MINUTE] = packed_bcd(local->minute);
    rtc[X86_RTC_HOUR] = packed_bcd(local->hour);
    rtc[X86_RTC_DAY_WEEK] = packed_bcd(local->weekday);
    rtc[X86_RTC_DAY_MONTH] = packed_bcd(local->day);
    rtc[X86_RTC_MONTH] = packed_bcd(local->month);
    rtc[X86_RTC_YEAR] = packed_bcd(local->year % 100u);
    return x86_nxvm_board_restore_rtc(board, rtc, sizeof(rtc));
}

lib_status runos_pc_create(x86_core_machine **out, x86_nxvm_board_state **board,
    x86_nxvm_board_media_registry *media, lib_u32 sectors, const runos_calendar *local,
    runos_power *power, x86_nxvm_board_pic_irq_source **optical_irq)
{
    /* CMOS advertises 640 KiB conventional RAM, the
     * saturated legacy KiB counts and 64 KiB blocks beyond 16 MiB. */
    x86_nxvm_board_plan_topology topology = {
        .display_present = LIB_TRUE,
        .display = runos_video,
        /* Port B and PIT/speaker wiring only, without RAM parity monitoring. */
        .planar_parity_present = LIB_TRUE,
        .planar_parity = {.port = X86_NXVM_BOARD_PC_AT_PORT_B},
        /* Legacy ISA PnP probes DOR even without a floppy drive. The SMC
         * controller has fixed READY inputs and reports reset on IRQ6. */
        .fdc_present = media != LIB_NULL,
        .fdc = {
            .dor_port = 0x3f2u, .status_port = 0x3f4u, .data_port = 0x3f5u,
            .direction_port = 0x3f7u, .control_port = 0x3f7u,
            .irq = RUNOS_FDC_IRQ, .dma_channel = RUNOS_FDC_DMA,
            .ready_mask = 0x0fu, .dor_readable = LIB_TRUE,
            .model = X86_FDC_MODEL_SMC_FDC37C665IR,
            .clock_ticks_per_second = RUNOS_TICKS_PER_SECOND
        },
        .dma_present = LIB_TRUE,
        .dma = {
            .fdc_channel = media ? RUNOS_FDC_DMA : X86_NXVM_BOARD_DMA_FDC_CHANNEL_UNBOUND,
            .controller_count = X86_NXVM_BOARD_DMA_CONTROLLER_COUNT,
            .cascade_channel = RUNOS_DMA_CASCADE,
            .refresh_disconnected = LIB_TRUE
        },
        .rtc_cmos_present = LIB_TRUE,
        .rtc_cmos = {
            .index_port = 0x70u, .data_port = 0x71u, .irq = 8u, .nmi_mask_bit = 0x80u,
            .ticks_per_second = RTC_HZ,
            .extended_registers = LIB_TRUE,
            .defaults = {
                {X86_NXVM_BOARD_RTC_BASEMEM_LSB, 0x80u},
                {X86_NXVM_BOARD_RTC_BASEMEM_MSB, 0x02u},
                {X86_NXVM_BOARD_RTC_EXTMEM_LSB, 0xffu},
                {X86_NXVM_BOARD_RTC_EXTMEM_MSB, 0xffu},
                {0x30u, 0xffu}, {0x31u, 0xffu},
                {0x32u, packed_bcd(local->year / 100u)},
                {0x34u, (lib_u8)RUNOS_CMOS_ABOVE_16M},
                {0x35u, (lib_u8)(RUNOS_CMOS_ABOVE_16M >> 8)}
            },
            .default_count = 9u,
            .derive_configuration_checksum = LIB_TRUE
        }
    };
    if (media) {
        runos_ata_configure(&topology, sectors);
        configure_kit(&topology, media);
    }
    const lib_u32 hz = (lib_u32)runos_profile.time_axis.ticks_per_second;
    const x86_nxvm_board_config config = {
        .memory_bytes = runos_profile.memory_bytes,
        .retirement_time_contract = runos_profile.retirement_time_contract,
        .required_capabilities = runos_profile.required_capabilities |
            X86_CORE_MACHINE_CAP_LOCAL_APIC,
        .service_reset = runos_profile.service_reset,
        .protected_data_reload_policy = runos_profile.protected_data_reload_policy,
        .time_axis = runos_profile.time_axis,
        .clock_plan = {
            .vadp = {RUNOS_VIDEO_DOT_HZ, hz, 0u},
            .pit = {1193182u, hz, 0u}, .rtc = {RTC_HZ, hz, 0u},
            .dma = {4772728u, hz, 0u}, .kbc = {1000000u, hz, 0u}
        },
        .pic_topology = X86_NXVM_BOARD_PIC_TOPOLOGY_CASCADED,
        .dma_controller_count = X86_NXVM_BOARD_DMA_CONTROLLER_COUNT,
        /* Space consecutive scan bytes on the 1 MHz controller clock. */
        .kbc_serial_delivery_ticks = 1000u,
        .keyboard_topology = X86_NXVM_BOARD_KEYBOARD_TOPOLOGY_8042,
        .display_topology = X86_NXVM_BOARD_DISPLAY_TOPOLOGY_VADP,
        /* The App supplies the reset alias when mapping its firmware. */
        .system_facade = X86_NXVM_BOARD_SYSTEM_FACADE_NONE,
        .system_control_port_present = LIB_TRUE,
        .a20_wrap_policy = X86_NXVM_BOARD_A20_WRAP_FIRST_TO_SECOND_MIB
    };
    x86_nxvm_board_plan *plan;
    *board = LIB_NULL;
    *out = LIB_NULL;
    lib_status status = x86_nxvm_board_plan_create(&config, &plan);
    if (status != LIB_STATUS_OK) return status;
    status = x86_nxvm_board_plan_set_topology(plan, &topology);
    runos_profile_inputs inputs = {power, optical_irq};
    if (status == LIB_STATUS_OK && (power || optical_irq))
        status = x86_nxvm_board_plan_bind_profile_factory(plan, runos_profile_bind, &inputs);
    if (status == LIB_STATUS_OK && media) status = runos_ata_attach(plan, media);
    if (status == LIB_STATUS_OK) status = x86_nxvm_board_create_from_plan(plan, out, board);
    x86_nxvm_board_plan_destroy(plan);
    if (status == LIB_STATUS_OK) status = seed_clock(*board, local);
    return status;
}

/* The reset control register shares the PCI configuration address range.
 * Only a byte system-reset command ends the current Machine generation. */
static lib_status reset_control(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    (void)port;
    if (bytes != 1u || !(value & 4u)) return LIB_STATUS_OK;
    if (!(value & 2u)) {
        x86_core_machine_signal_processor_reset(owner);
        return LIB_STATUS_OK;
    }
    return x86_core_machine_request_stop(owner);
}

lib_status runos_pc_install_reset_control(x86_core_machine *core)
{
    const x86_core_machine_port_route route = {
        .address = 0xcf9u, .write = reset_control, .owner = core
    };
    return x86_core_machine_install_port_routes(core, &route, 1u);
}
