#include "kvm/base/publisher_interface.h"
#include "lib/types/test_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "ibmpc-machine/media/media_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/runtime/machine_devices.h"
#include "ibmpc-machine/media/hdd_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "../../lib/storage/memory_interface.h"
#include "../../lib/storage/close_probe_interface.h"
#include "lib/types/file_interface.h"

typedef struct ibmpc_machine_test_runtime_construction_probe {
    ibmpc_machine_runtime_instance *release_during_reset;
    lib_status configure_status;
    lib_status after_firmware_status;
    lib_status reset_status;
    lib_status before_reset_status;
    lib_size before_reset_count;
    lib_size configure_count;
    lib_size after_firmware_count;
    lib_size firmware_count;
    lib_size reset_count;
    lib_size reset_notice_count;
    lib_size detach_count;
    lib_size release_count;
    lib_size key_count;
    lib_size mouse_count;
    lib_bool last_key_pressed;
    lib_bool released;
    lib_bool ata;
} ibmpc_machine_test_runtime_construction_probe;

static lib_status ibmpc_machine_test_runtime_configure_plan(void *context, ibmpc_hardware_board_base_plan *plan)
{
    ibmpc_machine_test_runtime_construction_probe *probe = context;

    lib_test_assert(plan != LIB_NULL && !probe->released);
    ++probe->configure_count;
    if (probe->ata) {
        const ibmpc_hardware_board_base_hdc_config config = {
            .protocol = IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO,
            .irq = 14u,
            .bus.task_file = {.data_port = 0x1f0u, .error_features_port = 0x1f1u,
                .sector_count_port = 0x1f2u, .sector_number_port = 0x1f3u,
                .cylinder_low_port = 0x1f4u, .cylinder_high_port = 0x1f5u,
                .drive_head_port = 0x1f6u, .status_command_port = 0x1f7u,
                .alternate_status_device_control_port = 0x3f6u}};
        return ibmpc_hardware_board_base_plan_configure_hdc(plan, IBMPC_MACHINE_MEDIA_HDD_ID,
            IBMPC_MACHINE_MEDIA_HDD_SECONDARY_ID, &config);
    }
    return probe->configure_status;
}

static lib_status ibmpc_machine_test_runtime_configure_after_firmware(void *context, x86_core_base_machine_context *core)
{
    ibmpc_machine_test_runtime_construction_probe *probe = context;

    lib_test_assert(core != LIB_NULL && !probe->released);
    ++probe->after_firmware_count;
    return probe->after_firmware_status;
}

static lib_status ibmpc_machine_test_runtime_configure_firmware(void *context,
    x86_core_base_machine_firmware_context *firmware)
{
    ibmpc_machine_test_runtime_construction_probe *probe = context;
    const lib_u8 reset_code[16] = {0xf4u};

    lib_test_assert(!probe->released);
    ++probe->firmware_count;
    return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        0xffff0u, reset_code, sizeof(reset_code));
}

