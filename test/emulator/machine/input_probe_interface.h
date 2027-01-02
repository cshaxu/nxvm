#ifndef EMULATOR_MACHINE_TEST_INPUT_PROBE_H
#define EMULATOR_MACHINE_TEST_INPUT_PROBE_H

#include "emulator/machine/machine_interface.h"

emulator_machine *emulator_machine_test_stopped(emulator_machine_driver driver);
void emulator_machine_test_reset_paused(emulator_machine *machine);
void emulator_machine_test_admit(emulator_machine *machine, lib_size count, lib_status rejection);
lib_size emulator_machine_test_attempts(void);
lib_bool emulator_machine_test_take(emulator_machine *machine, kvm_types_input_event *event);

emulator_machine *emulator_machine_test_debug_loop(emulator_machine_driver driver);

emulator_machine *emulator_machine_test_parked(void);
void emulator_machine_test_stage(emulator_machine *machine, emulator_machine_state state, lib_u32 run);
lib_bool emulator_machine_test_pausing(emulator_machine *machine);
lib_bool emulator_machine_test_stopping(emulator_machine *machine);
lib_bool emulator_machine_test_resetting(emulator_machine *machine);

emulator_machine_driver emulator_machine_test_driver(emulator_machine_driver driver);
void emulator_machine_test_fail_start(lib_status status);
void emulator_machine_test_fail_cleanup(emulator_machine *machine);
lib_size emulator_machine_test_live(void);
void *emulator_machine_test_sinks(emulator_machine *machine);

#endif
