/* Copyright 2012-2014 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_PIT825X_PIT825X_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_PIT825X_PIT825X_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct nxvm_hardware_chips_pit825x_device nxvm_hardware_chips_pit825x_device;
typedef enum nxvm_hardware_chips_pit825x_personality {
    NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254 = 0,
    NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253
} nxvm_hardware_chips_pit825x_personality;
typedef void (*nxvm_hardware_chips_pit825x_output_provider)(void *context, lib_bool asserted);

/* One execution owner; no concurrent calls. Output contexts are borrowed and
 * must outlive reset/destroy, which release asserted outputs. Callbacks may
 * deliver signals but must not run or destroy this timer recursively. */
lib_status nxvm_hardware_chips_pit825x_create(nxvm_hardware_chips_pit825x_personality personality, nxvm_hardware_chips_pit825x_device **out_pit);
void nxvm_hardware_chips_pit825x_destroy(nxvm_hardware_chips_pit825x_device *pit);
void nxvm_hardware_chips_pit825x_reset(nxvm_hardware_chips_pit825x_device *pit);
/* Counter read consumes its latch. An unprogrammed counter leaves the input
 * bus byte unchanged. Counter selectors are 0..2; write selectors are 0..3. */
lib_status nxvm_hardware_chips_pit825x_read_counter(nxvm_hardware_chips_pit825x_device *pit, lib_u8 counter,
    lib_u8 *inout_value);
lib_status nxvm_hardware_chips_pit825x_write_register(nxvm_hardware_chips_pit825x_device *pit, lib_u8 selector, lib_u8 value);
/* Binding replaces the sink without changing GATE or emitting a synthetic edge. */
void nxvm_hardware_chips_pit825x_set_output(nxvm_hardware_chips_pit825x_device *pit, lib_u8 counter,
    nxvm_hardware_chips_pit825x_output_provider provider, void *context);
/* The consumer owns the projected deadline and its clock. The PIT only clears
 * the marker on invalidation. The borrowed marker must outlive reset/destroy
 * or be unbound with null. */
void nxvm_hardware_chips_pit825x_bind_deadline_marker(nxvm_hardware_chips_pit825x_device *pit, lib_u64 *marker);
void nxvm_hardware_chips_pit825x_set_gate(nxvm_hardware_chips_pit825x_device *pit, lib_u8 counter, lib_bool asserted);
lib_bool nxvm_hardware_chips_pit825x_get_output(const nxvm_hardware_chips_pit825x_device *pit, lib_u8 counter);
/* Input-clock cycles, not host time. All intermediate edges are delivered.
 * INVALID_STATE from the observation means no scheduled output change;
 * OK returns a positive cycle distance. Invalid arguments return separately. */
void nxvm_hardware_chips_pit825x_advance(nxvm_hardware_chips_pit825x_device *pit, lib_u64 cycles);
lib_status nxvm_hardware_chips_pit825x_ticks_until_output(const nxvm_hardware_chips_pit825x_device *pit, lib_u8 counter,
    lib_u64 *out_cycles);
/* A polled counter still advances. Binding an edge sink overrides polling
 * and invalidates the consumer projection. The full query is unaffected. */
lib_status nxvm_hardware_chips_pit825x_ticks_until_wake(const nxvm_hardware_chips_pit825x_device *pit, lib_u8 polled_counter,
    lib_u64 *out_cycles);
/* Earliest positive observation across all counters, with the same statuses. */
lib_status nxvm_hardware_chips_pit825x_ticks_until_next_output(nxvm_hardware_chips_pit825x_device *pit, lib_u64 *out_cycles);
#endif
