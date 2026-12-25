#include "power_interface.h"
#include "resources_interface.h"

#define PM_HZ 3579545u
#define PM_HALF (1u << 23)
#define TIMER 1u
#define POWER_BUTTON 0x100u
#define EVENTS (POWER_BUTTON | TIMER)

static lib_u64 timer_count(lib_u64 now)
{
    return now / RUNOS_TICKS_PER_SECOND * PM_HZ +
        now % RUNOS_TICKS_PER_SECOND * PM_HZ / RUNOS_TICKS_PER_SECOND;
}

/* ACPI's 24-bit timer latches TMR_STS on either transition of bit 23.
 * Round deadlines up from the absolute count to avoid fractional drift. */
static lib_u64 next_toggle(lib_u64 now)
{
    const lib_u64 target = (timer_count(now) | (PM_HALF - 1u)) + 1u;
    return target / PM_HZ * RUNOS_TICKS_PER_SECOND +
        (target % PM_HZ * RUNOS_TICKS_PER_SECOND + PM_HZ - 1u) / PM_HZ;
}

static void update_line(runos_power *power)
{
    if (power->status & power->enabled)
        nxvm_hardware_board_base_pic_irq_source_assert(power->sci);
    else
        nxvm_hardware_board_base_pic_irq_source_deassert(power->sci);
}

lib_bool runos_power_button_enabled(const runos_power *power)
{
    return power->decode && (power->enabled & POWER_BUTTON);
}

lib_bool runos_power_button_pending(const runos_power *power)
{
    return (power->status & POWER_BUTTON) != 0;
}

void runos_power_button(runos_power *power)
{
    power->status |= POWER_BUTTON;
    update_line(power);
}

static void advance(void *owner, lib_u64 ticks, lib_u64 now)
{
    runos_power *power = owner;
    if (power->ports && power->ports->active) runos_ports_advance(power->ports, ticks);
    if (now < power->rollover) return;
    power->rollover = next_toggle(now);
    power->status |= TIMER;
    update_line(power);
}

static lib_bool deadline(void *owner, lib_u64 now, lib_u64 *due)
{
    const runos_power *power = owner;
    const lib_bool timer = (power->enabled & TIMER) && !(power->status & TIMER);
    if (timer) *due = power->rollover;
    if (power->ports && power->ports->active) {
        const lib_u64 serial = now + power->ports->remaining;
        if (!timer || serial < *due) *due = serial;
        return LIB_TRUE;
    }
    return timer;
}

static lib_status read_port(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    const runos_power *power = owner;
    const lib_u32 index = port - RUNOS_PM_BASE;
    if (!power->decode) {
        *out = LIB_UINT32_MAX;
        return LIB_STATUS_OK;
    }
    if (index >= 8u) {
        *out = (lib_u32)(timer_count(tick) & 0xffffffu) >> (8u * (index - 8u));
        return LIB_STATUS_OK;
    }
    const lib_u32 events = power->status | ((lib_u32)power->enabled << 16);
    *out = index < 4u ? events >> (8u * index) : (lib_u32)power->control >> (8u * (index - 4u));
    return LIB_STATUS_OK;
}

static lib_status write_port(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    runos_power *power = owner;
    const lib_u32 index = port - RUNOS_PM_BASE;
    if (!power->decode || index >= 6u) return LIB_STATUS_OK;
    const lib_u32 shift = 8u * (index & 3u);
    const lib_u32 mask = (LIB_UINT32_MAX >> (8u * (4u - bytes))) << shift;
    value = (value << shift) & mask;
    if (index < 4u) {
        power->status &= ~(lib_u16)value;
        power->enabled = (lib_u16)((power->enabled & ~(mask >> 16)) |
            ((value >> 16) & EVENTS));
        update_line(power);
        return LIB_STATUS_OK;
    }
    /* SCI_EN is fixed high. SLP_EN is a write-only strobe. */
    power->control = (lib_u16)((power->control & ~mask) | (value & 0x1c00u) | 1u);
    if (value & 0x2000u) {
        /* SeaBIOS APM writes type zero. AML advertises type five. */
        const lib_u16 type = power->control >> 10;
        if (type == RUNOS_S5_TYPE) power->shutdown = RUNOS_POWER_S5;
        else if (!type) power->shutdown = RUNOS_POWER_APM;
    }
    return LIB_STATUS_OK;
}

