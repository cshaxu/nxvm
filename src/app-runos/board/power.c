#include "power_interface.h"
#include "resources_interface.h"

#define APP_RUNOS_BOARD_PM_HZ 3579545u
#define APP_RUNOS_BOARD_PM_HALF (1u << 23)
#define APP_RUNOS_BOARD_TIMER 1u
#define APP_RUNOS_BOARD_POWER_BUTTON 0x100u
#define APP_RUNOS_BOARD_EVENTS (APP_RUNOS_BOARD_POWER_BUTTON | APP_RUNOS_BOARD_TIMER)

static lib_u64 app_runos_board_timer_count(lib_u64 now)
{
    return now / APP_RUNOS_BOARD_TICKS_PER_SECOND * APP_RUNOS_BOARD_PM_HZ +
        now % APP_RUNOS_BOARD_TICKS_PER_SECOND * APP_RUNOS_BOARD_PM_HZ / APP_RUNOS_BOARD_TICKS_PER_SECOND;
}

/* ACPI's 24-bit timer latches TMR_STS on either transition of bit 23.
 * Round deadlines up from the absolute count to avoid fractional drift. */
static lib_u64 app_runos_board_next_toggle(lib_u64 now)
{
    const lib_u64 target = (app_runos_board_timer_count(now) | (APP_RUNOS_BOARD_PM_HALF - 1u)) + 1u;
    return target / APP_RUNOS_BOARD_PM_HZ * APP_RUNOS_BOARD_TICKS_PER_SECOND +
        (target % APP_RUNOS_BOARD_PM_HZ * APP_RUNOS_BOARD_TICKS_PER_SECOND + APP_RUNOS_BOARD_PM_HZ - 1u) / APP_RUNOS_BOARD_PM_HZ;
}

static void app_runos_board_update_line(app_runos_board_power *power)
{
    if (power->status & power->enabled)
        ibmpc_hardware_board_base_pic_irq_source_assert(power->sci);
    else
        ibmpc_hardware_board_base_pic_irq_source_deassert(power->sci);
}

lib_bool app_runos_board_power_button_enabled(const app_runos_board_power *power)
{
    return power->decode && (power->enabled & APP_RUNOS_BOARD_POWER_BUTTON);
}

lib_bool app_runos_board_power_button_pending(const app_runos_board_power *power)
{
    return (power->status & APP_RUNOS_BOARD_POWER_BUTTON) != 0;
}

void app_runos_board_power_button(app_runos_board_power *power)
{
    power->status |= APP_RUNOS_BOARD_POWER_BUTTON;
    app_runos_board_update_line(power);
}

static void app_runos_board_advance(void *owner, lib_u64 ticks, lib_u64 now)
{
    app_runos_board_power *power = owner;
    if (power->ports && power->ports->active) app_runos_board_ports_advance(power->ports, ticks);
    if (now < power->rollover) return;
    power->rollover = app_runos_board_next_toggle(now);
    power->status |= APP_RUNOS_BOARD_TIMER;
    app_runos_board_update_line(power);
}

static lib_bool app_runos_board_deadline(void *owner, lib_u64 now, lib_u64 *due)
{
    const app_runos_board_power *power = owner;
    const lib_bool timer = (power->enabled & APP_RUNOS_BOARD_TIMER) && !(power->status & APP_RUNOS_BOARD_TIMER);
    if (timer) *due = power->rollover;
    if (power->ports && power->ports->active) {
        const lib_u64 serial = now + power->ports->remaining;
        if (!timer || serial < *due) *due = serial;
        return LIB_TRUE;
    }
    return timer;
}

