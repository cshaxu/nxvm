#include "lib/types/memory_interface.h"
#include "app-myob300/ob300_board_interface.h"
#include "app-myob300/ob300_chipset.h"
#include "app-myob300/ob300_display.h"
#include "app-myob300/ob300_mouse.h"
#include "x86-core-base/machine/attachment_interface.h"
#include "x86-core-base/machine/memory_interface.h"

#define MYOB300_CPU_CLOCK_HZ 20000000u
#define MYOB300_RAM_BYTES 0x200000u
#define MYOB300_RAM_PROBE_LIMIT 0x800000u
#define MYOB300_PIT_INPUT_HZ 1193182u
#define MYOB300_RTC_INPUT_HZ 32768u
#define MYOB300_KBC_COMMAND_RESPONSE_TICKS 256u
#define MYOB300_REFRESH_HZ 64000u
#define MYOB300_REFRESH_TICKS ((MYOB300_CPU_CLOCK_HZ + MYOB300_REFRESH_HZ / 2u) / MYOB300_REFRESH_HZ)
#define MYOB300_SYSTEM_ROM_BASE 0x000f8000u
#define MYOB300_SYSTEM_ROM_RESET_ALIAS 0x00ff8000u
#define MYOB300_MANAGEMENT_WINDOW_BASE 0x00060000u
#define MYOB300_MANAGEMENT_MEMORY_BYTES 0x10000u
#define MYOB300_MANAGEMENT_HALF_AB_BYTES 0x10000u
#define MYOB300_POWER_CMOS_SELECT 0x08u
#define MYOB300_POWER_CMOS_BASE 0x40u
#define MYOB300_POWER_CMOS_END 0x7au
#define MYOB300_PANEL_DEFAULT_VSYNC_HZ 60u
#define MYOB300_PARALLEL_DATA_PORT 0x378u

typedef enum myob300_power_binding {
    MYOB300_POWER_BINDING_UP,
    MYOB300_POWER_BINDING_ORDINARY,
    MYOB300_POWER_BINDING_SWITCH
} myob300_power_binding;

struct myob300_board {
    lib_u8 management_memory[MYOB300_MANAGEMENT_MEMORY_BYTES];
    myob300_chipset chipset;
    void *allocation;
    myob300_power_binding power_binding;
    lib_u64 power_binding_source;
    lib_u8 power_cmos[MYOB300_POWER_CMOS_END - MYOB300_POWER_CMOS_BASE];
    myob300_mouse mouse;
    lib_u64 mouse_ticks;
    nxvm_hardware_chips_ct_vga_device *display;
    lib_u8 parallel_data;
};

const nxvm_hardware_board_base_config myob300_board_configuration = {
    .memory_bytes = MYOB300_RAM_BYTES,
    .cpu_profile = X86_CORE_BASE_CPU_PROFILE_AM386SXLV,
    .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
    .ticks_per_instruction = 1u,
    .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, MYOB300_CPU_CLOCK_HZ},
    .clock_plan = {
        .pit = {MYOB300_PIT_INPUT_HZ, MYOB300_CPU_CLOCK_HZ, 0u},
        .rtc = {MYOB300_RTC_INPUT_HZ, MYOB300_CPU_CLOCK_HZ, 0u}
    },
    .shared_pit_personality = NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254,
    .pic_topology = NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED,
    .dma_controller_count = NXVM_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
    .keyboard_topology = NXVM_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042,
    /* The internal keyboard fuse sense is high on input-port bit 2. */
    .kbc_input_port_configured = LIB_TRUE,
    .kbc_input_port = 0x84u,
    .kbc_retain_output_read = LIB_TRUE,
    /* L2: keep the self-test reply pending beyond POST's first data read. */
    .kbc_command_response_ticks = MYOB300_KBC_COMMAND_RESPONSE_TICKS,
    /* L2: model 11 serial bits per keyboard byte at a nominal 12.5 kHz. */
    .kbc_serial_delivery_ticks = MYOB300_CPU_CLOCK_HZ / 12500u * 11u,
    .display_topology = NXVM_HARDWARE_BOARD_BASE_DISPLAY_TOPOLOGY_NONE,
    .system_facade = NXVM_HARDWARE_BOARD_BASE_SYSTEM_FACADE_NONE,
    .system_control_port_present = LIB_TRUE
};

