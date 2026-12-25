#ifndef RUNOS_POWER_INTERFACE_H
#define RUNOS_POWER_INTERFACE_H

#include "ports_interface.h"

#define RUNOS_PM_BASE 0x600u
#define RUNOS_SCI_IRQ 9u
#define RUNOS_SCSI_IRQ 5u
#define RUNOS_USB_IRQ 10u
#define RUNOS_DISPLAY_IRQ 11u
#define RUNOS_S5_TYPE 5u

typedef enum runos_shutdown {
    RUNOS_POWER_ON,
    RUNOS_POWER_S5,
    RUNOS_POWER_APM
} runos_shutdown;

/* The engine retains this state through board teardown. Only the
 * Machine thread updates events. The monitor reads the power latch after stop. */
typedef struct runos_power {
    x86_core_base_machine_context *core;
    runos_ports *ports;
    nxvm_hardware_board_base_pic_irq_source *sci;
    nxvm_hardware_board_base_pic_irq_source *display_irq;
    nxvm_hardware_board_base_pic_irq_source *usb_irq;
    nxvm_hardware_board_base_pic_irq_source *scsi_irq;
    lib_u64 rollover;
    lib_u16 status;
    lib_u16 enabled;
    lib_u16 control;
    lib_bool decode;
    runos_shutdown shutdown;
} runos_power;

static inline const char *runos_power_reason(const runos_power *power)
{
    return power->shutdown == RUNOS_POWER_APM ? "APM" : "ACPI S5";
}

typedef struct runos_profile_inputs {
    runos_power *power;
    nxvm_hardware_board_base_pic_irq_source **optical;
} runos_profile_inputs;

lib_status runos_profile_bind(const nxvm_hardware_board_base_profile_services *services,
    void *context, nxvm_hardware_board_base_profile_binding *binding);
lib_status runos_power_bind(const nxvm_hardware_board_base_profile_services *services,
    void *context, nxvm_hardware_board_base_profile_binding *binding);
lib_bool runos_power_button_enabled(const runos_power *power);
lib_bool runos_power_button_pending(const runos_power *power);
void runos_power_button(runos_power *power);

#endif