static lib_status app_runos_board_read_port(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    const app_runos_board_power *power = owner;
    const lib_u32 index = port - APP_RUNOS_BOARD_PM_BASE;
    if (!power->decode) {
        *out = LIB_UINT32_MAX;
        return LIB_STATUS_OK;
    }
    if (index >= 8u) {
        /* Port reads can precede settlement of the current VP interval.
         * Only board advancement may publish the next TMR_STS edge. */
        if (power->sample_ticks) {
            const lib_status status = power->sample_ticks(power->clock, &tick);
            if (status != LIB_STATUS_OK) return status;
            if (tick >= power->rollover) tick = power->rollover - 1u;
        }
        *out = (lib_u32)(app_runos_board_timer_count(tick) & 0xffffffu) >> (8u * (index - 8u));
        return LIB_STATUS_OK;
    }
    const lib_u32 events = power->status | ((lib_u32)power->enabled << 16);
    *out = index < 4u ? events >> (8u * index) : (lib_u32)power->control >> (8u * (index - 4u));
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_write_port(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    app_runos_board_power *power = owner;
    const lib_u32 index = port - APP_RUNOS_BOARD_PM_BASE;
    if (!power->decode || index >= 6u) return LIB_STATUS_OK;
    const lib_u32 shift = 8u * (index & 3u);
    const lib_u32 mask = (LIB_UINT32_MAX >> (8u * (4u - bytes))) << shift;
    value = (value << shift) & mask;
    if (index < 4u) {
        power->status &= ~(lib_u16)value;
        power->enabled = (lib_u16)((power->enabled & ~(mask >> 16)) |
            ((value >> 16) & APP_RUNOS_BOARD_EVENTS));
        app_runos_board_update_line(power);
        return LIB_STATUS_OK;
    }
    /* SCI_EN is fixed high. SLP_EN is a write-only strobe. */
    power->control = (lib_u16)((power->control & ~mask) | (value & 0x1c00u) | 1u);
    if (value & 0x2000u) {
        /* SeaBIOS APM writes type zero. AML advertises type five. */
        const lib_u16 type = power->control >> 10;
        if (type == APP_RUNOS_BOARD_S5_TYPE) power->shutdown = APP_RUNOS_BOARD_POWER_S5;
        else if (!type) power->shutdown = APP_RUNOS_BOARD_POWER_APM;
    }
    return LIB_STATUS_OK;
}

static void app_runos_board_reset(void *owner, ibmpc_hardware_board_base_reset_phase phase)
{
    app_runos_board_power *power = owner;
    if (phase != IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES) return;
    if (power->ports) app_runos_board_ports_reset(power->ports);
    power->status = power->enabled = 0u;
    power->control = 1u;
    power->rollover = app_runos_board_next_toggle(0);
    power->shutdown = APP_RUNOS_BOARD_POWER_ON;
    app_runos_board_update_line(power);
}

static void app_runos_board_finalize(void *owner)
{
    app_runos_board_power *power = owner;
    ibmpc_hardware_board_base_pic_irq_source_deassert(power->sci);
    if (power->ports) app_runos_board_ports_destroy(power->ports, power->core);
    x86_core_base_machine_remove_port_routes(power->core, power);
}

/* The Board requires refresh callbacks even with refresh disconnected. */
static lib_bool app_runos_board_no_refresh(void *owner, lib_u8 *address)
{
    (void)owner;
    (void)address;
    return LIB_FALSE;
}

static void app_runos_board_unused_line(void *owner)
{
    (void)owner;
}

static void app_runos_board_clear_irq(void *context)
{
    ibmpc_hardware_board_base_pic_irq_source_deassert(context);
}

static void app_runos_board_reset_irq(void *context, ibmpc_hardware_board_base_reset_phase phase)
{
    if (phase == IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES) app_runos_board_clear_irq(context);
}

lib_status app_runos_board_profile_bind(const ibmpc_hardware_board_base_profile_services *services,
    void *context, ibmpc_hardware_board_base_profile_binding *binding)
{
    app_runos_board_profile_inputs *inputs = context;
    if (inputs->optical) {
        lib_status status = ibmpc_hardware_board_base_pic_irq_source_bind(inputs->optical,
            services->pic_master, services->pic_slave, 15u);
        if (status != LIB_STATUS_OK) return status;
    }
    if (inputs->power) return app_runos_board_power_bind(services, inputs->power, binding);
    *binding = (ibmpc_hardware_board_base_profile_binding){
        .context = *inputs->optical, .reset = app_runos_board_reset_irq, .finalize = app_runos_board_clear_irq,
        .refresh_nmi = app_runos_board_unused_line, .refresh_request = app_runos_board_no_refresh, .refresh_complete = app_runos_board_unused_line
    };
    return LIB_STATUS_OK;
}

lib_status app_runos_board_power_bind(const ibmpc_hardware_board_base_profile_services *services,
    void *context, ibmpc_hardware_board_base_profile_binding *binding)
{
    static const x86_core_base_machine_port_provider ports = {app_runos_board_read_port, app_runos_board_write_port};
    app_runos_board_power *power = context;
    power->core = services->core;
    lib_status status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->sci,
        services->pic_master, services->pic_slave, APP_RUNOS_BOARD_SCI_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->display_irq,
        services->pic_master, services->pic_slave, APP_RUNOS_BOARD_DISPLAY_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->usb_irq,
        services->pic_master, services->pic_slave, APP_RUNOS_BOARD_USB_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->net_irq,
        services->pic_master, services->pic_slave, APP_RUNOS_BOARD_NET_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->second_net_irq,
        services->pic_master, services->pic_slave, APP_RUNOS_BOARD_NET_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_pic_irq_source_bind(&power->scsi_irq,
        services->pic_master, services->pic_slave, APP_RUNOS_BOARD_SCSI_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_port_provider(power->core,
        APP_RUNOS_BOARD_PM_BASE, APP_RUNOS_BOARD_PM_BASE + 11u, &ports, power);
    if (status != LIB_STATUS_OK) return status;
    if (power->ports) {
        status = app_runos_board_ports_bind(power->ports, services);
        if (status != LIB_STATUS_OK) {
            x86_core_base_machine_remove_port_routes(power->core, power);
            return status;
        }
    }
    *binding = (ibmpc_hardware_board_base_profile_binding){
        .context = power, .reset = app_runos_board_reset, .finalize = app_runos_board_finalize,
        .refresh_nmi = app_runos_board_unused_line, .refresh_request = app_runos_board_no_refresh,
        .refresh_complete = app_runos_board_unused_line, .advance = app_runos_board_advance, .next_deadline = app_runos_board_deadline
    };
    return LIB_STATUS_OK;
}
