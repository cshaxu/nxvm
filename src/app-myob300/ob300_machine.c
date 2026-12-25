#include "lib/types/memory_interface.h"
#include "app-myob300/ob300_machine_interface.h"
#include "app-myob300/ob300_board_interface.h"
#include "lib/storage/medium_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "nxvm-machine/media/media_interface.h"
#include "nxvm-machine/runtime/preparation_interface.h"

static lib_status app_myob300_machine_configure(void *owner, nxvm_hardware_board_base_plan *plan)
{
    /* System 1.0 ABA uses the primary ATA task file and IVT vector 76h. */
    const nxvm_hardware_board_base_hdc_config ata = {
        .protocol = NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
        .irq = 14u,
        .bus.task_file = {
            NXVM_HARDWARE_BOARD_BASE_HDC_PRIMARY_PORTS,
            .ata_power_on_cylinder_low = 0xaau,
            .ata_power_on_cylinder_high = 0x55u
        }
    };
    lib_status status = app_myob300_board_configure(owner, plan);

    if (status != LIB_STATUS_OK) return status;
    return nxvm_hardware_board_base_plan_configure_hdc(plan, NXVM_MACHINE_MEDIA_HDD_ID,
        NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, &ata);
}

static lib_bool app_myob300_machine_handle_input(void *owner, const kvm_types_input_event *event)
{
    const app_myob300_board_setup *setup = owner;

    if (app_myob300_board_handle_power_input(setup->profile, event)) return LIB_TRUE;
    if (event->type != KVM_TYPES_EVENT_MOUSE) return LIB_FALSE;
    app_myob300_board_receive_mouse(setup->profile, event->data.mouse.delta_x,
        event->data.mouse.delta_y, event->data.mouse.buttons);
    return LIB_TRUE;
}

typedef struct app_myob300_machine_setup {
    app_myob300_board_setup board;
    void *allocation;
} app_myob300_machine_setup;

static void app_myob300_machine_release(void *owner)
{
    app_myob300_machine_setup *setup = owner;

    lib_release(setup->allocation);
    lib_release(setup);
}

lib_status app_myob300_machine_prepare(const nxvm_machine_runtime_config *config,
    const char *system_card_path, nxvm_machine_runtime_construction *out)
{
    const nxvm_machine_runtime_assets assets = {0};
    nxvm_machine_runtime_construction candidate;
    app_myob300_board_setup *setup;
    lib_storage_medium *card = LIB_NULL;
    lib_status status = nxvm_machine_runtime_construction_begin(config, &assets, out);

    if (status != LIB_STATUS_OK) return status;
    if (system_card_path == LIB_NULL || system_card_path[0] == '\0' ||
        (config->memory_bytes != 0u && config->memory_bytes != app_myob300_board_configuration.memory_bytes))
        return LIB_STATUS_INVALID_ARGUMENT;
    app_myob300_machine_setup *storage = lib_allocate_zero(1u, sizeof(*storage));
    if (storage == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    setup = &storage->board;
    setup->fixed_disk_card_installed = config->fixed_disk_image[0] != LIB_NULL ||
        config->create_hdd_cylinders != 0u;
    status = lib_storage_medium_open(system_card_path, LIB_STORAGE_MEDIUM_READONLY, &card);
    if (status == LIB_STATUS_OK) {
        if (lib_storage_medium_byte_count(card) != APP_MYOB300_SYSTEM_CARD_BYTES) {
            status = LIB_STATUS_INVALID_ARGUMENT;
        } else {
            lib_u8 *data = x86_core_base_machine_memory_allocate_pages(APP_MYOB300_SYSTEM_CARD_BYTES,
                &storage->allocation);
            status = data == LIB_NULL ? LIB_STATUS_NO_MEMORY :
                lib_storage_medium_read_at(card, 0u, APP_MYOB300_SYSTEM_CARD_BYTES, data);
            setup->common = (app_myob300_card_image){data, APP_MYOB300_SYSTEM_CARD_BYTES};
        }
        lib_status close_status = lib_storage_medium_destroy(&card);
        if (status == LIB_STATUS_OK) status = close_status;
    }
    candidate = (nxvm_machine_runtime_construction){
        .core_config = app_myob300_board_configuration,
        .topology = app_myob300_board_topology,
        .fixed_disk_slot_count = 1u,
        .hdc_present = LIB_TRUE,
        .display_snapshot_provider = app_myob300_board_capture_display,
        .display_snapshot_context = setup,
        .firmware_provider = &app_myob300_board_firmware,
        .firmware_context = setup,
        .profile = {
            .context = setup,
            .configure = app_myob300_machine_configure,
            .handle_input = app_myob300_machine_handle_input,
            .release = app_myob300_machine_release
        }
    };
    return nxvm_machine_runtime_construction_finish(&candidate, config, &assets, status, out);
}
