#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_BOARD_BINDING_FIXTURE_INTERFACE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_BOARD_BINDING_FIXTURE_INTERFACE_H
#include "x86-core-base/machine/attachment_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

/* Observe actual Board-produced public bind values, not Machine storage.
 * The copied context is borrowed for identity checks over that lifetime. */
lib_status nxvm_hardware_test_board_base_binding_create(const nxvm_hardware_board_base_config *config,
    x86_core_base_machine_context **out_machine, x86_core_base_machine_attachment *out_expected);

/* Reject the actual neutral-constructor call; validation must precede it. */
lib_status nxvm_hardware_test_board_base_constructor_failure(const nxvm_hardware_board_base_config *config,
    x86_core_base_machine_context **out_machine, nxvm_hardware_board_base_state **out_board,
    lib_size *out_attempts);
/* Dependencies: DMA, PIC, PIT, video, KBC, XT PPI, auxiliary PIT, A20 ports.
 * Each rejects the real Board call and verifies destruction exactly once. */
lib_i32 nxvm_hardware_test_board_base_device_failure(const nxvm_hardware_board_base_config *config,
    lib_u32 dependency);
void nxvm_hardware_test_board_base_reject_ports(lib_bool reject);
lib_bool nxvm_hardware_test_board_base_ports_rejected(lib_size count);
lib_size nxvm_hardware_test_board_base_submitted_port_count(void);
/* Synchronous observation of the real neutral-constructor input. Clear both
 * borrowed outputs before their local storage leaves scope. */
void nxvm_hardware_test_board_base_observe_constructor(x86_core_base_machine_executor_config *config,
    lib_size *count);
#endif
