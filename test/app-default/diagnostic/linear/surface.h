#ifndef APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_LINEAR_SURFACE_H
#define APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_LINEAR_SURFACE_H

#include "kvm/base/window_frame_interface.h"
#include "x86-core-base/machine/machine_interface.h"

enum { APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE = 0x100000, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES = 8388608, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_PAGES = APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES / 4096 };

typedef struct app_default_test_diagnostic_linear_linear_surface {
    void *allocation;
    lib_u8 *pixels;
    lib_u32 width, height, depth;
    lib_u64 dirty[APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_PAGES / 64];
    /* Keep damage until each physical exchange slot has caught up. */
    struct {
        kvm_types_window_frame_storage *slot;
        lib_u64 pending[APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_PAGES / 64];
    } writers[4];
    lib_u32 transfers;
} app_default_test_diagnostic_linear_linear_surface;

lib_status app_default_test_diagnostic_linear_linear_bind(app_default_test_diagnostic_linear_linear_surface *surface, x86_core_base_machine_context *machine, lib_bool direct);
void app_default_test_diagnostic_linear_linear_release(app_default_test_diagnostic_linear_linear_surface *surface);
lib_status app_default_test_diagnostic_linear_linear_mode(app_default_test_diagnostic_linear_linear_surface *surface, lib_u32 width, lib_u32 height, lib_u32 depth);
void app_default_test_diagnostic_linear_linear_damage(app_default_test_diagnostic_linear_linear_surface *surface, lib_u32 offset, lib_u32 bytes);
lib_status app_default_test_diagnostic_linear_linear_copy(app_default_test_diagnostic_linear_linear_surface *surface, kvm_types_window_frame_storage *writer,
    lib_bool full, lib_u32 *converted);

#endif
