/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_RB5C396_RB5C396_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_RB5C396_RB5C396_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef struct nxvm_hardware_chips_rb5c396_device nxvm_hardware_chips_rb5c396_device;

#define NXVM_HARDWARE_CHIPS_RB5C396_INDEX_PORT 0x03e0u
#define NXVM_HARDWARE_CHIPS_RB5C396_DATA_PORT 0x03e1u
#define NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT 2u
#define NXVM_HARDWARE_CHIPS_RB5C396_REGISTER_COUNT 60u
#define NXVM_HARDWARE_CHIPS_RB5C396_MEMORY_WINDOW_COUNT 5u
#define NXVM_HARDWARE_CHIPS_RB5C396_IO_WINDOW_COUNT 2u
#define NXVM_HARDWARE_CHIPS_RB5C396_IDENTIFICATION_REGISTER 0x00u
#define NXVM_HARDWARE_CHIPS_RB5C396_INTERFACE_STATUS_REGISTER 0x01u
#define NXVM_HARDWARE_CHIPS_RB5C396_CHIP_IDENTIFICATION_REGISTER 0x3au
#define NXVM_HARDWARE_CHIPS_RB5C396_IDENTIFICATION_VALUE 0x83u
#define NXVM_HARDWARE_CHIPS_RB5C396_CHIP_IDENTIFICATION_VALUE 0xb2u

/* L2 controller model from Ricoh EA-028-9804, printed pages 27 and 43--45.
 * The controller receives physical socket levels from its board.  It does
 * not create a PC Card, map card storage or retain a host-side medium. */
typedef struct nxvm_hardware_chips_rb5c396_slot_inputs {
    lib_bool card_present;
    lib_bool ready;
    lib_bool write_protected;
    lib_bool battery_detect_2;
    lib_bool battery_detect_1;
    /* Logical assertions of the active-low I/O-card IREQ and STSCHG pins. */
    lib_bool io_irq_asserted;
    lib_bool io_status_asserted;
} nxvm_hardware_chips_rb5c396_slot_inputs;

typedef struct nxvm_hardware_chips_rb5c396_memory_mapping {
    lib_u32 card_address;
    lib_u32 contiguous_bytes;
    lib_bool attribute;
    lib_bool write_protected;
    lib_bool data_16bit;
    lib_bool zero_wait;
    lib_u8 wait_states;
} nxvm_hardware_chips_rb5c396_memory_mapping;

typedef struct nxvm_hardware_chips_rb5c396_io_mapping {
    lib_u16 card_port;
    lib_u32 contiguous_bytes;
    lib_bool data_16bit;
    lib_bool card_io16;
    lib_bool zero_wait;
    lib_bool wait_state;
} nxvm_hardware_chips_rb5c396_io_mapping;

lib_status nxvm_hardware_chips_rb5c396_create(nxvm_hardware_chips_rb5c396_device **out_chip);
void nxvm_hardware_chips_rb5c396_destroy(nxvm_hardware_chips_rb5c396_device *chip);
/* Controller reset clears internal register state but preserves physical
 * socket levels supplied by its board. */
void nxvm_hardware_chips_rb5c396_reset(nxvm_hardware_chips_rb5c396_device *chip);
lib_status nxvm_hardware_chips_rb5c396_set_slot_inputs(nxvm_hardware_chips_rb5c396_device *chip, lib_u8 slot,
    const nxvm_hardware_chips_rb5c396_slot_inputs *inputs);
lib_status nxvm_hardware_chips_rb5c396_get_slot_inputs(const nxvm_hardware_chips_rb5c396_device *chip, lib_u8 slot,
    nxvm_hardware_chips_rb5c396_slot_inputs *out_inputs);
/* Zero means no selected ISA status-change interrupt for this socket. */
lib_status nxvm_hardware_chips_rb5c396_status_irq(const nxvm_hardware_chips_rb5c396_device *chip, lib_u8 slot,
    lib_u8 *out_irq);
lib_status nxvm_hardware_chips_rb5c396_io_irq(const nxvm_hardware_chips_rb5c396_device *chip, lib_u8 slot,
    lib_u8 *out_irq);
/* Logical assertion of the shared RI_OUT# pin for either socket. */
lib_bool nxvm_hardware_chips_rb5c396_resume_output(const nxvm_hardware_chips_rb5c396_device *chip);
/* Decode one enabled window. Unsupported means this window does not select
 * the address; socket population and overlapping-window policy belong to the
 * attached board. The returned span ends at a window or card-address wrap. */
lib_status nxvm_hardware_chips_rb5c396_memory_window_range(const nxvm_hardware_chips_rb5c396_device *chip, lib_u8 slot,
    lib_u8 window, lib_u32 *out_first, lib_u32 *out_bytes);
lib_status nxvm_hardware_chips_rb5c396_decode_memory(const nxvm_hardware_chips_rb5c396_device *chip, lib_u8 slot,
    lib_u8 window, lib_u32 physical, nxvm_hardware_chips_rb5c396_memory_mapping *out_mapping);
/* Decode one enabled I/O window; socket type and device routing belong to the board. */
lib_status nxvm_hardware_chips_rb5c396_decode_io(const nxvm_hardware_chips_rb5c396_device *chip, lib_u8 slot,
    lib_u8 window, lib_u16 port, nxvm_hardware_chips_rb5c396_io_mapping *out_mapping);
lib_status nxvm_hardware_chips_rb5c396_read(nxvm_hardware_chips_rb5c396_device *chip, lib_u16 port,
    lib_u8 *out_value);
lib_status nxvm_hardware_chips_rb5c396_write(nxvm_hardware_chips_rb5c396_device *chip, lib_u16 port,
    lib_u8 value);

#endif
