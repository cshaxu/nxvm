#ifndef NXVM_TEST_LINEAR_SURFACE_H
#define NXVM_TEST_LINEAR_SURFACE_H

#include "kvm/base/window_frame_interface.h"
#include "x86-core-base/machine/machine_interface.h"

enum { DISPLAY_BASE = 0x100000, DISPLAY_BYTES = 8388608, DISPLAY_PAGES = DISPLAY_BYTES / 4096 };

typedef struct linear_surface {
    void *allocation;
    lib_u8 *pixels;
    lib_u32 width, height, depth;
    lib_u64 dirty[DISPLAY_PAGES / 64];
    /* Keep damage until each physical exchange slot has caught up. */
    struct {
        kvm_types_window_frame_storage *slot;
        lib_u64 pending[DISPLAY_PAGES / 64];
    } writers[4];
    lib_u32 transfers;
} linear_surface;

lib_status linear_bind(linear_surface *surface, x86_core_base_machine_context *machine, lib_bool direct);
void linear_release(linear_surface *surface);
lib_status linear_mode(linear_surface *surface, lib_u32 width, lib_u32 height, lib_u32 depth);
void linear_damage(linear_surface *surface, lib_u32 offset, lib_u32 bytes);
lib_status linear_copy(linear_surface *surface, kvm_types_window_frame_storage *writer,
    lib_bool full, lib_u32 *converted);

#endif
