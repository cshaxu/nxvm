#include "kvm/base/frame_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "video_rom_fixture.h"
#include "lib/storage/file_interface.h"

static lib_bool app_mynes_test_integration_frame_produced;

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-visual-rom-fixture.nes"
#define APP_MYNES_TEST_INTEGRATION_COLOR_IDLE 0x64b0ffu
#define APP_MYNES_TEST_INTEGRATION_COLOR_A 0x5ce430u

static void app_mynes_test_integration_write_fixture(void)
{
    lib_u8 bytes[16u + 16384u];
    lib_storage_file_writer *writer = LIB_NULL;
    /* This NROM owns no external bytes.  It writes a solid tile into CHR-RAM,
     * enables the background and repeatedly changes palette entry $3f01 from
     * the serial controller-A bit.  The zeroed nametable therefore fills the
     * visible background with tile zero. */
    static const lib_u8 program[] = {
        0x78u,
        0xa9u, 0u, 0x8du, 0u, 0x20u,
        0xa9u, 0x3fu, 0x8du, 6u, 0x20u,
        0xa9u, 0u, 0x8du, 6u, 0x20u,
        0xa9u, 0x0fu, 0x8du, 7u, 0x20u,
        0xa9u, 0x21u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 6u, 0x20u,
        0xa9u, 0u, 0x8du, 6u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0xffu, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0u, 0x8du, 7u, 0x20u,
        0xa9u, 0x0au, 0x8du, 1u, 0x20u,
        /* loop at $8079: latch pad, retain A in zero page, write $3f01. */
        0xa9u, 1u, 0x8du, 0x16u, 0x40u,
        0xa9u, 0u, 0x8du, 0x16u, 0x40u,
        0xadu, 0x16u, 0x40u, 0x29u, 1u, 0xf0u, 4u,
        0xa9u, 0x2au, 0xd0u, 2u, 0xa9u, 0x21u,
        0x85u, 0u,
        0xa9u, 0x3fu, 0x8du, 6u, 0x20u,
        0xa9u, 1u, 0x8du, 6u, 0x20u,
        0xa5u, 0u, 0x8du, 7u, 0x20u,
        0x4cu, 0x79u, 0x80u
    };

    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u;
    lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(lib_storage_file_writer_open(APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, sizeof(bytes)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
}

static lib_u32 app_mynes_test_integration_pixel_rgb(const kvm_types_window_frame_storage *frame, lib_u32 pixel)
{
    return frame->data.graphics->pixels[pixel];
}

static void app_mynes_test_integration_prove_window(void)
{
    app_mynes_machine_driver *driver = LIB_NULL;
    static kvm_types_window_frame_storage frame;
    kvm_types_input_event input = { .type = KVM_TYPES_EVENT_KEY, .origin.identity = 1u };

    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_set_media(driver, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_test_integration_run_frame(driver);
    lib_test_assert(!app_mynes_test_core_state(app_mynes_test_machine_driver_core(driver)).trap_valid);
    app_mynes_test_core_check_visual_rom(app_mynes_test_machine_driver_core(driver));
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_test_integration_frame_produced && frame.frame.graphics);
    lib_test_assert(frame.data.graphics->width == 256u && frame.data.graphics->height == 240u);
    lib_test_assert(app_mynes_test_integration_pixel_rgb(&frame, 9u) == APP_MYNES_TEST_INTEGRATION_COLOR_IDLE);
    input.data.key.key = 'K'; input.data.key.pressed = 1u;
    app_mynes_machine_driver_deliver_input(driver, &input);
    app_mynes_test_integration_run_frame(driver);
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_test_integration_pixel_rgb(&frame, 9u) == APP_MYNES_TEST_INTEGRATION_COLOR_A);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
}

static void app_mynes_test_integration_prove_console(void)
{
    app_mynes_machine_driver *driver = LIB_NULL;
    static kvm_types_window_frame_storage frame;
    kvm_types_input_event input = { .type = KVM_TYPES_EVENT_KEY, .origin.identity = 2u };
    kvm_types_text_cell idle;

    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { .text_output = LIB_TRUE }) ==
        LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_set_media(driver, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_test_integration_run_frame(driver);
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_test_integration_frame_produced && !frame.frame.graphics);
    lib_test_assert(frame.data.text->text_columns == 80u && frame.data.text->text_rows == 25u);
    lib_test_assert(kvm_base_text_symbol(frame.data.text->cells[0]) == ' ');
    idle = frame.data.text->cells[7];
    input.data.key.key = 'K'; input.data.key.pressed = 1u;
    app_mynes_machine_driver_deliver_input(driver, &input);
    app_mynes_test_integration_run_frame(driver);
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK);
    lib_test_assert(frame.data.text->cells[7] != idle);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
}

int main(void)
{
    app_mynes_test_integration_write_fixture();
    app_mynes_test_integration_prove_window();
    app_mynes_test_integration_prove_console();
    return 0;
}
