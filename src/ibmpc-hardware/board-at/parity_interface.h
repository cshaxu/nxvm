#ifndef IBMPC_HARDWARE_BOARD_AT_PARITY_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_AT_PARITY_INTERFACE_H
#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/chips/pit825x/pit825x_interface.h"

typedef struct ibmpc_hardware_board_at_parity ibmpc_hardware_board_at_parity;
typedef enum ibmpc_hardware_board_at_planar_parity_refresh_status_source {
    /* Port B reflects the directly wired PIT counter 1 output. */
    IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1 = 0,
    /* Frozen board period on Core's sole tick axis; not a second clock. */
    IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_ELAPSED_TICK_TOGGLE
} ibmpc_hardware_board_at_planar_parity_refresh_status_source;

typedef struct ibmpc_hardware_board_at_planar_parity_config {
    /* Zero memory_bytes selects port/timer/speaker wiring only. */
    lib_u16 port;
    lib_size memory_bytes;
    ibmpc_hardware_board_at_planar_parity_refresh_status_source refresh_status_source;
    /* Required only for ELAPSED_TICK_TOGGLE. */
    lib_u32 refresh_status_toggle_ticks;
} ibmpc_hardware_board_at_planar_parity_config;

typedef struct ibmpc_hardware_board_at_planar_parity_observation {
    lib_i32 configured;
    lib_i32 enabled;
    lib_i32 latched;
    lib_i32 nmi_signaled;
} ibmpc_hardware_board_at_planar_parity_observation;

typedef void (*ibmpc_hardware_board_at_speaker_lines)(void *context, lib_u8 value);

/* Serialized AT port-B/parity owner. Core, PIT and the electrical speaker
 * sink are borrowed for this lifetime. Creation atomically admits the port
 * and parity producer; failure revokes this candidate's routes. Destroy
 * after dispatch stops, before destroying the borrowed Core/PIT. */
lib_status ibmpc_hardware_board_at_parity_create(x86_core_base_machine_context *machine, ibmpc_hardware_chips_pit825x_device *pit,
    const ibmpc_hardware_board_at_planar_parity_config *config,
    ibmpc_hardware_board_at_speaker_lines speaker, void *speaker_context,
    ibmpc_hardware_board_at_parity **out_parity);
void ibmpc_hardware_board_at_parity_destroy(ibmpc_hardware_board_at_parity *parity);
void ibmpc_hardware_board_at_parity_reset(ibmpc_hardware_board_at_parity *parity);
void ibmpc_hardware_board_at_parity_refresh_nmi(ibmpc_hardware_board_at_parity *parity);
lib_status ibmpc_hardware_board_at_parity_report_fault(ibmpc_hardware_board_at_parity *parity);
void ibmpc_hardware_board_at_parity_observe(const ibmpc_hardware_board_at_parity *parity,
    ibmpc_hardware_board_at_planar_parity_observation *out_observation);
#endif
