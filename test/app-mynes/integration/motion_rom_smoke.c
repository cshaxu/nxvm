#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "video_rom_fixture.h"
#include "lib/storage/file_interface.h"

static lib_bool app_mynes_test_integration_frame_produced;

#define APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH "mynes-motion-rom-fixture.nes"

static void app_mynes_test_integration_write_fixture(void)
{
    lib_u8 bytes[16u + 16384u];
    lib_u8 program[1024];
    lib_storage_file_writer *writer = LIB_NULL;
    lib_u32 size = 0u;
    lib_u32 loop;
    lib_u32 branch;
    lib_u32 idle;
    lib_u32 index;

    /* The program owns every byte: tile zero is palette color one, tile one
     * is palette color two, and sprite tile one uses sprite palette color one.
     * A changes scroll X from zero to eight and moves the sprite from X=0 to 16. */
    app_mynes_test_integration_emit(program, &size, 0x78u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2000u);
    app_mynes_test_integration_ppu_address(program, &size, 0x3f00u);
    app_mynes_test_integration_load_store(program, &size, 0x0fu, 0x2007u);
    app_mynes_test_integration_load_store(program, &size, 0x21u, 0x2007u);
    app_mynes_test_integration_load_store(program, &size, 0x22u, 0x2007u);
    app_mynes_test_integration_load_store(program, &size, 0x23u, 0x2007u);
    app_mynes_test_integration_ppu_address(program, &size, 0x3f11u);
    app_mynes_test_integration_load_store(program, &size, 0x19u, 0x2007u);
    app_mynes_test_integration_ppu_address(program, &size, 0x0000u);
    for (index = 0u; index < 8u; ++index) app_mynes_test_integration_load_store(program, &size, 0xffu, 0x2007u);
    for (index = 0u; index < 8u; ++index) app_mynes_test_integration_load_store(program, &size, 0u, 0x2007u);
    app_mynes_test_integration_ppu_address(program, &size, 0x0010u);
    for (index = 0u; index < 8u; ++index) app_mynes_test_integration_load_store(program, &size, 0u, 0x2007u);
    for (index = 0u; index < 8u; ++index) app_mynes_test_integration_load_store(program, &size, 0xffu, 0x2007u);
    app_mynes_test_integration_ppu_address(program, &size, 0x2000u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2007u);
    app_mynes_test_integration_load_store(program, &size, 1u, 0x2007u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2003u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2004u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2004u);
    for (index = 1u; index < 64u; ++index) {
        app_mynes_test_integration_load_store(program, &size, (lib_u8)(index * 4u), 0x2003u);
        app_mynes_test_integration_load_store(program, &size, 20u, 0x2004u);
    }
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2004u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2004u);
    app_mynes_test_integration_load_store(program, &size, 0x1eu, 0x2001u);
    loop = size;
    app_mynes_test_integration_load_store(program, &size, 1u, 0x4016u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x4016u);
    app_mynes_test_integration_emit(program, &size, 0xadu); app_mynes_test_integration_emit(program, &size, 0x16u); app_mynes_test_integration_emit(program, &size, 0x40u);
    app_mynes_test_integration_emit(program, &size, 0x29u); app_mynes_test_integration_emit(program, &size, 1u);
    branch = size; app_mynes_test_integration_emit(program, &size, 0xf0u); app_mynes_test_integration_emit(program, &size, 0u);
    app_mynes_test_integration_load_store(program, &size, 8u, 0x2005u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2005u);
    app_mynes_test_integration_load_store(program, &size, 3u, 0x2003u);
    app_mynes_test_integration_load_store(program, &size, 16u, 0x2004u);
    app_mynes_test_integration_emit(program, &size, 0x4cu); app_mynes_test_integration_emit(program, &size, (lib_u8)loop);
    app_mynes_test_integration_emit(program, &size, (lib_u8)(0x80u + (loop >> 8u)));
    idle = size;
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2005u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2005u);
    app_mynes_test_integration_load_store(program, &size, 3u, 0x2003u);
    app_mynes_test_integration_load_store(program, &size, 0u, 0x2004u);
    app_mynes_test_integration_emit(program, &size, 0x4cu); app_mynes_test_integration_emit(program, &size, (lib_u8)loop);
    app_mynes_test_integration_emit(program, &size, (lib_u8)(0x80u + (loop >> 8u)));
    program[branch + 1u] = (lib_u8)(idle - (branch + 2u));

    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u;
    lib_memory_copy(bytes + 16u, program, size);
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(lib_storage_file_writer_open(APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_FILE_WRITER_TRUNCATE,
        &writer) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_write(writer, bytes, sizeof(bytes)) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_writer_close(&writer) == LIB_STATUS_OK);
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
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK && !frame.frame.graphics);
    idle = frame.data.text->cells[7u];
    input.data.key.key = 'K'; input.data.key.pressed = 1u;
    app_mynes_machine_driver_deliver_input(driver, &input);
    app_mynes_test_integration_run_fresh_frames(driver, 2u);
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK && !frame.frame.graphics);
    lib_test_assert(frame.data.text->cells[7u] != idle);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
}

int main(void)
{
    app_mynes_machine_driver *driver = LIB_NULL;
    static kvm_types_window_frame_storage frame;
    kvm_types_input_event input = { .type = KVM_TYPES_EVENT_KEY, .origin.identity = 1u };

    app_mynes_test_integration_write_fixture();
    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_set_media(driver, APP_MYNES_TEST_INTEGRATION_FIXTURE_PATH, LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_test_integration_run_frame(driver);
    app_mynes_test_integration_run_fresh_frames(driver, 2u);
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK && frame.frame.graphics);
    lib_test_assert(app_mynes_test_integration_rgb_at(&frame, 0u, 1u) == 0x388700u);
    lib_test_assert(app_mynes_test_integration_rgb_at(&frame, 8u, 1u) == 0x9290ffu);
    input.data.key.key = 'K'; input.data.key.pressed = 1u;
    app_mynes_machine_driver_deliver_input(driver, &input);
    app_mynes_test_integration_run_fresh_frames(driver, 2u);
    lib_test_assert(!app_mynes_test_core_state(app_mynes_test_machine_driver_core(driver)).trap_valid);
    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_integration_frame_produced) == LIB_STATUS_OK && frame.frame.graphics);
    lib_test_assert(app_mynes_test_integration_rgb_at(&frame, 0u, 1u) == 0x9290ffu);
    lib_test_assert(app_mynes_test_integration_rgb_at(&frame, 16u, 1u) == 0x388700u);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    app_mynes_test_integration_prove_console();
    return 0;
}
