#ifndef RUNOS_POWER_INTERFACE_H
#define RUNOS_POWER_INTERFACE_H

#include "x86-nxvm/board-base/board_profile_interface.h"

#define RUNOS_PM_BASE 0x600u
#define RUNOS_SCI_IRQ 9u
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
    x86_core_machine *core;
    x86_nxvm_board_pic_irq_source *sci;
    x86_nxvm_board_pic_irq_source *display_irq;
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

lib_status runos_power_bind(const x86_nxvm_board_profile_services *services,
    void *context, x86_nxvm_board_profile_binding *binding);
void runos_power_button(runos_power *power);

#endif
