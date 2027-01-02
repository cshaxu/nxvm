#include "kvm/base/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "app-ob300/ob300_board_interface.h"
#include "app-ob300/ob300_machine_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "x86-debug/product/protocol_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "../card_fixture_interface.h"

static x86_debug_response app_ob300_test_integration_machine_debug(const emulator_machine_driver *driver,
    x86_debug_request request)
{
    x86_debug_response response;
    lib_size used = 0u;

    lib_test_assert(driver->execute_debug(driver->context, &request, sizeof(request), &response,
        sizeof(response), &used) == LIB_STATUS_OK && used == sizeof(response));
    return response;
}

static void app_ob300_test_integration_machine_display(const emulator_machine_driver *driver)
{
    kvm_types_window_frame_storage frame = {0};
    lib_bool produced = LIB_TRUE;

    lib_test_assert(driver->copy_frame(driver->context, &frame, &produced) ==
        LIB_STATUS_OK && !produced);
    for (lib_size i = 0u; i < sizeof(app_ob300_test_planar_mode_writes) / sizeof(app_ob300_test_planar_mode_writes[0]); ++i)
        (void)app_ob300_test_integration_machine_debug(driver, (x86_debug_request){.operation = X86_DEBUG_WRITE_PORT,
            .port = app_ob300_test_planar_mode_writes[i].port, .address = app_ob300_test_planar_mode_writes[i].value, .bytes = 1u});
    (void)app_ob300_test_integration_machine_debug(driver, (x86_debug_request){.operation = X86_DEBUG_WRITE_LINEAR,
        .address = 0xa0000u, .bytes = 1u, .data = {0x80u}});
    /* Wait past the Machine's existing host display cadence. */
    lib_base_sync_sleep_milliseconds(20u);
    lib_test_assert(driver->copy_frame(driver->context, &frame, &produced) ==
        LIB_STATUS_OK && produced);
    lib_test_assert(frame.frame.graphics != LIB_NULL && frame.frame.text == LIB_NULL &&
        frame.frame.graphics->width == 640u && frame.frame.graphics->height == 480u);
    lib_test_assert(frame.frame.graphics->pixels[0] == 0xffffffu &&
        frame.frame.graphics->pixels[1] == 0u);
    kvm_base_window_frame_release(&frame);
}

static void app_ob300_test_integration_stop_machine_on_debug_completion(void *owner)
{
    const emulator_machine_driver *driver = owner;

    if (driver->take_debug_stop(driver->context))
        driver->request_stop(driver->context);
}

static void app_ob300_test_integration_machine_disk(emulator_machine_driver *driver, lib_u8 first_byte)
{
    static const struct {
        lib_u16 port;
        lib_u8 value;
    } read_chs[] = {
        {0x1f6u, 0xa0u}, {0x1f2u, 1u}, {0x1f3u, 1u},
        {0x1f4u, 0u}, {0x1f5u, 0u}, {0x1f7u, 0x20u}
    };
    x86_debug_response response;

    for (lib_size i = 0u; i < sizeof(read_chs) / sizeof(read_chs[0]); ++i)
        (void)app_ob300_test_integration_machine_debug(driver, (x86_debug_request){.operation = X86_DEBUG_WRITE_PORT,
            .port = read_chs[i].port, .address = read_chs[i].value, .bytes = 1u});
    (void)app_ob300_test_integration_machine_debug(driver, (x86_debug_request){.operation = X86_DEBUG_SET_EXECUTION_PLAN,
        .execution_kind = X86_DEBUG_EXECUTION_TRACE, .instruction_count = 1u});
    driver->set_executor_callback(driver->context, app_ob300_test_integration_stop_machine_on_debug_completion, driver);
    lib_test_assert(driver->run(driver->context));
    driver->set_executor_callback(driver->context, LIB_NULL, LIB_NULL);
    response = app_ob300_test_integration_machine_debug(driver, (x86_debug_request){.operation = X86_DEBUG_GET_EXECUTION_RESULT});
    lib_test_assert(response.enabled && response.value == 1u);
    response = app_ob300_test_integration_machine_debug(driver, (x86_debug_request){.operation = X86_DEBUG_READ_PORT,
        .port = 0x3f6u, .bytes = 1u});
    lib_test_assert((response.value & 0x09u) == 0x08u);
    response = app_ob300_test_integration_machine_debug(driver, (x86_debug_request){.operation = X86_DEBUG_READ_PORT,
        .port = 0x1f0u, .bytes = 1u});
    lib_test_assert((response.value & 0xffu) == first_byte);
}

