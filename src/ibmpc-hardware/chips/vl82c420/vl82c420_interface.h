#ifndef IBMPC_HARDWARE_CHIPS_VL82C420_VL82C420_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_VL82C420_VL82C420_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Address-neutral model of the PC110 VL82C420 configuration banks.
 * The board owns port decoding and any source-qualified reset image. */

typedef struct ibmpc_hardware_chips_vl82c420_device ibmpc_hardware_chips_vl82c420_device;

typedef enum ibmpc_hardware_chips_vl82c420_bank {
    IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP = 0,
    IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2,
    IBMPC_HARDWARE_CHIPS_VL82C420_BANK_ECED
} ibmpc_hardware_chips_vl82c420_bank;

typedef enum ibmpc_hardware_chips_vl82c420_unlock_read {
    IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_FC23 = 0,
    IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_F023,
    IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_C023,
    IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_0023
} ibmpc_hardware_chips_vl82c420_unlock_read;

lib_status ibmpc_hardware_chips_vl82c420_create(ibmpc_hardware_chips_vl82c420_device **out_chip);
void ibmpc_hardware_chips_vl82c420_destroy(ibmpc_hardware_chips_vl82c420_device *chip);

/* Reset transient indexed-access/SMI latches and pending status. Configuration
 * bank contents persist; the board supplies any source-qualified cold image. */
void ibmpc_hardware_chips_vl82c420_reset_protocol(ibmpc_hardware_chips_vl82c420_device *chip);
void ibmpc_hardware_chips_vl82c420_observe_unlock_read(ibmpc_hardware_chips_vl82c420_device *chip,
    ibmpc_hardware_chips_vl82c420_unlock_read read);
void ibmpc_hardware_chips_vl82c420_relock(ibmpc_hardware_chips_vl82c420_device *chip);

lib_status ibmpc_hardware_chips_vl82c420_select(ibmpc_hardware_chips_vl82c420_device *chip,
    ibmpc_hardware_chips_vl82c420_bank bank, lib_u8 index);
/* Observe the selected index without modifying the bank protocol. */
lib_status ibmpc_hardware_chips_vl82c420_selected_index(const ibmpc_hardware_chips_vl82c420_device *chip,
    ibmpc_hardware_chips_vl82c420_bank bank, lib_u8 *out_index);
lib_status ibmpc_hardware_chips_vl82c420_read_selected(const ibmpc_hardware_chips_vl82c420_device *chip,
    ibmpc_hardware_chips_vl82c420_bank bank, lib_u8 *out_value);
/* Observational board decode: preserve all selected indices and unlock state.
 * The same bank access rules and SCAMP index mask apply as to indexed I/O. */
lib_status ibmpc_hardware_chips_vl82c420_read_register(const ibmpc_hardware_chips_vl82c420_device *chip,
    ibmpc_hardware_chips_vl82c420_bank bank, lib_u8 index, lib_u8 *out_value);
lib_status ibmpc_hardware_chips_vl82c420_write_selected(ibmpc_hardware_chips_vl82c420_device *chip,
    ibmpc_hardware_chips_vl82c420_bank bank, lib_u8 value);

/* L2 SL-compatible ASMI: B5 bit 2, B6 bit 7 and the programmed 84/85 port
 * qualify a request. B7 bit 5 holds ASMI status; FA=1 rearms the physical output.
 * Hardware signaling is independent of the indexed-software access lock. */
void ibmpc_hardware_chips_vl82c420_write_asmi(ibmpc_hardware_chips_vl82c420_device *chip, lib_u16 port);
lib_bool ibmpc_hardware_chips_vl82c420_smi_asserted(const ibmpc_hardware_chips_vl82c420_device *chip);

/* L2 functional suspend refresh: FF bits 7 and 1 request clock stop.
 * A new physical button assertion while requested latches B8/FB bit 3,
 * clears FF bit 7 and returns true for board-owned processor RESET.
 * Resume SMI waits for the existing enable/EOSMI protocol; FB bit 3 clear
 * acknowledges that event. A cold register image never creates an event.
 * Reads do not create a cause; guest writes acknowledge the retained bits.
 * The board serializes these operations with guest I/O on its executor. */
lib_bool ibmpc_hardware_chips_vl82c420_suspend_refresh_enabled(const ibmpc_hardware_chips_vl82c420_device *chip);
lib_bool ibmpc_hardware_chips_vl82c420_set_resume_button(ibmpc_hardware_chips_vl82c420_device *chip, lib_bool asserted);

#endif
