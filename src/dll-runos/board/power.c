#include "power_interface.h"
#include "resources_interface.h"

#define DLL_RUNOS_BOARD_PM_HZ 3579545u
#define DLL_RUNOS_BOARD_PM_HALF (1u << 23)
#define DLL_RUNOS_BOARD_TIMER 1u
#define DLL_RUNOS_BOARD_POWER_BUTTON 0x100u
#define DLL_RUNOS_BOARD_EVENTS (DLL_RUNOS_BOARD_POWER_BUTTON | DLL_RUNOS_BOARD_TIMER)

static lib_u64 dll_runos_board_timer_count(lib_u64 now)
{
    return now / DLL_RUNOS_BOARD_TICKS_PER_SECOND * DLL_RUNOS_BOARD_PM_HZ +
        now % DLL_RUNOS_BOARD_TICKS_PER_SECOND * DLL_RUNOS_BOARD_PM_HZ / DLL_RUNOS_BOARD_TICKS_PER_SECOND;
}

/* ACPI's 24-bit timer latches TMR_STS on either transition of bit 23.
 * Round deadlines up from the absolute count to avoid fractional drift. */
static lib_u64 dll_runos_board_next_toggle(lib_u64 now)
{
    const lib_u64 target = (dll_runos_board_timer_count(now) | (DLL_RUNOS_BOARD_PM_HALF - 1u)) + 1u;
    return target / DLL_RUNOS_BOARD_PM_HZ * DLL_RUNOS_BOARD_TICKS_PER_SECOND +
        (target % DLL_RUNOS_BOARD_PM_HZ * DLL_RUNOS_BOARD_TICKS_PER_SECOND + DLL_RUNOS_BOARD_PM_HZ - 1u) / DLL_RUNOS_BOARD_PM_HZ;
}

static void dll_runos_board_update_line(dll_runos_board_power *power)
{
    if (power->status & power->enabled)
        ibmpc_hardware_board_base_pic_irq_source_assert(power->sci);
    else
        ibmpc_hardware_board_base_pic_irq_source_deassert(power->sci);
}

lib_bool dll_runos_board_power_button_enabled(const dll_runos_board_power *power)
{
    return power->decode && (power->enabled & DLL_RUNOS_BOARD_POWER_BUTTON);
}

lib_bool dll_runos_board_power_button_pending(const dll_runos_board_power *power)
{
    return (power->status & DLL_RUNOS_BOARD_POWER_BUTTON) != 0;
}

void dll_runos_board_power_button(dll_runos_board_power *power)
{
    power->status |= DLL_RUNOS_BOARD_POWER_BUTTON;
    dll_runos_board_update_line(power);
}

static void dll_runos_board_advance(void *owner, lib_u64 ticks, lib_u64 now)
{
    dll_runos_board_power *power = owner;
    if (power->ports && power->ports->active) dll_runos_board_ports_advance(power->ports, ticks);
    if (now < power->rollover) return;
    power->rollover = dll_runos_board_next_toggle(now);
    power->status |= DLL_RUNOS_BOARD_TIMER;
    dll_runos_board_update_line(power);
}

static lib_bool dll_runos_board_deadline(void *owner, lib_u64 now, lib_u64 *due)
{
    const dll_runos_board_power *power = owner;
    const lib_bool timer = (power->enabled & DLL_RUNOS_BOARD_TIMER) && !(power->status & DLL_RUNOS_BOARD_TIMER);
    if (timer) *due = power->rollover;
    if (power->ports && power->ports->active) {
        const lib_u64 serial = now + power->ports->remaining;
        if (!timer || serial < *due) *due = serial;
        return LIB_TRUE;
    }
    return timer;
}

static lib_status dll_runos_board_read_port(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    const dll_runos_board_power *power = owner;
    const lib_u32 index = port - DLL_RUNOS_BOARD_PM_BASE;
    if (!power->decode) {
        *out = LIB_UINT32_MAX;
        return LIB_STATUS_OK;
    }
    if (index >= 8u) {
        *out = (lib_u32)(dll_runos_board_timer_count(tick) & 0xffffffu) >> (8u * (index - 8u));
        return LIB_STATUS_OK;
    }
    const lib_u32 events = power->status | ((lib_u32)power->enabled << 16);
    *out = index < 4u ? events >> (8u * index) : (lib_u32)power->control >> (8u * (index - 4u));
    return LIB_STATUS_OK;
}

static lib_status dll_runos_board_write_port(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    dll_runos_board_power *power = owner;
    const lib_u32 index = port - DLL_RUNOS_BOARD_PM_BASE;
    if (!power->decode || index >= 6u) return LIB_STATUS_OK;
    const lib_u32 shift = 8u * (index & 3u);
    const lib_u32 mask = (LIB_UINT32_MAX >> (8u * (4u - bytes))) << shift;
    value = (value << shift) & mask;
    if (index < 4u) {
        power->status &= ~(lib_u16)value;
        power->enabled = (lib_u16)((power->enabled & ~(mask >> 16)) |
            ((value >> 16) & DLL_RUNOS_BOARD_EVENTS));
        dll_runos_board_update_line(power);
        return LIB_STATUS_OK;
    }
    /* SCI_EN is fixed high. SLP_EN is a write-only strobe. */
    power->control = (lib_u16)((power->control & ~mask) | (value & 0x1c00u) | 1u);
    if (value & 0x2000u) {
        /* SeaBIOS APM writes type zero. AML advertises type five. */
        const lib_u16 type = power->control >> 10;
        if (type == DLL_RUNOS_BOARD_S5_TYPE) power->shutdown = DLL_RUNOS_BOARD_POWER_S5;
        else if (!type) power->shutdown = DLL_RUNOS_BOARD_POWER_APM;
    }
    return LIB_STATUS_OK;
}