static void reset(void *owner, nxvm_hardware_board_base_reset_phase phase)
{
    runos_power *power = owner;
    if (phase != NXVM_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES) return;
    if (power->ports) runos_ports_reset(power->ports);
    power->status = power->enabled = 0u;
    power->control = 1u;
    power->rollover = next_toggle(0);
    power->shutdown = RUNOS_POWER_ON;
    update_line(power);
}

static void finalize(void *owner)
{
    runos_power *power = owner;
    nxvm_hardware_board_base_pic_irq_source_deassert(power->sci);
    if (power->ports) runos_ports_destroy(power->ports, power->core);
    x86_core_base_machine_remove_port_routes(power->core, power);
}

/* The Board requires refresh callbacks even with refresh disconnected. */
static lib_bool no_refresh(void *owner, lib_u8 *address)
{
    (void)owner;
    (void)address;
    return LIB_FALSE;
}

static void unused_line(void *owner)
{
    (void)owner;
}

static void clear_irq(void *context)
{
    nxvm_hardware_board_base_pic_irq_source_deassert(context);
}

static void reset_irq(void *context, nxvm_hardware_board_base_reset_phase phase)
{
    if (phase == NXVM_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES) clear_irq(context);
}

lib_status runos_profile_bind(const nxvm_hardware_board_base_profile_services *services,
    void *context, nxvm_hardware_board_base_profile_binding *binding)
{
    runos_profile_inputs *inputs = context;
    if (inputs->optical) {
        lib_status status = nxvm_hardware_board_base_pic_irq_source_bind(inputs->optical,
            services->pic_master, services->pic_slave, 15u);
        if (status != LIB_STATUS_OK) return status;
    }
    if (inputs->power) return runos_power_bind(services, inputs->power, binding);
    *binding = (nxvm_hardware_board_base_profile_binding){
        .context = *inputs->optical, .reset = reset_irq, .finalize = clear_irq,
        .refresh_nmi = unused_line, .refresh_request = no_refresh, .refresh_complete = unused_line
    };
    return LIB_STATUS_OK;
}

lib_status runos_power_bind(const nxvm_hardware_board_base_profile_services *services,
    void *context, nxvm_hardware_board_base_profile_binding *binding)
{
    static const x86_core_base_machine_port_provider ports = {read_port, write_port};
    runos_power *power = context;
    power->core = services->core;
    lib_status status = nxvm_hardware_board_base_pic_irq_source_bind(&power->sci,
        services->pic_master, services->pic_slave, RUNOS_SCI_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_hardware_board_base_pic_irq_source_bind(&power->display_irq,
        services->pic_master, services->pic_slave, RUNOS_DISPLAY_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_hardware_board_base_pic_irq_source_bind(&power->usb_irq,
        services->pic_master, services->pic_slave, RUNOS_USB_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_hardware_board_base_pic_irq_source_bind(&power->scsi_irq,
        services->pic_master, services->pic_slave, RUNOS_SCSI_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_port_provider(power->core,
        RUNOS_PM_BASE, RUNOS_PM_BASE + 11u, &ports, power);
    if (status != LIB_STATUS_OK) return status;
    if (power->ports) {
        status = runos_ports_bind(power->ports, services);
        if (status != LIB_STATUS_OK) {
            x86_core_base_machine_remove_port_routes(power->core, power);
            return status;
        }
    }
    *binding = (nxvm_hardware_board_base_profile_binding){
        .context = power, .reset = reset, .finalize = finalize,
        .refresh_nmi = unused_line, .refresh_request = no_refresh,
        .refresh_complete = unused_line, .advance = advance, .next_deadline = deadline
    };
    return LIB_STATUS_OK;
}
