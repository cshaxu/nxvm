#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "machine/driver.h"
#include "../core/machine_fixture_interface.h"
#include "machine/debug_interface.h"
#include "kvm/base/window_frame_interface.h"
#include "../../lib/storage/close_probe_interface.h"
#include "../../lib/storage/memory_interface.h"

static lib_bool app_nes_test_machine_frame_produced;

static lib_u8 app_nes_test_machine_fixture[16u + 131072u];
static lib_size app_nes_test_machine_fixture_size;

static void app_nes_test_machine_attach_fixture(void)
{
    lib_storage_test_attach("fixture.nes", app_nes_test_machine_fixture, sizeof(app_nes_test_machine_fixture));
    lib_storage_test_memory_init(app_nes_test_machine_fixture, sizeof(app_nes_test_machine_fixture), app_nes_test_machine_fixture_size);
}

static void app_nes_test_machine_make_fixture(void)
{
    app_nes_test_machine_fixture_size = 16u + 16384u;
    lib_memory_set(app_nes_test_machine_fixture, 0, app_nes_test_machine_fixture_size);
    app_nes_test_machine_fixture[0] = 'N'; app_nes_test_machine_fixture[1] = 'E'; app_nes_test_machine_fixture[2] = 'S'; app_nes_test_machine_fixture[3] = 0x1au;
    app_nes_test_machine_fixture[4] = 1u;
    app_nes_test_machine_fixture[16u + 0x3ffcu] = 0x00u;
    app_nes_test_machine_fixture[16u + 0x3ffdu] = 0x80u;
}

static void app_nes_test_machine_make_uxrom_fixture(void)
{
    lib_size prg_offset = 16u + 7u * 16384u;

    app_nes_test_machine_fixture_size = sizeof(app_nes_test_machine_fixture);
    lib_memory_set(app_nes_test_machine_fixture, 0, app_nes_test_machine_fixture_size);
    app_nes_test_machine_fixture[0] = 'N'; app_nes_test_machine_fixture[1] = 'E'; app_nes_test_machine_fixture[2] = 'S'; app_nes_test_machine_fixture[3] = 0x1au;
    app_nes_test_machine_fixture[4] = 8u;
    app_nes_test_machine_fixture[6] = 0x20u;
    app_nes_test_machine_fixture[prg_offset] = 0x4cu;
    app_nes_test_machine_fixture[prg_offset + 1u] = 0x00u;
    app_nes_test_machine_fixture[prg_offset + 2u] = 0xc0u;
    app_nes_test_machine_fixture[prg_offset + 0x3ffcu] = 0x00u;
    app_nes_test_machine_fixture[prg_offset + 0x3ffdu] = 0xc0u;
}

static void app_nes_test_machine_make_cnrom_fixture(void)
{
    lib_size prg_offset = 16u;

    app_nes_test_machine_fixture_size = 16u + 32768u + 8192u;
    lib_memory_set(app_nes_test_machine_fixture, 0, app_nes_test_machine_fixture_size);
    app_nes_test_machine_fixture[0] = 'N'; app_nes_test_machine_fixture[1] = 'E'; app_nes_test_machine_fixture[2] = 'S'; app_nes_test_machine_fixture[3] = 0x1au;
    app_nes_test_machine_fixture[4] = 2u; app_nes_test_machine_fixture[5] = 1u; app_nes_test_machine_fixture[6] = 0x30u;
    app_nes_test_machine_fixture[prg_offset] = 0x4cu;
    app_nes_test_machine_fixture[prg_offset + 1u] = 0x00u;
    app_nes_test_machine_fixture[prg_offset + 2u] = 0x80u;
    app_nes_test_machine_fixture[prg_offset + 0x7ffcu] = 0x00u;
    app_nes_test_machine_fixture[prg_offset + 0x7ffdu] = 0x80u;
}

