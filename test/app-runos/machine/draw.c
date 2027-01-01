#include "lib/types/memory_interface.h"
#include "machine/driver_interface.h"
#include "lib/types/test_interface.h"

static app_runos_machine_history app_runos_test_machine_history;

static void app_runos_test_machine_verify_row(kvm_base_frame_exchange *frames, const ibmpc_hardware_chips_svga_raster *view,
    const lib_u32 *ramp, const lib_u32 expected[4])
{
    lib_bool produced;
    kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(app_runos_machine_scanout(&app_runos_test_machine_history, writer,
        view, ramp, LIB_NULL, &produced) == LIB_STATUS_OK && produced);
    for (unsigned i = 0; i < 4u; ++i)
        lib_test_assert(writer->frame.graphics->pixels[i] == expected[i]);
    kvm_base_frame_exchange_publish(frames);
    writer = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(app_runos_machine_scanout(&app_runos_test_machine_history, writer,
        view, ramp, LIB_NULL, &produced) == LIB_STATUS_OK && !produced);
}

static void app_runos_test_machine_formats(kvm_base_frame_exchange *frames)
{
    const lib_u32 colors[] = {0x112233u, 0xabcdefu, 0x123456u, 0xffffffu};
    const lib_u32 indexed[] = {0x03020100u};
    ibmpc_hardware_chips_svga_raster view = {indexed, colors, 4u, 1u, 4u, 8u};
    app_runos_test_machine_verify_row(frames, &view, LIB_NULL, colors);
    const lib_u32 rgb16[] = {0x07e0f800u, 0xffff001fu};
    view = (ibmpc_hardware_chips_svga_raster){rgb16, LIB_NULL, 4u, 1u, 4u, 16u};
    app_runos_test_machine_verify_row(frames, &view, LIB_NULL, (lib_u32[]){0xff0000u, 0x00ff00u, 0xffu, 0xffffffu});
    const lib_u32 ramp[APP_RUNOS_BOARD_GAMMA_ENTRIES] = {0x304050u, [255] = 0x778899u};
    app_runos_test_machine_verify_row(frames, &view, ramp,
        (lib_u32[]){0x774050u, 0x308850u, 0x304099u, 0x778899u});
}

static void app_runos_test_machine_gamma(kvm_base_frame_exchange *frames)
{
    const lib_u32 pixels[] = {0xff0102ffu, 0x7fff0102u, 0x000201u, 0};
    const ibmpc_hardware_chips_svga_raster view = {pixels, LIB_NULL, 4u, 1u, 4u, 32u};
    lib_u32 ramp[APP_RUNOS_BOARD_GAMMA_ENTRIES] = {0x304050u, 0x112233u, 0x445566u, [255] = 0x778899u};
    const lib_u32 raw[] = {0x0102ffu, 0xff0102u, 0x000201u, 0};
    app_runos_test_machine_verify_row(frames, &view, LIB_NULL, raw);
    app_runos_test_machine_verify_row(frames, &view, ramp,
        (lib_u32[]){0x115599u, 0x772266u, 0x305533u, 0x304050u});
    ramp[1] = 0x998877u;
    app_runos_test_machine_verify_row(frames, &view, ramp,
        (lib_u32[]){0x995599u, 0x778866u, 0x305577u, 0x304050u});
    app_runos_test_machine_verify_row(frames, &view, LIB_NULL, raw);
}

static void app_runos_test_machine_packed_colors(kvm_base_frame_exchange *frames)
{
    static lib_u32 pixels[258u * 256u / 2u];
    const ibmpc_hardware_chips_svga_raster view = {pixels, LIB_NULL, 257u, 256u, 258u, 16u};
    for (unsigned i = 0; i < 258u * 256u; ++i) {
        const lib_u16 color = (lib_u16)(i / 258u * 256u + i % 258u);
        lib_memory_copy((lib_u8 *)pixels + 2u * i, &color, 2u);
    }
    kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(frames);
    lib_bool produced;
    lib_test_assert(app_runos_machine_scanout(&app_runos_test_machine_history, writer,
        &view, LIB_NULL, LIB_NULL, &produced) == LIB_STATUS_OK && produced);
    for (unsigned i = 0; i < 257u * 256u; ++i) {
        const lib_u16 v = (lib_u16)(i / 257u * 256u + i % 257u);
        const lib_u32 expected = ((v >> 11) * 255u / 31u << 16) |
            (((v >> 5) & 63u) * 255u / 63u << 8) | ((v & 31u) * 255u / 31u);
        lib_test_assert(writer->frame.graphics->pixels[i] == expected);
    }
    kvm_base_frame_exchange_publish(frames);
    writer = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(app_runos_machine_scanout(&app_runos_test_machine_history, writer,
        &view, LIB_NULL, LIB_NULL, &produced) == LIB_STATUS_OK && !produced);
    pixels[127] ^= 0x80000000u;
    lib_test_assert(app_runos_machine_scanout(&app_runos_test_machine_history, writer,
        &view, LIB_NULL, LIB_NULL, &produced) == LIB_STATUS_OK && produced);
}

static void app_runos_test_machine_sparse_rows(kvm_base_frame_exchange *frames)
{
    lib_u32 pixels[18] = {1u, 0u, 0u, 0u, 0u, 0u, 2u, 0u, 0u, 0u, 0u, 0u, 3u};
    const ibmpc_hardware_chips_svga_raster view = {pixels, LIB_NULL, 5u, 3u, 6u, 32u};
    lib_bool produced;
    for (unsigned n = 0; n < 12u; ++n) {
        pixels[6u * (n % 3u) + 4u] = 0xff000004u + n;
        kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(frames);
        lib_test_assert(app_runos_machine_scanout(&app_runos_test_machine_history, writer,
            &view, LIB_NULL, LIB_NULL, &produced) == LIB_STATUS_OK && produced);
        for (unsigned y = 0; y < 3u; ++y) {
            const lib_u32 *row = writer->frame.graphics->pixels + y * 5u;
            lib_test_assert(row[0] == y + 1u && row[4] == (pixels[y * 6u + 4u] & 0xffffffu));
        }
        writer->frame.sequence = n + 1u;
        kvm_base_frame_exchange_publish(frames);
    }
    pixels[5] = 1u;
    pixels[16] &= 0xffffffu;
    kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(app_runos_machine_scanout(&app_runos_test_machine_history, writer,
        &view, LIB_NULL, LIB_NULL, &produced) == LIB_STATUS_OK && !produced);
}

int main(void)
{
    kvm_base_frame_exchange *frames = LIB_NULL;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_window_frame_storage),
        kvm_base_window_frame_retire, &frames) == LIB_STATUS_OK);
    app_runos_test_machine_formats(frames);
    app_runos_test_machine_gamma(frames);
    app_runos_test_machine_sparse_rows(frames);
    app_runos_test_machine_packed_colors(frames);
    kvm_base_window_frame_release(&app_runos_test_machine_history.previous);
    kvm_base_frame_exchange_destroy(frames);
    return 0;
}