static void myob300_board_reset(void *owner, nxvm_hardware_board_base_reset_phase phase)
{
    myob300_board *board = owner;

    if (phase == NXVM_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES) {
        myob300_chipset_reset(&board->chipset);
        board->power_binding = MYOB300_POWER_BINDING_UP;
        myob300_mouse_reset(&board->mouse);
        board->mouse_ticks = 0u;
        nxvm_hardware_chips_ct_vga_reset(board->display);
        board->parallel_data = 0u;
        lib_memory_set(board->management_memory, 0, sizeof(board->management_memory));
    }
}

static lib_status myob300_board_firmware_configure(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    const myob300_board_setup *setup = owner;
    return myob300_card_map_firmware(&setup->common, firmware);
}

static lib_status myob300_board_firmware_reset(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    const myob300_board_setup *setup = owner;
    (void)firmware;
    if (setup == LIB_NULL || setup->profile == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    /* Complete the card's reset mapping before Core makes the guest runnable. */
    return myob300_card_sync_ranges(&setup->profile->chipset.card);
}

const x86_core_base_machine_firmware_provider myob300_board_firmware = {
    .configure = myob300_board_firmware_configure,
    .reset = myob300_board_firmware_reset
};

/* The onboard parallel connector exposes a readable SPP data latch. */
static lib_status myob300_board_parallel_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    const myob300_board *board = owner;

    (void)port;
    (void)tick;
    *out_value = board->parallel_data;
    return LIB_STATUS_OK;
}

static lib_status myob300_board_parallel_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    myob300_board *board = owner;

    (void)port;
    if (access_bytes != 1u) return LIB_STATUS_UNSUPPORTED;
    board->parallel_data = (lib_u8)value;
    return LIB_STATUS_OK;
}

static void myob300_board_management_active(void *owner, lib_bool active)
{
    myob300_board *board = owner;

    board->chipset.management_active = active;
}

static lib_u8 *myob300_board_rtc_cmos_override(void *owner, lib_u8 index)
{
    myob300_board *board = owner;
    const lib_size offset = (lib_size)index - MYOB300_POWER_CMOS_BASE;

    /* L2: System 1.0 selects the separate power records for both reads
     * and writes, then checks the ordinary extended CMOS unselected. */
    return (board->chipset.miscellaneous & MYOB300_POWER_CMOS_SELECT) != 0u &&
        offset < sizeof(board->power_cmos) ? &board->power_cmos[offset] : LIB_NULL;
}

static lib_size myob300_board_management_capacity(lib_u8 selection)
{
    return selection == 7u ? MYOB300_CHIPSET_AB_SHADOW_BYTES :
        selection >= 4u ? 0x10000u : 0x8000u;
}

