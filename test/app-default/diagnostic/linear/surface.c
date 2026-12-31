#include "kvm/base/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "surface.h"

static lib_status app_default_test_diagnostic_linear_query(void *owner, lib_u32 address, lib_size bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    if (address < APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE || address - APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE >= APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES ||
        !bytes || bytes > APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES - (address - APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE))
        return LIB_STATUS_UNSUPPORTED;
    return LIB_STATUS_OK;
}

static const lib_u8 *app_default_test_diagnostic_linear_span(void *owner, lib_u32 address, lib_size bytes)
{
    app_default_test_diagnostic_linear_linear_surface *s = owner;
    if (app_default_test_diagnostic_linear_query(owner, address, bytes, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK)
        return LIB_NULL;
    return s->pixels + (address - APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE);
}

static lib_status app_default_test_diagnostic_linear_load(void *owner, lib_u32 address, lib_uptr out, lib_size bytes, lib_bool observe)
{
    const lib_u8 *source = app_default_test_diagnostic_linear_span(owner, address, bytes);
    (void)observe;
    if (!source) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(lib_uptr_to_pointer(out), source, bytes);
    return LIB_STATUS_OK;
}

void app_default_test_diagnostic_linear_linear_damage(app_default_test_diagnostic_linear_linear_surface *s, lib_u32 offset, lib_u32 bytes)
{
    if (!bytes || offset >= APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES || bytes > APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES - offset) return;
    const lib_u32 last = (offset + bytes - 1u) / 4096u;
    for (lib_u32 i = offset / 4096u; i <= last; ++i)
        s->dirty[i / 64u] |= (lib_u64)1u << (i % 64u);
}

static lib_status app_default_test_diagnostic_linear_store(void *owner, lib_u32 address, lib_uptr in, lib_size bytes)
{
    app_default_test_diagnostic_linear_linear_surface *s = owner;
    if (!app_default_test_diagnostic_linear_span(owner, address, bytes)) return LIB_STATUS_UNSUPPORTED;
    const lib_u32 offset = address - APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE;
    lib_memory_copy(s->pixels + offset, lib_uptr_to_pointer(in), bytes);
    app_default_test_diagnostic_linear_linear_damage(s, offset, (lib_u32)bytes);
    ++s->transfers;
    return LIB_STATUS_OK;
}

lib_status app_default_test_diagnostic_linear_linear_bind(app_default_test_diagnostic_linear_linear_surface *s, x86_core_base_machine_context *machine, lib_bool direct)
{
    const x86_core_base_machine_memory_device_route routes[] = {
        {APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES, {app_default_test_diagnostic_linear_load, app_default_test_diagnostic_linear_store, app_default_test_diagnostic_linear_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL},
        {APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BASE, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES, {app_default_test_diagnostic_linear_load, app_default_test_diagnostic_linear_store, app_default_test_diagnostic_linear_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY, LIB_NULL}
    };
    s->pixels = x86_core_base_machine_memory_allocate_pages(APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES, &s->allocation);
    if (!s->pixels) return LIB_STATUS_NO_MEMORY;
    lib_status status = x86_core_base_machine_install_memory_device_routes(machine, routes,
        direct ? 2u : 1u, LIB_NULL, LIB_NULL, s);
    if (status != LIB_STATUS_OK || !direct) return status;
    return x86_core_base_machine_set_memory_read_span(machine, s, app_default_test_diagnostic_linear_span);
}

void app_default_test_diagnostic_linear_linear_release(app_default_test_diagnostic_linear_linear_surface *s)
{
    lib_release(s->allocation);
    lib_memory_set(s, 0, sizeof(*s));
}

lib_status app_default_test_diagnostic_linear_linear_mode(app_default_test_diagnostic_linear_linear_surface *s, lib_u32 width, lib_u32 height, lib_u32 depth)
{
    if (!width || !height || (depth != 8u && depth != 16u && depth != 32u) ||
        width > APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES / (depth / 8u) / height)
        return LIB_STATUS_INVALID_ARGUMENT;
    s->width = width;
    s->height = height;
    s->depth = depth;
    lib_memory_set(s->writers, 0, sizeof(s->writers));
    lib_memory_set(s->dirty, 0xff, sizeof(s->dirty));
    return LIB_STATUS_OK;
}

/* Fixed grayscale, RGB565 or little-endian XRGB8888. */
static lib_u32 app_default_test_diagnostic_linear_convert(const lib_u8 *p, lib_u32 bytes)
{
    if (bytes == 1u) return *p * 0x010101u;
    if (bytes == 4u) return p[0] | ((lib_u32)p[1] << 8) | ((lib_u32)p[2] << 16);
    const lib_u32 v = p[0] | ((lib_u32)p[1] << 8);
    return ((v & 0xf800u) << 8) | ((v & 0x07e0u) << 5) | ((v & 31u) << 3);
}

lib_status app_default_test_diagnostic_linear_linear_copy(app_default_test_diagnostic_linear_linear_surface *s, kvm_types_window_frame_storage *writer,
    lib_bool full, lib_u32 *converted)
{
    lib_u32 slot = 0u;
    while (slot < 4u && s->writers[slot].slot && s->writers[slot].slot != writer) ++slot;
    if (slot == 4u || !s->depth) return LIB_STATUS_INVALID_STATE;
    lib_status status = kvm_base_window_frame_prepare_graphics(writer, s->width, s->height, s->width);
    if (status != LIB_STATUS_OK) return status;
    if (!s->writers[slot].slot) {
        s->writers[slot].slot = writer;
        full = LIB_TRUE;
    }

    const lib_u32 bytes = s->depth / 8u;
    const lib_u32 end = s->width * s->height * bytes;
    lib_u32 *out = writer->data.graphics->pixels;
    *converted = 0u;
    for (lib_u32 i = 0u; i < APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_PAGES / 64u; ++i) {
        for (lib_u32 j = 0u; j < 4u; ++j) s->writers[j].pending[i] |= s->dirty[i];
        s->dirty[i] = 0u;
        const lib_u64 bits = s->writers[slot].pending[i];
        s->writers[slot].pending[i] = 0u;
        if (!bits && !full) continue;
        for (lib_u32 bit = 0u; bit < 64u; ++bit) {
            const lib_u32 start = (i * 64u + bit) * 4096u;
            if (start >= end) break;
            if (!full && !(bits & ((lib_u64)1u << bit))) continue;
            const lib_u32 limit = end - start < 4096u ? end : start + 4096u;
            lib_u32 *target = out + start / bytes;
            for (lib_u32 k = start; k < limit; k += bytes)
                *target++ = app_default_test_diagnostic_linear_convert(s->pixels + k, bytes);
            *converted += (limit - start) / bytes;
        }
    }
    return LIB_STATUS_OK;
}