static void app_nes_test_machine_reject_debug_packets(app_nes_machine_driver *driver)
{
    lib_u8 request[9] = {2u, 0u, APP_NES_MACHINE_DEBUG_OBSERVE};
    lib_u8 response[52];
    lib_size size = sizeof(response);

    lib_memory_set(response, 0x5au, sizeof(response));
    lib_test_assert(app_nes_machine_driver_execute_debug(driver, request, 8u,
        response, sizeof(response), &size) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(size == 0u && response[0] == 0x5au);
    request[0] = APP_NES_MACHINE_DEBUG_VERSION;
    request[4] = 1u;
    lib_test_assert(app_nes_machine_driver_execute_debug(driver, request, sizeof(request),
        response, sizeof(response), &size) == LIB_STATUS_INVALID_ARGUMENT);
    request[4] = 0u;
    lib_test_assert(app_nes_machine_driver_execute_debug(driver, request, 8u,
        response, sizeof(response) - 1u, &size) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(app_nes_machine_driver_execute_debug(driver, request, 8u,
        response, sizeof(response), &size) == LIB_STATUS_OK && size == sizeof(response));
}

int main(void)
{
    app_nes_machine_driver *driver = LIB_NULL;
    app_nes_core_machine *accepted;
    app_nes_core_observation observation;
    app_nes_core_machine_battery cartridge;
    lib_size index;
    static kvm_types_window_frame_storage frame;

    app_nes_test_machine_make_fixture();
    app_nes_test_machine_attach_fixture();
    lib_test_assert(app_nes_machine_driver_create(&driver, &(app_nes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_nes_machine_driver_set_media(driver, "fixture.nes", LIB_STORAGE_MEDIUM_READONLY));
    accepted = driver->machine;
    lib_test_assert(accepted != LIB_NULL);
    app_nes_test_machine_reject_debug_packets(driver);
    {
        kvm_types_input_event input = { .type = KVM_TYPES_EVENT_KEY };
        input.origin.identity = 101u;
        input.data.key.key = 'K'; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        app_nes_test_core_latch_buttons(driver->machine);
        lib_test_assert(app_nes_test_core_read_button(driver->machine) == 1u);
        input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        /* Both physical modifier sides and scan-less virtual/RDP keys map
         * through KVM's neutral virtual-key contract. */
        input.origin.identity = 101u;
        input.data.key.key = LIB_KEY_SHIFT; input.data.key.scan_code = 0x2au;
        input.data.key.flags = 0u; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.data.key.scan_code = 0x36u;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.data.key.scan_code = 0x2au; input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert((app_nes_test_core_live_buttons(driver->machine) & 0x04u) != 0u);
        input.data.key.scan_code = 0x36u;
        app_nes_machine_driver_deliver_input(driver, &input);
        app_nes_test_core_latch_buttons(driver->machine);
        lib_test_assert((app_nes_test_core_live_buttons(driver->machine) & 0x04u) == 0u);
        input.data.key.key = LIB_KEY_CONTROL; input.data.key.scan_code = 0x1du;
        input.data.key.flags = 0u; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.data.key.flags = LIB_KEY_FLAG_EXTENDED;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.data.key.flags = 0u; input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert((app_nes_test_core_live_buttons(driver->machine) & 0x02u) != 0u);
        input.data.key.flags = LIB_KEY_FLAG_EXTENDED;
        app_nes_machine_driver_deliver_input(driver, &input);
        app_nes_test_core_latch_buttons(driver->machine);
        lib_test_assert((app_nes_test_core_live_buttons(driver->machine) & 0x02u) == 0u);
        input.data.key.key = LIB_KEY_ALT; input.data.key.scan_code = 0x38u;
        input.data.key.flags = 0u; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.data.key.flags = LIB_KEY_FLAG_EXTENDED;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.data.key.flags = 0u; input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert((app_nes_test_core_live_buttons(driver->machine) & 0x01u) != 0u);
        input.data.key.flags = LIB_KEY_FLAG_EXTENDED;
        app_nes_machine_driver_deliver_input(driver, &input);
        app_nes_test_core_latch_buttons(driver->machine);
        lib_test_assert((app_nes_test_core_live_buttons(driver->machine) & 0x01u) == 0u);
        input.data.key.key = LIB_KEY_ALT; input.data.key.scan_code = 0u;
        input.data.key.flags = 0u; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert((app_nes_test_core_live_buttons(driver->machine) & 0x01u) != 0u);
        input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        app_nes_test_core_latch_buttons(driver->machine);
        lib_test_assert((app_nes_test_core_live_buttons(driver->machine) & 0x01u) == 0u);
        input.data.key.key = 'K'; input.data.key.pressed = 1u;
        input.origin.identity = 202u;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.origin.identity = 101u;
        input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        app_nes_test_core_latch_buttons(driver->machine);
        lib_test_assert(app_nes_test_core_read_button(driver->machine) == 1u);
        input.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
        input.origin.identity = 202u;
        app_nes_machine_driver_deliver_input(driver, &input);
        app_nes_test_core_latch_buttons(driver->machine);
        lib_test_assert(app_nes_test_core_read_button(driver->machine) == 0u);
        {
            static const struct { lib_u32 scalar; lib_u8 button; } text_map[] = {
                { '\r', 0x08u }, { '\n', 0x08u }, { 'w', 0x10u },
                { 's', 0x20u }, { 'a', 0x40u }, { 'd', 0x80u },
                { 'j', 0x02u }, { 'k', 0x01u }
            };
            input = (kvm_types_input_event) { .type = KVM_TYPES_EVENT_KEY, .data.key.pressed = LIB_TRUE };
            for (lib_u32 text_index = 0u;
                text_index < sizeof(text_map) / sizeof(text_map[0]); ++text_index) {
                input.data.key.scalar = text_map[text_index].scalar;
                app_nes_machine_driver_deliver_input(driver, &input);
                lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == text_map[text_index].button);
                lib_test_assert(app_nes_test_core_latch_buttons(driver->machine) == text_map[text_index].button);
                lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0u);
                lib_test_assert(app_nes_test_core_latch_buttons(driver->machine) == 0u);
            }
            input.data.key.pressed = LIB_FALSE;
            app_nes_machine_driver_deliver_input(driver, &input);
            lib_test_assert(app_nes_test_core_latch_buttons(driver->machine) == 0u);
        }
        {
            /* A physical make/break may both arrive before the NES next
             * samples $4016. Every controller binding must still be observed
             * once, just as a text-only record is. This includes the normal
             * LIB_KEY_ENTER path used by Win32/RDP. */
            static const struct { lib_key key; lib_u16 scan; lib_u32 flags; lib_u8 button; }
                physical_map[] = {
                    { 'K', 0x25u, 0u, 0x01u }, { LIB_KEY_ALT, 0x38u, 0u, 0x01u },
                    { 'J', 0x24u, 0u, 0x02u }, { LIB_KEY_CONTROL, 0x1du, 0u, 0x02u },
                    { LIB_KEY_SHIFT, 0x2au, 0u, 0x04u }, { LIB_KEY_ENTER, 0x1cu, 0u, 0x08u },
                    { 'W', 0x11u, 0u, 0x10u }, { 'S', 0x1fu, 0u, 0x20u },
                    { 'A', 0x1eu, 0u, 0x40u }, { 'D', 0x20u, 0u, 0x80u }
                };
            /* The modifier-side coverage above deliberately left short makes
             * pending; model the guest's next ordinary controller latch
             * before testing each independent input. */
            app_nes_test_core_latch_buttons(driver->machine);
            lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0u);
            input = (kvm_types_input_event) { .type = KVM_TYPES_EVENT_KEY, .origin.identity = 404u };
            for (lib_u32 key_index = 0u;
                key_index < sizeof(physical_map) / sizeof(physical_map[0]); ++key_index) {
                input.data.key.key = physical_map[key_index].key;
                input.data.key.scan_code = physical_map[key_index].scan;
                input.data.key.flags = physical_map[key_index].flags;
                input.data.key.pressed = 1u;
                app_nes_machine_driver_deliver_input(driver, &input);
                input.data.key.pressed = 0u;
                app_nes_machine_driver_deliver_input(driver, &input);
                lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == physical_map[key_index].button);
                lib_test_assert(app_nes_test_core_latch_buttons(driver->machine) == physical_map[key_index].button);
                lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0u);
            }
            input.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
            app_nes_machine_driver_deliver_input(driver, &input);
        }
        input.type = KVM_TYPES_EVENT_KEY;
        input.origin.identity = 101u;
        input.data.key.key = 'W'; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.origin.identity = 202u;
        input.data.key.key = 'S'; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0x30u);
        lib_test_assert(app_nes_test_core_latch_buttons(driver->machine) == 0x30u);
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0u);
        input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0x10u);
        input.origin.identity = 101u;
        input.data.key.key = 'A'; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        input.origin.identity = 202u;
        input.data.key.key = 'D'; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0xd0u);
        lib_test_assert(app_nes_test_core_latch_buttons(driver->machine) == 0xd0u);
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0x10u);
        input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0x50u);
        input.origin.identity = 303u;
        input.data.key.key = 'K'; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0x50u);
        /* A pause/stop sink requests this reset.  The first resumed run must
         * clear held state before guest code observes it, and queued releases
         * cannot recreate a retired held state. */
        input.origin.identity = 101u;
        input.data.key.key = 'K'; input.data.key.pressed = 1u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) != 0u);
        app_nes_machine_driver_request_input_reset(driver);
        input.data.key.pressed = 0u;
        app_nes_machine_driver_deliver_input(driver, &input);
        lib_test_assert(app_nes_machine_driver_run(driver));
        lib_test_assert(app_nes_test_core_live_buttons(driver->machine) == 0u);
    }
    for (index = 0u; index < 64u; ++index)
        lib_test_assert(app_nes_machine_driver_run(driver));
    lib_test_assert(app_nes_machine_driver_copy_frame(driver, &frame, &app_nes_test_machine_frame_produced) == LIB_STATUS_OK);
    lib_test_assert(app_nes_test_machine_frame_produced && frame.frame.graphics != LIB_NULL);
    lib_test_assert(frame.data.graphics->width == 256u && frame.data.graphics->height == 240u &&
        frame.data.graphics->stride == 256u);
    lib_test_assert(frame.data.graphics->pixels[0] == 0x666666u &&
        frame.data.graphics->pixels[256u * 239u + 255u] == 0x666666u);
    lib_test_assert(app_nes_machine_driver_copy_frame(driver, &frame, &app_nes_test_machine_frame_produced) == LIB_STATUS_OK && app_nes_test_machine_frame_produced == 0u);
    app_nes_test_core_begin_frame(driver->machine)[0] = 0x1c3u;
    lib_test_assert(app_nes_machine_driver_copy_frame(driver, &frame, &app_nes_test_machine_frame_produced) == LIB_STATUS_OK && app_nes_test_machine_frame_produced == 1u);
    /* Palette index 3 with every emphasis bit uses the immutable combined
     * attenuation table: 0x3b00a4 -> 0x21005c. */
    lib_test_assert(frame.data.graphics->pixels[0] == 0x21005cu);
    {
        lib_u8 request[16] = { APP_NES_MACHINE_DEBUG_VERSION, 0u, APP_NES_MACHINE_DEBUG_OUTPUT_SET, 0u, 8u };
        lib_u8 response[16]; lib_size response_size = 0u;
        request[8] = 1u;
        lib_test_assert(app_nes_machine_driver_execute_debug(driver, request, sizeof(request), response,
            sizeof(response), &response_size) == LIB_STATUS_OK && response_size == 12u);
        lib_test_assert(app_nes_machine_driver_copy_frame(driver, &frame, &app_nes_test_machine_frame_produced) == LIB_STATUS_OK &&
            app_nes_test_machine_frame_produced && frame.frame.graphics == LIB_NULL);
        lib_test_assert(frame.data.text->cells[0] == kvm_base_text_character(' ', 0u, KVM_TYPES_TEXT_NARROW) &&
            frame.data.text->cells[7] == kvm_base_text_character('-', 8u, KVM_TYPES_TEXT_NARROW) &&
            frame.data.text->font == LIB_NULL && kvm_base_text_frame_validate(frame.data.text) == LIB_STATUS_OK);
        request[8] = 2u;
        lib_test_assert(app_nes_machine_driver_execute_debug(driver, request, sizeof(request), response,
            sizeof(response), &response_size) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(driver->text_output);
        request[8] = 0u;
        lib_test_assert(app_nes_machine_driver_execute_debug(driver, request, sizeof(request), response,
            sizeof(response), &response_size) == LIB_STATUS_OK);
    }
    lib_test_assert(app_nes_machine_driver_set_media(driver, "fixture.nes", LIB_STORAGE_MEDIUM_READONLY));
    accepted = driver->machine;
    for (index = 0u; index < 64u; ++index)
        lib_test_assert(app_nes_machine_driver_run(driver));
    lib_test_assert(app_nes_machine_driver_copy_frame(driver, &frame, &app_nes_test_machine_frame_produced) == LIB_STATUS_OK && app_nes_test_machine_frame_produced == 1u);
    lib_storage_test_attach("missing.nes", LIB_NULL, 0u);
    lib_storage_test_reader_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(!app_nes_machine_driver_set_media(driver, "missing.nes", LIB_STORAGE_MEDIUM_READONLY));
    lib_storage_test_reader_status = LIB_STATUS_OK;
    lib_test_assert(driver->machine == accepted);
    app_nes_test_machine_make_uxrom_fixture();
    app_nes_test_machine_attach_fixture();
    lib_test_assert(app_nes_machine_driver_set_media(driver, "fixture.nes", LIB_STORAGE_MEDIUM_READONLY));
    accepted = driver->machine;
    lib_test_assert(app_nes_core_machine_battery_capture(accepted, &cartridge) == LIB_STATUS_OK);
    lib_test_assert(cartridge.mapper == 2u);
    for (index = 0u; index < 64u; ++index)
        lib_test_assert(app_nes_machine_driver_run(driver));
    lib_test_assert(app_nes_core_machine_observe(accepted, &observation) == LIB_STATUS_OK);
    lib_test_assert(!observation.trap_valid);
    app_nes_test_machine_make_cnrom_fixture();
    app_nes_test_machine_attach_fixture();
    lib_test_assert(app_nes_machine_driver_set_media(driver, "fixture.nes", LIB_STORAGE_MEDIUM_READONLY));
    accepted = driver->machine;
    lib_test_assert(app_nes_core_machine_battery_capture(accepted, &cartridge) == LIB_STATUS_OK);
    lib_test_assert(cartridge.mapper == 3u);
    for (index = 0u; index < 64u; ++index)
        lib_test_assert(app_nes_machine_driver_run(driver));
    lib_test_assert(app_nes_core_machine_observe(accepted, &observation) == LIB_STATUS_OK);
    lib_test_assert(!observation.trap_valid);
    lib_test_assert(!app_nes_machine_driver_set_media(driver, "fixture.nes", LIB_STORAGE_MEDIUM_DIRECT));
    lib_test_assert(driver->machine == accepted);
    lib_test_assert(app_nes_machine_driver_set_media(driver, LIB_NULL, LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(driver->machine == LIB_NULL);
    lib_test_assert(app_nes_machine_driver_destroy(driver) == LIB_STATUS_OK);
    return 0;
}
