#include "lib/types/memory_interface.h"
#include "dll-ob300/ob300_machine_interface.h"
#include "dll-ob300/ob300_board_interface.h"
#include "lib/storage/medium_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "ibmpc-machine/media/media_interface.h"
#include "ibmpc-machine/runtime/preparation_interface.h"

static lib_status dll_ob300_machine_configure(void *owner, ibmpc_hardware_board_base_plan *plan)
{
    /* System 1.0 ABA uses the primary ATA task file and IVT vector 76h. */
    const ibmpc_hardware_board_base_hdc_config ata = {
        .protocol = IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
        .irq = 14u,
        .bus.task_file = {
            IBMPC_HARDWARE_BOARD_BASE_HDC_PRIMARY_PORTS,
            .ata_power_on_cylinder_low = 0xaau,
            .ata_power_on_cylinder_high = 0x55u
        }
    };
    lib_status status = dll_ob300_board_configure(owner, plan);

    if (status != LIB_STATUS_OK) return status;
    return ibmpc_hardware_board_base_plan_configure_hdc(plan, IBMPC_MACHINE_MEDIA_HDD_ID,
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, &ata);
}

static lib_bool dll_ob300_machine_handle_input(void *owner, const kvm_types_input_event *event)
{
    const dll_ob300_board_setup *setup = owner;

    if (dll_ob300_board_handle_power_input(setup->profile, event)) return LIB_TRUE;
    if (event->type != KVM_TYPES_EVENT_MOUSE) return LIB_FALSE;
    dll_ob300_board_receive_mouse(setup->profile, event->data.mouse.delta_x,
        event->data.mouse.delta_y, event->data.mouse.buttons);
    return LIB_TRUE;
}

typedef struct dll_ob300_machine_setup {
    dll_ob300_board_setup board;
    void *allocation;
} dll_ob300_machine_setup;

static void dll_ob300_machine_release(void *owner)
{
    dll_ob300_machine_setup *setup = owner;

    lib_release(setup->allocation);
    lib_release(setup);
}

lib_status dll_ob300_machine_prepare(const ibmpc_machine_runtime_config *config,
    const char *system_card_path, ibmpc_machine_runtime_construction *out)
{
    const ibmpc_machine_runtime_assets assets = {0};
    ibmpc_machine_runtime_construction candidate;
    dll_ob300_board_setup *setup;
    lib_storage_medium *card = LIB_NULL;
    lib_status status = ibmpc_machine_runtime_construction_begin(config, &assets, out);

    if (status != LIB_STATUS_OK) return status;
    if (system_card_path == LIB_NULL || system_card_path[0] == '\0' ||
        (config->memory_bytes != 0u && config->memory_bytes != dll_ob300_board_configuration.memory_bytes))
        return LIB_STATUS_INVALID_ARGUMENT;
    dll_ob300_machine_setup *storage = lib_allocate_zero(1u, sizeof(*storage));
    if (storage == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    setup = &storage->board;
    setup->fixed_disk_card_installed = config->fixed_disk_image[0] != LIB_NULL ||
        config->create_hdd_cylinders != 0u;
    status = lib_storage_medium_open(system_card_path, LIB_STORAGE_MEDIUM_READONLY, &card);
    if (status == LIB_STATUS_OK) {
        if (lib_storage_medium_byte_count(card) != DLL_OB300_SYSTEM_CARD_BYTES) {
            status = LIB_STATUS_INVALID_ARGUMENT;
        } else {
            lib_u8 *data = x86_core_base_machine_memory_allocate_pages(DLL_OB300_SYSTEM_CARD_BYTES,
                &storage->allocation);
            status = data == LIB_NULL ? LIB_STATUS_NO_MEMORY :
                lib_storage_medium_read_at(card, 0u, DLL_OB300_SYSTEM_CARD_BYTES, data);
            setup->common = (dll_ob300_card_image){data, DLL_OB300_SYSTEM_CARD_BYTES};
        }
        lib_status close_status = lib_storage_medium_destroy(&card);
        if (status == LIB_STATUS_OK) status = close_status;
    }
    candidate = (ibmpc_machine_runtime_construction){
        .core_config = dll_ob300_board_configuration,
        .topology = dll_ob300_board_topology,
        .fixed_disk_slot_count = 1u,
        .hdc_present = LIB_TRUE,
        .display_snapshot_provider = dll_ob300_board_capture_display,
        .display_snapshot_context = setup,
        .firmware_provider = &dll_ob300_board_firmware,
        .firmware_context = setup,
        .profile = {
            .context = setup,
            .configure = dll_ob300_machine_configure,
            .handle_input = dll_ob300_machine_handle_input,
            .release = dll_ob300_machine_release
        }
    };
    return ibmpc_machine_runtime_construction_finish(&candidate, config, &assets, status, out);
}
