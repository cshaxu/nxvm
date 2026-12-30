#ifndef DLL_RUNOS_BOARD_POWER_INTERFACE_H
#define DLL_RUNOS_BOARD_POWER_INTERFACE_H

#include "ports_interface.h"

#define DLL_RUNOS_BOARD_PM_BASE 0x600u
#define DLL_RUNOS_BOARD_SCI_IRQ 9u
#define DLL_RUNOS_BOARD_NET_IRQ 3u
#define DLL_RUNOS_BOARD_SCSI_IRQ 5u
#define DLL_RUNOS_BOARD_USB_IRQ 10u
#define DLL_RUNOS_BOARD_DISPLAY_IRQ 11u
#define DLL_RUNOS_BOARD_S5_TYPE 5u

typedef enum dll_runos_board_shutdown {
    DLL_RUNOS_BOARD_POWER_ON,
    DLL_RUNOS_BOARD_POWER_S5,
    DLL_RUNOS_BOARD_POWER_APM
} dll_runos_board_shutdown;

/* The engine retains this state through board teardown. Only the
 * Machine thread updates events. The monitor reads the power latch after stop. */
typedef struct dll_runos_board_power {
    x86_core_base_machine_context *core;
    dll_runos_board_ports *ports;
    ibmpc_hardware_board_base_pic_irq_source *sci;
    ibmpc_hardware_board_base_pic_irq_source *display_irq;
    ibmpc_hardware_board_base_pic_irq_source *usb_irq;
    ibmpc_hardware_board_base_pic_irq_source *scsi_irq;
    ibmpc_hardware_board_base_pic_irq_source *net_irq;
    ibmpc_hardware_board_base_pic_irq_source *second_net_irq;
    lib_u64 rollover;
    lib_u16 status;
    lib_u16 enabled;
    lib_u16 control;
    lib_bool decode;
    dll_runos_board_shutdown shutdown;
} dll_runos_board_power;

static inline const char *dll_runos_board_power_reason(const dll_runos_board_power *power)
{
    return power->shutdown == DLL_RUNOS_BOARD_POWER_APM ? "APM" : "ACPI S5";
}

typedef struct dll_runos_board_profile_inputs {
    dll_runos_board_power *power;
    ibmpc_hardware_board_base_pic_irq_source **optical;
} dll_runos_board_profile_inputs;

lib_status dll_runos_board_profile_bind(const ibmpc_hardware_board_base_profile_services *services,
    void *context, ibmpc_hardware_board_base_profile_binding *binding);
lib_status dll_runos_board_power_bind(const ibmpc_hardware_board_base_profile_services *services,
    void *context, ibmpc_hardware_board_base_profile_binding *binding);
lib_bool dll_runos_board_power_button_enabled(const dll_runos_board_power *power);
lib_bool dll_runos_board_power_button_pending(const dll_runos_board_power *power);
void dll_runos_board_power_button(dll_runos_board_power *power);

#endif