static void dll_runos_board_reset(void *owner, ibmpc_hardware_board_base_reset_phase phase)
{
    dll_runos_board_power *power = owner;
    if (phase != IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES) return;
    if (power->ports) dll_runos_board_ports_reset(power->ports);
    power->status = power->enabled = 0u;
    power->control = 1u;
    power->rollover = dll_runos_board_next_toggle(0);
    power->shutdown = DLL_RUNOS_BOARD_POWER_ON;
    dll_runos_board_update_line(power);
}

static void dll_runos_board_finalize(void *owner)
{
    dll_runos_board_power *power = owner;
    ibmpc_hardware_board_base_pic_irq_source_deassert(power->sci);
    if (power->ports) dll_runos_board_ports_destroy(power->ports, power->core);
    x86_core_base_machine_remove_port_routes(power->core, power);
}

/* The Board requires refresh callbacks even with refresh disconnected. */
static lib_bool dll_runos_board_no_refresh(void *owner, lib_u8 *address)
{
    (void)owner;
    (void)address;
    return LIB_FALSE;
}

static void dll_runos_board_unused_line(void *owner)
{
    (void)owner;
}

static void dll_runos_board_clear_irq(void *context)
{
    ibmpc_hardware_board_base_pic_irq_source_deassert(context);
}

static void dll_runos_board_reset_irq(void *context, ibmpc_hardware_board_base_reset_phase phase)
{
    if (phase == IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES) dll_runos_board_clear_irq(context);
}

lib_status dll_runos_board_profile_bind(const ibmpc_hardware_board_base_profile_services *services,
    void *context, ibmpc_hardware_board_base_profile_binding *binding)
{
    dll_runos_board_profile_inputs *inputs = context;
    if (inputs->optical) {
        lib_status status = ibmpc_hardware_board_base_pic_irq_source_bind(inputs->optical,
            services->pic_master, services->pic_slave, 15u);
        if (status != LIB_STATUS_OK) return status;
    }
    if (inputs->power) return dll_runos_board_power_bind(services, inputs->power, binding);
    *binding = (ibmpc_hardware_board_base_profile_binding){
        .context = *inputs->optical, .reset = dll_runos_board_reset_irq, .finalize = dll_runos_board_clear_irq,
        .refresh_nmi = dll_runos_board_unused_line, .refresh_request = dll_runos_board_no_refresh, .refresh_complete = dll_runos_board_unused_line
    };
    return LIB_STATUS_OK;
}

lib_status dll_runos_board_power_bind(const ibmpc_hardware_board_base_profile_services *services,
    void *context, ibmpc_hardware_board_base_profile_binding *binding)
{
    static const x86_core_base_machine_port_provider ports = {dll_runos_board_read_port, dll_runos_board_write_port};
    dll_runos_board_power *power = context;
    power->core = services->core;
    lib_status status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->sci,
        services->pic_master, services->pic_slave, DLL_RUNOS_BOARD_SCI_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->display_irq,
        services->pic_master, services->pic_slave, DLL_RUNOS_BOARD_DISPLAY_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->usb_irq,
        services->pic_master, services->pic_slave, DLL_RUNOS_BOARD_USB_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->net_irq,
        services->pic_master, services->pic_slave, DLL_RUNOS_BOARD_NET_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->second_net_irq,
        services->pic_master, services->pic_slave, DLL_RUNOS_BOARD_NET_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->scsi_irq,
        services->pic_master, services->pic_slave, DLL_RUNOS_BOARD_SCSI_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_port_provider(power->core,
        DLL_RUNOS_BOARD_PM_BASE, DLL_RUNOS_BOARD_PM_BASE + 11u, &ports, power);
    if (status != LIB_STATUS_OK) return status;
    if (power->ports) {
        status = dll_runos_board_ports_bind(power->ports, services);
        if (status != LIB_STATUS_OK) {
            x86_core_base_machine_remove_port_routes(power->core, power);
            return status;
        }
    }
    *binding = (ibmpc_hardware_board_base_profile_binding){
        .context = power, .reset = dll_runos_board_reset, .finalize = dll_runos_board_finalize,
        .refresh_nmi = dll_runos_board_unused_line, .refresh_request = dll_runos_board_no_refresh,
        .refresh_complete = dll_runos_board_unused_line, .advance = dll_runos_board_advance, .next_deadline = dll_runos_board_deadline
    };
    return LIB_STATUS_OK;
}
