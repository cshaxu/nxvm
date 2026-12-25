#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "machine/driver_interface.h"
#include "emulator/machine/machine_interface.h"
#include "emulator/product/composition_interface.h"
#include "emulator/session/session_interface.h"
#include "lib/types/file_interface.h"

static lib_status app_mynes_test_product_save_status;
static lib_u32 app_mynes_test_product_save_calls;
static lib_u32 app_mynes_test_product_media_calls;

static lib_status app_mynes_test_product_save_battery(app_mynes_machine_driver *driver, const char *path)
{
    lib_test_assert(driver != LIB_NULL && path != LIB_NULL);
    ++app_mynes_test_product_save_calls;
    return app_mynes_test_product_save_status;
}

static lib_bool app_mynes_test_product_set_media(emulator_machine *machine, const char *path,
    lib_storage_medium_mode mode)
{
    ++app_mynes_test_product_media_calls;
    return emulator_machine_set_removable_media(machine, path, mode);
}

/* Substitute only existing boundaries, to observe whether a failed save can
 * reach the destructive media operation. No production test API is added. */
#define app_mynes_machine_driver_save_battery_ram app_mynes_test_product_save_battery
#define emulator_machine_set_removable_media app_mynes_test_product_set_media
#include "product/composition.c"
#undef emulator_machine_set_removable_media
#undef app_mynes_machine_driver_save_battery_ram


int main(void)
{
    app_mynes_product_composition *composition = lib_allocate_zero(1u, sizeof(*composition));
    emulator_machine_driver driver;
    emulator_machine *machine = LIB_NULL;
    lib_test_assert(composition != LIB_NULL);
    lib_test_assert(app_mynes_machine_driver_create(&composition->driver,
        &(app_mynes_machine_driver_options){0}) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_make_driver(composition->driver, &driver) == LIB_STATUS_OK);
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_product_composition_bind_machine(composition, machine) == LIB_STATUS_OK);
    lib_memory_copy(composition->battery_path, "previous.sav", sizeof("previous.sav"));

    app_mynes_test_product_save_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(!app_mynes_product_composition_set_media(composition, LIB_NULL));
    lib_test_assert(app_mynes_test_product_save_calls == 1u && app_mynes_test_product_media_calls == 0u);
    lib_test_assert(lib_text_compare((const char *)composition->battery_path, "previous.sav") == 0);
    /* Shutdown uses this same checked status, converting failure to exit 1. */
    lib_test_assert(app_mynes_product_composition_save_battery(composition) == LIB_STATUS_IO_ERROR);
    app_mynes_test_product_save_status = LIB_STATUS_OK;
    lib_test_assert(app_mynes_product_composition_set_media(composition, LIB_NULL));
    lib_test_assert(app_mynes_test_product_media_calls == 1u && composition->battery_path[0] == '\0');
    lib_test_assert(app_mynes_product_composition_bind_machine(composition, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_memory_copy(composition->battery_path, "final.sav", sizeof("final.sav"));
    app_mynes_test_product_save_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(app_mynes_product_composition_destroy_machine(composition) == LIB_STATUS_IO_ERROR);
    lib_test_assert(composition->driver != LIB_NULL);
    app_mynes_test_product_save_status = LIB_STATUS_OK;
    lib_test_assert(app_mynes_product_composition_destroy_machine(composition) == LIB_STATUS_OK);
    return 0;
}