static void app_ob300_test_integration_machine(const lib_u8 *card)
{
    const char *path = "myob300-machine-smoke-card.bin";
    const char *disk_path = "myob300-machine-smoke-disk.img";
    const lib_u8 sector[512] = {0x5au, 0xa5u};
    const ibmpc_machine_runtime_config config = {
        .fixed_disk_image = {disk_path},
        .fixed_disk_mode = {LIB_STORAGE_MEDIUM_READONLY}
    };
    const x86_debug_request request = {
        .operation = X86_DEBUG_READ_LINEAR, .address = 0xe0000u, .bytes = 2u
    };
    ibmpc_machine_runtime_construction construction;
    ibmpc_machine_runtime_instance *machine = LIB_NULL;
    ibmpc_machine_runtime_reset_vector reset;
    emulator_machine_driver driver;
    x86_debug_response response;
    lib_u8 cmos[IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES];
    lib_c_file *file = lib_c_fopen(path, "wb");

    lib_test_assert(file != LIB_NULL);
    lib_test_assert(lib_c_fwrite(card, 1u, 1u, file) == 1u);
    lib_test_assert(lib_c_fclose(file) == 0);
    lib_test_assert(app_ob300_machine_prepare(&config, path, &construction) ==
        LIB_STATUS_INVALID_ARGUMENT && construction.profile.context == LIB_NULL);
    file = lib_c_fopen(path, "wb");
    lib_test_assert(file != LIB_NULL);
    lib_test_assert(lib_c_fwrite(card, 1u, APP_OB300_SYSTEM_CARD_BYTES, file) ==
        APP_OB300_SYSTEM_CARD_BYTES);
    lib_test_assert(lib_c_fclose(file) == 0);
    lib_test_assert(app_ob300_machine_prepare(&config, path, &construction) == LIB_STATUS_OK);
    lib_test_assert(lib_c_remove(path) == 0);
    file = lib_c_fopen(disk_path, "wb");
    lib_test_assert(file != LIB_NULL);
    lib_test_assert(lib_c_fwrite(sector, 1u, sizeof(sector), file) == sizeof(sector));
    lib_test_assert(lib_c_fclose(file) == 0);
    lib_test_assert(ibmpc_machine_runtime_create(&config, &construction, &machine) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_runtime_get_reset_vector(machine, &reset) == LIB_STATUS_OK &&
        reset.cs == 0xf000u && reset.ip == 0xfff0u);
    lib_test_assert(ibmpc_machine_runtime_describe_emulator_driver(machine, &driver) == LIB_STATUS_OK);
    lib_test_assert(driver.reset(driver.context));
    driver.deliver_input(driver.context, &(kvm_types_input_event){.type = KVM_TYPES_EVENT_MOUSE,
        .data.mouse = {.delta_x = -4, .delta_y = -2, .relative = LIB_TRUE}});
    const x86_debug_request mouse_x = {.operation = X86_DEBUG_READ_PORT, .port = 0x238u, .bytes = 1u};
    const x86_debug_request mouse_y = {.operation = X86_DEBUG_READ_PORT, .port = 0x23au, .bytes = 1u};
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, mouse_x).value == 16u);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, mouse_y).value == 0xfbu);
    driver.deliver_input(driver.context, &(kvm_types_input_event){.type = KVM_TYPES_EVENT_MOUSE,
        .data.mouse = {.delta_x = LIB_INT32_MIN, .delta_y = LIB_INT32_MAX, .relative = LIB_TRUE}});
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, mouse_x).value == 0x31u);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, (x86_debug_request){.operation = X86_DEBUG_READ_PORT,
        .port = 0x239u, .bytes = 1u}).value == 1u);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, mouse_y).value == 178u);
    driver.deliver_input(driver.context, &(kvm_types_input_event){.type = KVM_TYPES_EVENT_MOUSE,
        .data.mouse = {.delta_x = LIB_INT32_MAX, .delta_y = LIB_INT32_MIN, .relative = LIB_TRUE}});
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, mouse_x).value == 28u);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, mouse_y).value == 66u);
    lib_test_assert(driver.reset(driver.context));
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, mouse_x).value == 0u);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, mouse_y).value == 0u);
    response = app_ob300_test_integration_machine_debug(&driver, request);
    lib_test_assert(response.bytes == 2u && response.data[0] == 0x55u && response.data[1] == 0xaau);
    (void)app_ob300_test_integration_machine_debug(&driver, (x86_debug_request){.operation = X86_DEBUG_WRITE_PORT,
        .port = 0xfbu, .bytes = 1u});
    (void)app_ob300_test_integration_machine_debug(&driver, (x86_debug_request){.operation = X86_DEBUG_WRITE_PORT,
        .port = 0xecu, .address = 0x02u, .bytes = 1u});
    const x86_debug_request power_sense = {.operation = X86_DEBUG_READ_PORT,
        .port = 0xedu, .bytes = 1u};
    kvm_types_input_event power = {.type = KVM_TYPES_EVENT_KEY, .origin.identity = 1u,
        .data.key = {.key = 'O', .scan_code = 0x18u, .pressed = LIB_TRUE}};
    const lib_u8 chord = LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT;

    driver.deliver_input(driver.context, &power);
    power.data.key.modifiers = chord;
    driver.deliver_input(driver.context, &power);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, power_sense).value == 0u);
    power.data.key.pressed = LIB_FALSE;
    driver.deliver_input(driver.context, &power);

    power.data.key.pressed = LIB_TRUE;
    driver.deliver_input(driver.context, &power);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, power_sense).value == 0x10u);
    power.data.key.modifiers = 0u;
    driver.deliver_input(driver.context, &power);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, power_sense).value == 0x10u);
    power.data.key.pressed = LIB_FALSE;
    driver.deliver_input(driver.context, &power);
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, power_sense).value == 0u);

    driver.deliver_input(driver.context, &(kvm_types_input_event){.type = KVM_TYPES_EVENT_KEY,
        .data.key = {.key = LIB_KEY_F13, .pressed = LIB_TRUE}});
    lib_test_assert(app_ob300_test_integration_machine_debug(&driver, power_sense).value == 0u);
    (void)app_ob300_test_integration_machine_debug(&driver, (x86_debug_request){.operation = X86_DEBUG_WRITE_PORT,
        .port = 0xecu, .address = 0x35u, .bytes = 1u});
    response = app_ob300_test_integration_machine_debug(&driver, (x86_debug_request){.operation = X86_DEBUG_READ_PORT,
        .port = 0xedu, .bytes = 1u});
    lib_test_assert((response.value & 0x18u) == 0x18u);
    app_ob300_test_integration_machine_disk(&driver, sector[0]);
    (void)app_ob300_test_integration_machine_debug(&driver, (x86_debug_request){.operation = X86_DEBUG_WRITE_PORT,
        .port = 0x70u, .address = 0xf8u, .bytes = 1u});
    (void)app_ob300_test_integration_machine_debug(&driver, (x86_debug_request){.operation = X86_DEBUG_WRITE_PORT,
        .port = 0x71u, .address = 0x5cu, .bytes = 1u});
    lib_test_assert(ibmpc_machine_runtime_capture_cmos(machine, cmos, sizeof(cmos)) == LIB_STATUS_OK &&
        cmos[0x78u] == 0x5cu && cmos[0x38u] == 0u);
    app_ob300_test_integration_machine_display(&driver);
    ibmpc_machine_runtime_destroy(machine);
    lib_test_assert(lib_c_remove(disk_path) == 0);
}

int main(void)
{
    static lib_u8 image[APP_OB300_SYSTEM_CARD_BYTES];
    app_ob300_test_card_image(image);
    app_ob300_test_integration_machine(image);
    return 0;
}
