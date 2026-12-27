#include "lib/types/test_interface.h"
#include "nxvm-product/composition/machine_interface.h"

static nxvm_machine_runtime_speed nxvm_product_test_composition_current = NXVM_MACHINE_RUNTIME_SPEED_STANDARD;

static lib_status nxvm_product_test_composition_information(const void *context, const void *machine,
    nxvm_product_composition_information *out_information)
{
    lib_test_assert(context == machine);
    *out_information = (nxvm_product_composition_information){
        .machine_name = "fixture", .cpu_name = "fixture-cpu",
        .memory_bytes = 1024u, .floppy_image_bytes = 512u,
        .floppy_media_inserted = LIB_TRUE, .fixed_disk_present = LIB_TRUE,
        .fixed_disk_cylinders = 2u, .fixed_disk_image_bytes = 2048u,
        .fixed_disk_media_connected = LIB_TRUE, .external_firmware = LIB_TRUE};
    return LIB_STATUS_OK;
}

static lib_status nxvm_product_test_composition_get_speed(const void *machine, nxvm_machine_runtime_speed *out_speed)
{
    lib_test_assert(machine == &nxvm_product_test_composition_current);
    *out_speed = nxvm_product_test_composition_current;
    return LIB_STATUS_OK;
}

static lib_status nxvm_product_test_composition_set_speed(void *machine, nxvm_machine_runtime_speed speed)
{
    lib_test_assert(machine == &nxvm_product_test_composition_current);
    nxvm_product_test_composition_current = speed;
    return LIB_STATUS_OK;
}

lib_i32 main(void)
{
    nxvm_product_composition_machine app = {
        .composition = {.machine = &nxvm_product_test_composition_current}, .context = &nxvm_product_test_composition_current,
        .information = nxvm_product_test_composition_information, .get_speed = nxvm_product_test_composition_get_speed, .set_speed = nxvm_product_test_composition_set_speed};
    nxvm_product_composition_information info = {0};
    nxvm_machine_runtime_speed speed;
    lib_test_assert(app.information(app.context, app.composition.machine, &info) == LIB_STATUS_OK);
    lib_test_assert(info.machine_name && info.cpu_name && info.memory_bytes == 1024u);
    lib_test_assert(info.floppy_image_bytes == 512u && info.floppy_media_inserted);
    lib_test_assert(info.fixed_disk_present && info.fixed_disk_cylinders == 2u);
    lib_test_assert(info.fixed_disk_image_bytes == 2048u && info.fixed_disk_media_connected);
    lib_test_assert(info.external_firmware);
    lib_test_assert(app.get_speed(app.composition.machine, &speed) == LIB_STATUS_OK);
    lib_test_assert(speed == NXVM_MACHINE_RUNTIME_SPEED_STANDARD);
    lib_test_assert(app.set_speed(app.composition.machine, NXVM_MACHINE_RUNTIME_SPEED_TURBO) == LIB_STATUS_OK);
    lib_test_assert(app.get_speed(app.composition.machine, &speed) == LIB_STATUS_OK);
    lib_test_assert(speed == NXVM_MACHINE_RUNTIME_SPEED_TURBO);
    return 0;
}