static lib_status ibmpc_machine_test_runtime_reset_firmware(void *context,
    x86_core_base_machine_firmware_context *firmware)
{
    ibmpc_machine_test_runtime_construction_probe *probe = context;

    lib_test_assert(firmware != LIB_NULL && !probe->released);
    if (probe->release_during_reset != LIB_NULL) {
        ibmpc_machine_runtime_instance *machine = probe->release_during_reset;
        probe->release_during_reset = LIB_NULL;
        lib_test_assert(ibmpc_machine_runtime_storage_finalize(machine) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(machine->board != LIB_NULL && machine->media_registry != LIB_NULL &&
            !probe->released && probe->detach_count == 0u);
    }
    ++probe->reset_count;
    return probe->reset_status;
}

static lib_status ibmpc_machine_test_runtime_before_reset(void *context, ibmpc_hardware_board_base_state *board)
{
    ibmpc_machine_test_runtime_construction_probe *probe = context;
    lib_test_assert(board != LIB_NULL && !probe->released);
    ++probe->before_reset_count;
    return probe->before_reset_status;
}

static void ibmpc_machine_test_runtime_notify_profile(void *context, ibmpc_machine_runtime_profile_event event)
{
    ibmpc_machine_test_runtime_construction_probe *probe = context;

    lib_test_assert(!probe->released);
    if (event == IBMPC_MACHINE_RUNTIME_PROFILE_RESET_COMPLETED)
        ++probe->reset_notice_count;
    else {
        lib_test_assert(event == IBMPC_MACHINE_RUNTIME_PROFILE_BOARD_DETACHED);
        ++probe->detach_count;
    }
}

static void ibmpc_machine_test_runtime_release_profile(void *context)
{
    ibmpc_machine_test_runtime_construction_probe *probe = context;

    lib_test_assert(!probe->released);
    probe->released = LIB_TRUE;
    ++probe->release_count;
}

static lib_bool ibmpc_machine_test_runtime_handle_input(void *context, const kvm_types_input_event *event)
{
    ibmpc_machine_test_runtime_construction_probe *probe = context;

    lib_test_assert(!probe->released);
    if (event->type == KVM_TYPES_EVENT_MOUSE) {
        ++probe->mouse_count;
        return LIB_TRUE;
    }
    if (event->type != KVM_TYPES_EVENT_KEY) return LIB_FALSE;
    ++probe->key_count;
    probe->last_key_pressed = event->data.key.pressed;
    return event->data.key.key == LIB_KEY_F12;
}

static const x86_core_base_machine_firmware_provider ibmpc_machine_test_runtime_firmware = {
    ibmpc_machine_test_runtime_configure_firmware, ibmpc_machine_test_runtime_reset_firmware, LIB_NULL
};

static ibmpc_machine_runtime_construction ibmpc_machine_test_runtime_prepare(ibmpc_machine_test_runtime_construction_probe *probe)
{
    ibmpc_machine_runtime_construction value = {
        .core_config = {
            .memory_bytes = (2u * 1024u * 1024u),
            .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042,
            .shared_pit_personality = IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254
        },
        .topology = {
            .dma_present = LIB_TRUE,
            .dma = {2u, IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
                IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL},
            .fdc_present = LIB_TRUE,
            .fdc_drives = {
                .media_id = {IBMPC_MACHINE_MEDIA_FDD_ID},
                .installed_mask = 1u,
                .double_sided_mask = 1u,
                .cylinder_count = {80u}
            },
            .fdc = { .dor_port = 0x3f2u, .status_port = 0x3f4u,
                .data_port = 0x3f5u, .irq = 6u, .dma_channel = 2u,
                .clock_ticks_per_second = 1000000u }
        },
        .floppy_slot_count = 1u,
        .memory_reconfigurable = LIB_TRUE,
        .firmware_provider = &ibmpc_machine_test_runtime_firmware,
        .firmware_context = probe,
        .profile = {.context = probe, .configure = ibmpc_machine_test_runtime_configure_plan,
            .after_firmware = ibmpc_machine_test_runtime_configure_after_firmware, .before_reset = ibmpc_machine_test_runtime_before_reset,
            .notify = ibmpc_machine_test_runtime_notify_profile, .release = ibmpc_machine_test_runtime_release_profile,
            .handle_input = ibmpc_machine_test_runtime_handle_input}
    };
    return value;
}

static void ibmpc_machine_test_runtime_check_memory_replacement(ibmpc_machine_runtime_instance *machine)
{
    ibmpc_machine_runtime_instance *identity = machine;
    x86_core_base_machine_context *core = machine->x86_core_base_machine_context;
    ibmpc_machine_media_fdd *floppy = machine->floppy[0u];
    ibmpc_machine_media_hdd *disk = machine->fixed_disk[0u];
    ibmpc_machine_runtime_debug *debug = &machine->debug;
    ibmpc_machine_runtime_reset_vector vector;
    ibmpc_machine_runtime_information information;
    lib_size bytes = 0u;
    lib_test_assert(ibmpc_machine_runtime_reconfigure_memory(machine, 32u * 1024u * 1024u) == LIB_STATUS_OK);
    lib_test_assert(machine == identity && machine->x86_core_base_machine_context == core &&
        machine->floppy[0u] == floppy && machine->fixed_disk[0u] == disk && &machine->debug == debug);
    lib_test_assert(x86_core_base_machine_get_memory_bytes(core, &bytes) == LIB_STATUS_OK && bytes == 32u * 1024u * 1024u);
    lib_test_assert(ibmpc_machine_runtime_get_information(machine, &information) == LIB_STATUS_OK &&
        information.memory_bytes == 32u * 1024u * 1024u);
    lib_test_assert(ibmpc_machine_runtime_get_reset_vector(LIB_NULL, &vector) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_machine_runtime_get_reset_vector(machine, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_machine_runtime_get_reset_vector(machine, &vector) == LIB_STATUS_OK &&
        vector.cs == 0xf000u && vector.ip == 0xfff0u);
}

static void ibmpc_machine_test_runtime_check_floppy_lifecycle(void)
{
    static const char path[] = "machine-owned-lifecycle.img";
    static lib_u8 bytes[1440u * 1024u];
    ibmpc_machine_test_runtime_construction_probe probe = {0};
    ibmpc_machine_runtime_construction construction = ibmpc_machine_test_runtime_prepare(&probe);
    const ibmpc_machine_runtime_config runtime = {.create_fdd = 1};
    ibmpc_machine_runtime_instance *machine = LIB_NULL;
    emulator_machine *executor = LIB_NULL;
    emulator_machine_driver driver;
    ibmpc_hardware_board_base_media_info before, after;
    const ibmpc_hardware_board_base_media_provider *media = ibmpc_machine_media_fdd_media_provider();
    lib_storage_test_attach(path, bytes, sizeof(bytes));
    lib_storage_test_memory_init(bytes, sizeof(bytes), sizeof(bytes));
    lib_test_assert(ibmpc_machine_runtime_create(&runtime, &construction, &machine) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_runtime_describe_emulator_driver(machine, &driver) == LIB_STATUS_OK);
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &executor) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_runtime_bind_emulator_machine(machine, executor) == LIB_STATUS_OK);
    lib_test_assert(media->query(machine->floppy[0u], &before) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK);
    lib_test_assert(ibmpc_machine_runtime_insert_fdd(machine, path) == 0);
    lib_test_assert(media->query(machine->floppy[0u], &after) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK &&
        after.generation == before.generation + 1u && after.present);
    ibmpc_hardware_board_base_media_address_mark mark;
    const lib_u8 byte = 0x5au;
    lib_u8 value = 0u;
    lib_test_assert(media->write_bytes(machine->floppy[0u], 0u, &byte, 1u) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK);
    lib_test_assert(media->set_address_mark(machine->floppy[0u], 0u,
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK);
    ibmpc_machine_runtime_devices_reset(machine);
    lib_test_assert(media->get_address_mark(machine->floppy[0u], 0u, &mark) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK &&
        mark == IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA);
    lib_test_assert(media->read_bytes(machine->floppy[0u], 0u, &value, 1u) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK &&
        value == byte);
    lib_test_assert(media->query(machine->floppy[0u], &before) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK &&
        before.generation == after.generation);
    char oversized[1025];
    for (lib_size i = 0u; i < sizeof(oversized) - 1u; ++i) oversized[i] = 'x';
    oversized[sizeof(oversized) - 1u] = '\0';
    lib_test_assert(ibmpc_machine_runtime_set_emulator_media(machine, oversized,
        LIB_STORAGE_MEDIUM_OVERLAY) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(media->query(machine->floppy[0u], &after) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK &&
        after.generation == before.generation && after.present);
    ibmpc_machine_runtime_executor_state_start(&machine->control);
    lib_test_assert(ibmpc_machine_runtime_insert_fdd(machine, path) != 0);
    lib_test_assert(media->query(machine->floppy[0u], &after) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK &&
        after.generation == before.generation && after.present);
    lib_test_assert(ibmpc_machine_runtime_eject_fdd(machine) != 0);
    lib_test_assert(media->query(machine->floppy[0u], &after) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK &&
        after.generation == before.generation && after.present);
    ibmpc_machine_runtime_executor_state_stop(&machine->control);
    lib_test_assert(ibmpc_machine_runtime_eject_fdd(machine) == 0);
    lib_test_assert(media->query(machine->floppy[0u], &after) == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT &&
        !after.present && after.generation == before.generation + 1u);
    lib_test_assert(emulator_machine_shutdown(executor) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_runtime_bind_emulator_machine(machine, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_destroy(executor) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(ibmpc_machine_runtime_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(probe.released && lib_storage_test_closes > 0u);
}

static void ibmpc_machine_test_runtime_check_partial_media_cleanup(void)
{
    const ibmpc_hardware_board_base_media_geometry wide = {1u, 65537u, 1u, 1u, 1u};
    ibmpc_machine_media_fdd *drive = LIB_NULL;
    lib_test_assert(ibmpc_machine_media_fdd_allocate(&wide, &drive) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_media_fdd_image_size(drive) == wide.bytes_per_sector);
    ibmpc_machine_media_fdd_destroy(&drive);
    ibmpc_machine_runtime_instance partial = {0};
    const ibmpc_hardware_board_base_media_geometry geometry = {2880u, 512u, 80u, 2u, 18u};

    lib_test_assert(ibmpc_machine_media_fdd_allocate(&geometry, &partial.floppy[0u]) ==
        LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_media_hdd_allocate(&partial.fixed_disk[0u]) ==
        LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_media_hdd_allocate(&partial.fixed_disk[1u]) ==
        LIB_STATUS_OK);
    ibmpc_machine_runtime_finalize(&partial);
    lib_test_assert(partial.floppy[0u] == LIB_NULL && partial.fixed_disk[0u] == LIB_NULL &&
        partial.fixed_disk[1u] == LIB_NULL);
    ibmpc_machine_runtime_finalize(&partial);
}

static void ibmpc_machine_test_runtime_check_fixed_disk_slot_contract(void)
{
    ibmpc_machine_test_runtime_construction_probe probe = {.ata = LIB_TRUE};
    ibmpc_machine_runtime_construction construction = ibmpc_machine_test_runtime_prepare(&probe);
    const ibmpc_machine_runtime_config empty = {0};
    const ibmpc_machine_runtime_config second_on_single = {
        .fixed_disk_image = {LIB_NULL, "second.img"}};
    ibmpc_machine_runtime_instance *machine = LIB_NULL;
    ibmpc_hardware_board_base_media_info information = {0};
    ibmpc_hardware_board_base_media_result result = IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    lib_u8 sector[512u] = {0x34u, 0x12u};
    lib_u32 value = 0u;
    x86_core_base_machine_run_result run = {0};

    construction.hdc_present = LIB_TRUE;
    construction.fixed_disk_slot_count = 2u;
    lib_test_assert(ibmpc_machine_runtime_create(&empty, &construction, &machine) == LIB_STATUS_OK);
    lib_test_assert(machine->fixed_disk[0u] != LIB_NULL && machine->fixed_disk[1u] != LIB_NULL);
    lib_test_assert(ibmpc_hardware_board_base_media_query(machine->media_registry,
        IBMPC_MACHINE_MEDIA_HDD_ID, &information, &result) == LIB_STATUS_OK &&
        result == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT);
    lib_test_assert(ibmpc_hardware_board_base_media_query(machine->media_registry,
        IBMPC_MACHINE_MEDIA_HDD_SECONDARY_ID, &information, &result) == LIB_STATUS_OK &&
        result == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT);
    /* The master is absent; the secondary media is an in-memory overlay. */
    lib_test_assert(ibmpc_machine_media_hdd_replace_bytes(machine->fixed_disk[1u],
        sector, sizeof(sector)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine->x86_core_base_machine_context, 0x1f6u, 0xb0u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine->x86_core_base_machine_context, 0x1f2u, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine->x86_core_base_machine_context, 0x1f3u, 1u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine->x86_core_base_machine_context, 0x1f4u, 0u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine->x86_core_base_machine_context, 0x1f5u, 0u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_write(machine->x86_core_base_machine_context, 0x1f7u, 0x20u) == LIB_STATUS_OK);
    /* ATA commands complete on the ordinary Core/device time path. */
    lib_test_assert(x86_core_base_machine_run(machine->x86_core_base_machine_context,
        (x86_core_base_machine_run_budget){.instructions = 1u}, &run) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bus_read(machine->x86_core_base_machine_context, 0x1f7u, &value) == LIB_STATUS_OK);
    if ((value & 0x08u) == 0u) lib_c_fprintf(lib_c_stderr, "ATA slave status=%02x\n", value);
    lib_test_assert((value & 0x08u) != 0u);
    lib_test_assert(x86_core_base_machine_bus_read(machine->x86_core_base_machine_context, 0x1f0u, &value) == LIB_STATUS_OK &&
        value == 0x1234u);
    /* Cold reset retains both the disk owner and dirty overlay contents. */
    emulator_machine_driver driver;
    ibmpc_machine_media_hdd *disk = machine->fixed_disk[1u];
    const ibmpc_hardware_board_base_media_provider *provider = ibmpc_machine_media_hdd_media_provider();
    sector[0u] = 0xabu;
    lib_test_assert(provider->write_bytes(disk, 0u, sector, sizeof(sector)) ==
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK);
    lib_test_assert(ibmpc_machine_runtime_describe_emulator_driver(machine, &driver) == LIB_STATUS_OK &&
        driver.reset(driver.context) && machine->fixed_disk[1u] == disk);
    sector[0u] = 0u;
    lib_test_assert(provider->read_bytes(disk, 0u, sector, sizeof(sector)) ==
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK && sector[0u] == 0xabu);
    lib_test_assert(ibmpc_machine_runtime_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(probe.released && probe.release_count == 1u);

    probe = (ibmpc_machine_test_runtime_construction_probe){0};
    construction = ibmpc_machine_test_runtime_prepare(&probe);
    construction.hdc_present = LIB_TRUE;
    construction.fixed_disk_slot_count = 1u;
    lib_test_assert(ibmpc_machine_runtime_create(&second_on_single, &construction, &machine) ==
        LIB_STATUS_INVALID_ARGUMENT && machine == LIB_NULL && probe.release_count == 1u);
}

static void ibmpc_machine_test_runtime_check_no_floppy_media_contract(void)
{
    ibmpc_machine_test_runtime_construction_probe probe = {0};
    ibmpc_machine_runtime_construction construction = ibmpc_machine_test_runtime_prepare(&probe);
    const ibmpc_machine_runtime_config runtime = {0};
    ibmpc_machine_runtime_instance *machine = LIB_NULL;

    construction.floppy_slot_count = 0u;
    construction.topology.fdc_present = LIB_FALSE;
    lib_test_assert(ibmpc_machine_runtime_create(&runtime, &construction, &machine) ==
        LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_runtime_set_emulator_media(machine, LIB_NULL,
        LIB_STORAGE_MEDIUM_OVERLAY) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(ibmpc_machine_runtime_set_emulator_media(machine, "not-a-floppy.img",
        LIB_STORAGE_MEDIUM_OVERLAY) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(ibmpc_machine_runtime_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(probe.released && probe.release_count == 1u);
}

static void ibmpc_machine_test_runtime_check_cmos_seed_decode_contract(void)
{
    ibmpc_machine_runtime_instance machine = {0};
    ibmpc_hardware_board_base_plan_topology topology = {.rtc_cmos_present = LIB_TRUE};

    machine.construction.cmos_seed_present = LIB_TRUE;
    machine.construction.cmos_seed_bytes = IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES;
    machine.construction.cmos_seed[0x0eu] = 0x1eu;
    machine.construction.cmos_seed[0x7fu] = 0x7fu;
    lib_test_assert(ibmpc_machine_runtime_apply_cmos_seed(&machine, &topology) ==
        LIB_STATUS_INVALID_STATE);
    topology.rtc_cmos.extended_registers = LIB_TRUE;
    lib_test_assert(ibmpc_machine_runtime_apply_cmos_seed(&machine, &topology) == LIB_STATUS_OK);
    lib_test_assert(topology.rtc_cmos.default_count == 114u &&
        topology.rtc_cmos.defaults[0u].index == 0x0eu &&
        topology.rtc_cmos.defaults[0u].value == 0x1eu &&
        topology.rtc_cmos.defaults[113u].index == 0x7fu &&
        topology.rtc_cmos.defaults[113u].value == 0x7fu);
}

static void ibmpc_machine_test_runtime_check_transaction(lib_status configure_status,
    lib_status after_firmware_status, lib_status reset_status)
{
    ibmpc_machine_test_runtime_construction_probe probe = {
        .configure_status = configure_status,
        .after_firmware_status = after_firmware_status,
        .reset_status = reset_status
    };
    ibmpc_machine_runtime_construction construction = ibmpc_machine_test_runtime_prepare(&probe);
    const ibmpc_machine_runtime_config runtime = {0};
    ibmpc_machine_runtime_instance *machine = LIB_NULL;
    emulator_machine_driver driver;
    ibmpc_machine_runtime_information information;
    lib_status status = ibmpc_machine_runtime_create(&runtime, &construction, &machine);

    lib_test_assert(probe.configure_count == 1u);
    if (configure_status != LIB_STATUS_OK || after_firmware_status != LIB_STATUS_OK ||
        reset_status != LIB_STATUS_OK) {
        lib_test_assert(status != LIB_STATUS_OK && machine == LIB_NULL);
        lib_test_assert(probe.released && probe.release_count == 1u);
        lib_test_assert(probe.detach_count == 1u);
        lib_test_assert(probe.reset_notice_count == 0u);
        return;
    }
    lib_test_assert(status == LIB_STATUS_OK && machine != LIB_NULL);
    lib_test_assert(!probe.released && probe.firmware_count == 1u &&
        probe.after_firmware_count == 1u);
    lib_test_assert(probe.reset_count == 1u && probe.reset_notice_count == 1u);
    /* Caller storage may change: the published owner consumed copied values. */
    construction.core_config.memory_bytes = 0u;
    construction.floppy_slot_count = 0u;
    construction.profile.handle_input = LIB_NULL;
    lib_test_assert(ibmpc_machine_runtime_get_information(machine, &information) == LIB_STATUS_OK);
    lib_test_assert(information.memory_bytes == (2u * 1024u * 1024u));
    lib_test_assert(ibmpc_machine_runtime_describe_emulator_driver(machine, &driver) == LIB_STATUS_OK);
    lib_test_assert(probe.before_reset_count == 0u);
    probe.before_reset_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(!driver.reset(driver.context));
    lib_test_assert(probe.before_reset_count == 1u && probe.reset_count == 1u &&
        probe.reset_notice_count == 1u && !probe.released);
    probe.before_reset_status = LIB_STATUS_OK;
    lib_test_assert(driver.context == machine && driver.reset(driver.context));
    lib_test_assert(probe.before_reset_count == 2u);
    lib_test_assert(probe.configure_count == 1u && probe.firmware_count == 1u);
    lib_test_assert(probe.reset_count == 2u && probe.reset_notice_count == 2u);
    kvm_types_input_event key = {.type = KVM_TYPES_EVENT_KEY,
        .data.key = {.key = LIB_KEY_F12, .pressed = LIB_TRUE}};
    driver.deliver_input(driver.context, &key);
    lib_test_assert(probe.key_count == 1u && probe.last_key_pressed);
    key.data.key.pressed = LIB_FALSE;
    driver.deliver_input(driver.context, &key);
    lib_test_assert(probe.key_count == 2u && !probe.last_key_pressed);
    key.data.key.key = 'A';
    key.data.key.pressed = LIB_TRUE;
    driver.deliver_input(driver.context, &key);
    lib_test_assert(probe.key_count == 3u && probe.last_key_pressed);
    const kvm_types_input_event mouse = {.type = KVM_TYPES_EVENT_MOUSE,
        .data.mouse = {.delta_x = 2, .relative = LIB_TRUE}};
    driver.deliver_input(driver.context, &mouse);
    lib_test_assert(probe.mouse_count == 1u && probe.key_count == 3u);
    probe.release_during_reset = machine;
    ibmpc_machine_test_runtime_check_memory_replacement(machine);
    lib_test_assert(probe.release_during_reset == LIB_NULL);
    lib_test_assert(ibmpc_machine_runtime_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(probe.released && probe.release_count == 1u);
    lib_test_assert(probe.detach_count == 1u);
}

typedef struct ibmpc_machine_test_runtime_output_budget_probe {
    emulator_machine_driver *driver;
    x86_core_base_machine_context *core;
    lib_u64 ticks;
    lib_u32 calls;
} ibmpc_machine_test_runtime_output_budget_probe;

static lib_status ibmpc_machine_test_runtime_configure_loop_firmware(void *context,
    x86_core_base_machine_firmware_context *firmware_context)
{
    static const lib_u8 code[16] = {0xebu, 0xfeu};
    (void)context;
    return x86_core_base_machine_firmware_register_immutable_rom(firmware_context,
        0xffff0u, code, sizeof(code));
}

static void ibmpc_machine_test_runtime_output_budget_turn(void *context)
{
    ibmpc_machine_test_runtime_output_budget_probe *probe = context;
    if (++probe->calls == 2u) {
        lib_test_assert(x86_core_base_machine_get_elapsed_ticks(probe->core, &probe->ticks) ==
            LIB_STATUS_OK);
        probe->driver->request_stop(probe->driver->context);
    }
}

static lib_u64 ibmpc_machine_test_runtime_check_output_budget(lib_u64 limit)
{
    static const x86_core_base_machine_firmware_provider loop_firmware = {
        ibmpc_machine_test_runtime_configure_loop_firmware, ibmpc_machine_test_runtime_reset_firmware, LIB_NULL};
    ibmpc_machine_test_runtime_construction_probe probe = {0};
    ibmpc_machine_runtime_construction construction = ibmpc_machine_test_runtime_prepare(&probe);
    const ibmpc_machine_runtime_config runtime = {0};
    ibmpc_machine_runtime_instance *machine = LIB_NULL;
    emulator_machine_driver driver = {0};
    ibmpc_machine_test_runtime_output_budget_probe output = {0};

    construction.firmware_provider = &loop_firmware;
    construction.profile.output_tick_budget = limit;
    lib_test_assert(ibmpc_machine_runtime_create(&runtime, &construction, &machine) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_machine_runtime_describe_emulator_driver(machine, &driver) == LIB_STATUS_OK);
    lib_test_assert(driver.reset(driver.context));
    lib_test_assert(ibmpc_machine_runtime_set_speed(machine, IBMPC_MACHINE_RUNTIME_SPEED_TURBO) == LIB_STATUS_OK);
    output.driver = &driver;
    output.core = machine->x86_core_base_machine_context;
    driver.set_executor_callback(driver.context, ibmpc_machine_test_runtime_output_budget_turn, &output);
    lib_test_assert(driver.run(driver.context));
    lib_test_assert(output.calls == 2u && output.ticks != 0u);
    lib_test_assert(ibmpc_machine_runtime_destroy(machine) == LIB_STATUS_OK);
    return output.ticks;
}

lib_i32 main(void)
{
    ibmpc_machine_test_runtime_construction_probe probe = {0};
    ibmpc_machine_runtime_construction construction = ibmpc_machine_test_runtime_prepare(&probe);
    const ibmpc_machine_runtime_config runtime = {0};
    ibmpc_machine_runtime_instance *machine = LIB_NULL;

    lib_test_assert(ibmpc_machine_runtime_create(LIB_NULL, &construction, &machine) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_machine_runtime_create(&runtime, &construction, LIB_NULL) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(!probe.released && probe.configure_count == 0u);
    ibmpc_machine_test_runtime_check_transaction(LIB_STATUS_OK, LIB_STATUS_OK, LIB_STATUS_OK);
    ibmpc_machine_test_runtime_check_transaction(LIB_STATUS_INVALID_ARGUMENT, LIB_STATUS_OK, LIB_STATUS_OK);
    ibmpc_machine_test_runtime_check_transaction(LIB_STATUS_OK, LIB_STATUS_INVALID_ARGUMENT, LIB_STATUS_OK);
    ibmpc_machine_test_runtime_check_transaction(LIB_STATUS_OK, LIB_STATUS_OK, LIB_STATUS_INVALID_STATE);
    ibmpc_machine_test_runtime_check_floppy_lifecycle();
    ibmpc_machine_test_runtime_check_partial_media_cleanup();
    ibmpc_machine_test_runtime_check_fixed_disk_slot_contract();
    ibmpc_machine_test_runtime_check_no_floppy_media_contract();
    ibmpc_machine_test_runtime_check_cmos_seed_decode_contract();
    lib_test_assert(ibmpc_machine_test_runtime_check_output_budget(2048u) <= 2048u);
    lib_test_assert(ibmpc_machine_test_runtime_check_output_budget(0u) > 2048u);
    probe = (ibmpc_machine_test_runtime_construction_probe) {0};
    construction = ibmpc_machine_test_runtime_prepare(&probe);
    const ibmpc_machine_runtime_config missing_media = {
        .floppy_image = {"missing-construction-medium.img"}
    };
    lib_storage_test_attach(missing_media.floppy_image[0], LIB_NULL, 0u);
    lib_storage_test_reader_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(ibmpc_machine_runtime_create(&missing_media, &construction, &machine) ==
        LIB_STATUS_IO_ERROR);
    lib_test_assert(machine == LIB_NULL && probe.release_count == 1u);
    probe = (ibmpc_machine_test_runtime_construction_probe) {0};
    construction = ibmpc_machine_test_runtime_prepare(&probe);
    construction.media_kind = (ibmpc_hardware_board_base_floppy_kind)99;
    lib_test_assert(ibmpc_machine_runtime_create(&runtime, &construction, &machine) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(machine == LIB_NULL && probe.release_count == 1u);
    return 0;
}