static lib_status myob300_board_management_range(myob300_board *board, lib_u32 address,
    lib_u8 bytes, lib_u8 **mapping)
{
    const lib_u8 translation = MYOB300_CHIPSET_SMM_ENABLED | MYOB300_CHIPSET_SMM_TRANSLATED;
    const lib_u8 control = board->chipset.management_control;
    const lib_u8 selection = control & 7u;
    const lib_size capacity = myob300_board_management_capacity(selection);
    const lib_u32 window_end = MYOB300_MANAGEMENT_WINDOW_BASE + (lib_u32)capacity;
    const lib_u64 access_end = (lib_u64)address + bytes;

    if (bytes == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    if ((control & translation) != translation || address >= window_end ||
        access_end <= MYOB300_MANAGEMENT_WINDOW_BASE)
        return X86_CORE_BASE_MACHINE_SMM_ROUTE_ORDINARY;
    if (address < MYOB300_MANAGEMENT_WINDOW_BASE || access_end > window_end)
        return LIB_STATUS_UNSUPPORTED;
    /* SCAMP Table 40: SADS translates into the same onboard A/B DRAM
     * the firmware populates through the ordinary shadow controls. */
    switch (selection) {
    case 1u:
    case 4u:
    case 7u:
        *mapping = board->chipset.ab_shadow;
        break;
    case 2u:
    case 5u:
        *mapping = board->chipset.ab_shadow + MYOB300_MANAGEMENT_HALF_AB_BYTES;
        break;
    default:
        *mapping = board->management_memory;
        break;
    }
    *mapping += address - MYOB300_MANAGEMENT_WINDOW_BASE;
    return LIB_STATUS_OK;
}

static lib_status myob300_board_management_window(void *owner, lib_u32 base,
    lib_u8 **data, lib_size *bytes)
{
    myob300_board *board = owner;
    if (!board->chipset.management_active || base != MYOB300_MANAGEMENT_WINDOW_BASE)
        return LIB_STATUS_UNSUPPORTED;
    const lib_status status = myob300_board_management_range(board, base, 1u, data);
    if (status == X86_CORE_BASE_MACHINE_SMM_ROUTE_ORDINARY) return LIB_STATUS_UNSUPPORTED;
    if (status == LIB_STATUS_OK)
        *bytes = myob300_board_management_capacity(board->chipset.management_control & 7u);
    return status;
}

static lib_status myob300_board_management_read(void *owner, lib_u32 address,
    void *destination, lib_u8 bytes, lib_bool observe_only)
{
    myob300_board *board = owner;
    lib_u8 *mapping;
    const lib_status status = myob300_board_management_range(board, address, bytes, &mapping);

    (void)observe_only;
    if (status == LIB_STATUS_OK) {
        lib_memory_copy(destination, mapping, bytes);
        return LIB_STATUS_OK;
    }
    if (status == X86_CORE_BASE_MACHINE_SMM_ROUTE_ORDINARY &&
        board->chipset.card.common.data != LIB_NULL) {
        const lib_u32 rom_offset = address >= MYOB300_SYSTEM_ROM_RESET_ALIAS ?
            address - MYOB300_SYSTEM_ROM_RESET_ALIAS :
            address - MYOB300_SYSTEM_ROM_BASE;
        if (rom_offset < MYOB300_CARD_RESET_BYTES &&
            bytes <= MYOB300_CARD_RESET_BYTES - rom_offset) {
            lib_memory_copy(destination,
                board->chipset.card.common.data + MYOB300_CARD_RESET_OFFSET + rom_offset, bytes);
            return LIB_STATUS_OK;
        }
    }
    return status;
}

static lib_status myob300_board_management_write(void *owner, lib_u32 address,
    const void *source, lib_u8 bytes)
{
    myob300_board *board = owner;
    lib_u8 *destination;
    const lib_status status = myob300_board_management_range(board, address, bytes, &destination);

    if (status != LIB_STATUS_OK) return status;
    lib_memory_copy(destination, source, bytes);
    return LIB_STATUS_OK;
}

static void myob300_board_no_action(void *owner)
{
    (void)owner;
}

static lib_bool myob300_board_no_refresh(void *owner, lib_u8 *address)
{
    (void)owner;
    (void)address;
    return LIB_FALSE;
}

lib_status myob300_board_set_matrix_key(myob300_board *board, lib_u8 row,
    lib_u8 column, lib_bool pressed)
{
    lib_u16 mask;

    if (board == LIB_NULL || row >= MYOB300_KEYBOARD_ROWS ||
        column >= MYOB300_KEYBOARD_COLUMNS) return LIB_STATUS_INVALID_ARGUMENT;
    mask = (lib_u16)(1u << column);
    if (pressed) board->chipset.keyboard_columns[row] &= (lib_u16)~mask;
    else board->chipset.keyboard_columns[row] |= mask;
    return LIB_STATUS_OK;
}

void myob300_board_set_power_key(myob300_board *board, lib_bool pressed)
{
    myob300_chipset *chipset = &board->chipset;
    const lib_bool rising_edge = pressed && !chipset->power_key_pressed;

    chipset->power_key_pressed = pressed;
    /* L2: the awake switch pulses external SMI through SCAMP SMMEN. The
     * held level remains available to the firmware's wake poll in either mode. */
    if (rising_edge && !chipset->management_active &&
        (chipset->management_control & MYOB300_CHIPSET_SMM_ENABLED) != 0u) {
        lib_status status = x86_core_base_machine_set_smi(chipset->core, LIB_TRUE);
        if (status == LIB_STATUS_OK) status = x86_core_base_machine_set_smi(chipset->core, LIB_FALSE);
        if (status != LIB_STATUS_OK)
            (void)x86_core_base_machine_report_fault(chipset->core, (lib_u32)status);
    }
}

lib_bool myob300_board_handle_power_input(myob300_board *board, const kvm_types_input_event *event)
{
    lib_bool power;

    if (event->type != KVM_TYPES_EVENT_KEY || event->data.key.key != 'O') return LIB_FALSE;

    if (board->power_binding == MYOB300_POWER_BINDING_UP) {
        if (!event->data.key.pressed) return LIB_FALSE;
        /* The first make decides the whole key lifetime, including repeats and
         * releases after the modifiers have changed. */
        board->power_binding =
            event->data.key.modifiers == (LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT)
                ? MYOB300_POWER_BINDING_SWITCH : MYOB300_POWER_BINDING_ORDINARY;
        board->power_binding_source = event->origin.identity;
    }
    if (board->power_binding_source != event->origin.identity) return LIB_FALSE;

    power = board->power_binding == MYOB300_POWER_BINDING_SWITCH;
    if (!event->data.key.pressed) board->power_binding = MYOB300_POWER_BINDING_UP;
    if (power) myob300_board_set_power_key(board, event->data.key.pressed);
    return power;
}

void myob300_board_receive_mouse(myob300_board *board, lib_i32 dx, lib_i32 dy, lib_u32 buttons)
{
    /* Pace only residual motion on the guest clock. The panel period is a
     * delivery budget for merged reports, not an HP mouse frequency. */
    board->mouse_ticks = myob300_mouse_receive(&board->mouse, dx, dy, buttons) ?
        MYOB300_CPU_CLOCK_HZ / MYOB300_PANEL_DEFAULT_VSYNC_HZ : 0u;
}

static lib_bool myob300_board_next_deadline(void *owner, lib_u64 now, lib_u64 *out_tick)
{
    const myob300_board *board = owner;

    if (board->mouse_ticks == 0u) return LIB_FALSE;
    *out_tick = now + board->mouse_ticks;
    return LIB_TRUE;
}

static void myob300_board_advance(void *owner, lib_u64 ticks, lib_u64 due_tick)
{
    myob300_board *board = owner;

    (void)due_tick;
    if (board->mouse_ticks == 0u) return;
    if (ticks < board->mouse_ticks) {
        board->mouse_ticks -= ticks;
        return;
    }
    myob300_board_receive_mouse(board, 0, 0, board->mouse.buttons);
}

lib_status myob300_board_capture_display(void *owner, nxvm_hardware_chips_video_snapshot *out_snapshot)
{
    const myob300_board_setup *setup = owner;
    lib_u64 ticks;
    lib_u64 vsync;
    lib_status status;

    if (setup == LIB_NULL || out_snapshot == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (setup->profile == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    status = x86_core_base_machine_get_elapsed_ticks(setup->profile->chipset.core, &ticks);
    if (status != LIB_STATUS_OK) return status;
    /* L2 nominal panel rate on the existing guest time axis. */
    vsync = (ticks / MYOB300_CPU_CLOCK_HZ) * MYOB300_PANEL_DEFAULT_VSYNC_HZ +
        (ticks % MYOB300_CPU_CLOCK_HZ) * MYOB300_PANEL_DEFAULT_VSYNC_HZ / MYOB300_CPU_CLOCK_HZ;
    return nxvm_hardware_chips_ct_vga_capture_snapshot(setup->profile->display, vsync, out_snapshot);
}

static void myob300_board_finalize(void *owner)
{
    myob300_board *board = owner;
    nxvm_hardware_chips_ct_vga_destroy(board->display);
    lib_release(board->allocation);
}

static lib_status myob300_board_bind(
    const nxvm_hardware_board_base_profile_services *services, void *owner,
    nxvm_hardware_board_base_profile_binding *out_binding)
{
    myob300_board_setup *setup = owner;
    /* The two leading banks must remain page aligned for live views. */
    void *allocation = LIB_NULL;
    myob300_board *board = (myob300_board *)x86_core_base_machine_memory_allocate_pages(
        sizeof(*board), &allocation);
    const x86_core_base_machine_port_route parallel = {
        MYOB300_PARALLEL_DATA_PORT, myob300_board_parallel_read,
        myob300_board_parallel_write, board, LIB_FALSE, 0u
    };
    lib_status status;

    if (board == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    board->allocation = allocation;
    board->chipset.card.common = setup->common;
    board->chipset.card.attribute = setup->attribute;
    board->chipset.fixed_disk_card_installed = setup->fixed_disk_card_installed;
    status = LIB_STATUS_OK;
    if (setup->common.data != LIB_NULL) {
        status = x86_core_base_machine_register_immutable_rom_mapping(services->core,
            MYOB300_SYSTEM_ROM_BASE, setup->common.data + MYOB300_CARD_RESET_OFFSET,
            MYOB300_CARD_RESET_BYTES);
        if (status == LIB_STATUS_OK)
            status = x86_core_base_machine_register_immutable_rom_mapping_reset_alias(services->core,
                MYOB300_SYSTEM_ROM_BASE, MYOB300_SYSTEM_ROM_RESET_ALIAS,
                MYOB300_CARD_RESET_BYTES);
    }
    if (status == LIB_STATUS_OK) status = nxvm_hardware_chips_ct_vga_create(NXVM_HARDWARE_CHIPS_CT_VGA_65510, &board->display);
    if (status == LIB_STATUS_OK) status = myob300_chipset_install(&board->chipset, services);
    if (status != LIB_STATUS_OK) goto release;
    status = myob300_mouse_install(&board->mouse, services);
    if (status != LIB_STATUS_OK) goto remove_chipset;
    status = x86_core_base_machine_install_port_routes(services->core, &parallel, 1u);
    if (status != LIB_STATUS_OK) goto remove_mouse;
    status = myob300_card_install(&board->chipset.card, services->core);
    if (status != LIB_STATUS_OK) goto remove_parallel;
    status = myob300_display_install(services->core, board->display);
    if (status != LIB_STATUS_OK) goto remove_card;
    *out_binding = (nxvm_hardware_board_base_profile_binding){
        .context = board,
        .reset = myob300_board_reset,
        .advance = myob300_board_advance,
        .next_deadline = myob300_board_next_deadline,
        .refresh_nmi = myob300_board_no_action,
        .refresh_request = myob300_board_no_refresh,
        .refresh_complete = myob300_board_no_action,
        .finalize = myob300_board_finalize,
        .system_management_active = myob300_board_management_active,
        .smm_window = myob300_board_management_window,
        .read_smm_memory = myob300_board_management_read,
        .write_smm_memory = myob300_board_management_write,
        .rtc_cmos_override = myob300_board_rtc_cmos_override
    };
    setup->profile = board;
    return LIB_STATUS_OK;

remove_card:
    myob300_card_uninstall(&board->chipset.card, services->core);
remove_parallel:
    (void)x86_core_base_machine_remove_port_routes(services->core, board);
remove_mouse:
    (void)x86_core_base_machine_remove_port_routes(services->core, &board->mouse);
remove_chipset:
    (void)x86_core_base_machine_remove_memory_device_routes(services->core, &board->chipset);
    (void)x86_core_base_machine_remove_port_routes(services->core, &board->chipset);
release:
    myob300_board_finalize(board);
    return status;
}

const nxvm_hardware_board_base_plan_topology myob300_board_topology = {
    .dma_present = LIB_TRUE,
    .dma = {NXVM_HARDWARE_BOARD_BASE_DMA_FDC_CHANNEL_UNBOUND,
        NXVM_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT, NXVM_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL},
    .absent_memory_count = 1u,
    .absent_memory = {
        {MYOB300_RAM_BYTES, MYOB300_RAM_PROBE_LIMIT - MYOB300_RAM_BYTES, 0xffu}
    },
    /* SCAMP II REFCTL resets to a 15.625 us interval, before PIT programming. */
    .planar_parity_present = LIB_TRUE,
    .planar_parity = {
        .port = 0x61u,
        .refresh_status_source =
            NXVM_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_ELAPSED_TICK_TOGGLE,
        .refresh_status_toggle_ticks = MYOB300_REFRESH_TICKS
    },
    .rtc_cmos_present = LIB_TRUE,
    .rtc_cmos = {
        .index_port = 0x70u,
        .data_port = 0x71u,
        .irq = 8u,
        .nmi_mask_bit = 0x80u,
        .extended_registers = LIB_TRUE,
        .ticks_per_second = MYOB300_RTC_INPUT_HZ
    }
};

lib_status myob300_board_configure(void *owner, nxvm_hardware_board_base_plan *plan)
{
    myob300_board_setup *setup = owner;

    if (setup == LIB_NULL ||
        (setup->common.data == LIB_NULL ? setup->common.bytes != 0u :
            setup->common.bytes < MYOB300_CARD_BOOT_BYTES) ||
        ((setup->attribute.data == LIB_NULL) != (setup->attribute.bytes == 0u)))
        return LIB_STATUS_INVALID_ARGUMENT;
    setup->profile = LIB_NULL;
    return nxvm_hardware_board_base_plan_bind_profile_factory(plan, myob300_board_bind, setup);
}
