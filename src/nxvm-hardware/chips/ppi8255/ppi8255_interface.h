/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_PPI8255_PPI8255_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_PPI8255_PPI8255_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct nxvm_hardware_chips_ppi8255_device nxvm_hardware_chips_ppi8255_device;
typedef struct nxvm_hardware_chips_ppi8255_pins {
    lib_u8 latch;
    lib_u8 output_mask;
} nxvm_hardware_chips_ppi8255_pins;

/* Qualified Mode-0 register model only. Selectors 0/1/2 are A/B/C; 3 is
 * write-only control. Inputs are sampled copied values. No ports or wiring.
 * Mode-1/2 encodings retain the existing inactive model: A reads its latch,
 * B samples input, C reads zero, and no output is driven. A mode-set write
 * clears all output latches; BSR preserves A/B and the mode word. This is not a
 * claim of complete 8255 silicon behavior. One stopped-before-destroy owner. */
lib_status nxvm_hardware_chips_ppi8255_create(nxvm_hardware_chips_ppi8255_device **out_ppi);
void nxvm_hardware_chips_ppi8255_destroy(nxvm_hardware_chips_ppi8255_device *ppi);
void nxvm_hardware_chips_ppi8255_reset(nxvm_hardware_chips_ppi8255_device *ppi);
lib_status nxvm_hardware_chips_ppi8255_read(const nxvm_hardware_chips_ppi8255_device *ppi, lib_u8 selector,
    lib_u8 input, lib_u8 *out_value);
lib_status nxvm_hardware_chips_ppi8255_write(nxvm_hardware_chips_ppi8255_device *ppi, lib_u8 selector, lib_u8 value);
/* Copy one port's output latch and drive mask for physical board wiring. */
lib_status nxvm_hardware_chips_ppi8255_output(const nxvm_hardware_chips_ppi8255_device *ppi, lib_u8 selector,
    nxvm_hardware_chips_ppi8255_pins *out_pins);
#endif
