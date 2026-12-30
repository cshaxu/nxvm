#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "ibmpc-machine/backend/factory_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

static lib_u32 ibmpc_machine_test_backend_phase;
static lib_u32 ibmpc_machine_test_backend_releases;
static lib_u32 ibmpc_machine_test_backend_creations;
static lib_u32 ibmpc_machine_test_backend_descriptions;
static lib_u32 ibmpc_machine_test_backend_attachments;
static ibmpc_machine_runtime_config ibmpc_machine_test_backend_observed;
static ibmpc_machine_runtime_speed ibmpc_machine_test_backend_speed;
static lib_status ibmpc_machine_test_backend_speed_status;
static lib_u8 ibmpc_machine_test_backend_candidate;

static void ibmpc_machine_test_backend_release_profile(void *context)
{ (void)context; ++ibmpc_machine_test_backend_releases; }

static lib_status ibmpc_machine_test_backend_prepare(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *construction)
{
    (void)assets;
    ibmpc_machine_test_backend_observed = *config;
    if (ibmpc_machine_test_backend_phase == 1u) return LIB_STATUS_UNSUPPORTED;
    *construction = (ibmpc_machine_runtime_construction){
        .profile = {.context = &ibmpc_machine_test_backend_candidate, .release = ibmpc_machine_test_backend_release_profile}
    };
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_test_backend_attach_context(void *context, ibmpc_machine_runtime_construction *construction)
{
    if (context != &ibmpc_machine_test_backend_attachments || construction->profile.context != &ibmpc_machine_test_backend_candidate)
        return LIB_STATUS_INTERNAL_ERROR;
    ++ibmpc_machine_test_backend_attachments;
    return ibmpc_machine_test_backend_phase == 4u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_create(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_construction *construction, ibmpc_machine_runtime_instance **out_machine)
{
    ++ibmpc_machine_test_backend_creations;
    ibmpc_machine_test_backend_observed = *config;
    *out_machine = LIB_NULL;
    if (ibmpc_machine_test_backend_phase == 2u) {
        construction->profile.release(construction->profile.context);
        return LIB_STATUS_NO_MEMORY;
    }
    *out_machine = (ibmpc_machine_runtime_instance *)&ibmpc_machine_test_backend_candidate;
    return LIB_STATUS_OK;
}

static lib_bool ibmpc_machine_test_backend_reject_release;
static lib_u32 ibmpc_machine_test_backend_destroy_calls;

lib_status ibmpc_machine_runtime_destroy(ibmpc_machine_runtime_instance *machine)
{
    ++ibmpc_machine_test_backend_destroy_calls;
    if (ibmpc_machine_test_backend_reject_release) return LIB_STATUS_IO_ERROR;
    if (machine != LIB_NULL) ++ibmpc_machine_test_backend_releases;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_describe_emulator_driver(ibmpc_machine_runtime_instance *machine,
    emulator_machine_driver *driver)
{
    (void)machine;
    ++ibmpc_machine_test_backend_descriptions;
    driver->context = &ibmpc_machine_test_backend_candidate;
    if (ibmpc_machine_test_backend_phase == 3u) return LIB_STATUS_INVALID_STATE;
    *driver = (emulator_machine_driver){0};
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_bind_emulator_machine(ibmpc_machine_runtime_instance *machine, emulator_machine *emulator)
{ (void)machine; (void)emulator; return LIB_STATUS_OK; }

lib_status ibmpc_machine_runtime_get_information(const ibmpc_machine_runtime_instance *machine,
    ibmpc_machine_runtime_information *information)
{
    (void)machine;
    *information = (ibmpc_machine_runtime_information){.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386, .cpu_name = "80386",
        .memory_bytes = 1024u, .floppy_image_bytes = 360u, .floppy_media_inserted = LIB_TRUE,
        .fixed_disk_present = LIB_TRUE, .fixed_disk_cylinders = 40u,
        .fixed_disk_image_bytes = 4096u, .fixed_disk_media_connected = LIB_TRUE,
        .external_firmware = LIB_TRUE};
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_get_speed(const ibmpc_machine_runtime_instance *machine, ibmpc_machine_runtime_speed *out_speed)
{ (void)machine; if (ibmpc_machine_test_backend_speed_status != LIB_STATUS_OK) return ibmpc_machine_test_backend_speed_status;
  *out_speed = ibmpc_machine_test_backend_speed; return LIB_STATUS_OK; }
lib_status ibmpc_machine_runtime_set_speed(ibmpc_machine_runtime_instance *machine, ibmpc_machine_runtime_speed value)
{ (void)machine; if (ibmpc_machine_test_backend_speed_status != LIB_STATUS_OK) return ibmpc_machine_test_backend_speed_status;
  ibmpc_machine_test_backend_speed = value; return LIB_STATUS_OK; }

lib_i32 main(void)
{
    ibmpc_product_ui_options ui = {0};
    const ibmpc_machine_backend_request display = {
        .console_control = 1, .window = LIB_TRUE, .full_screen = LIB_TRUE
    };
    if (ibmpc_machine_backend_configure_ui(&display, &ui) != LIB_STATUS_OK ||
        !ui.console_control || ui.kvm.display != KVM_TYPES_SESSION_WINDOW ||
        !ui.kvm.window.full_screen) return 20;
    const ibmpc_machine_backend_machine_binding binding = {.name = "fixture", .cpu = X86_CORE_BASE_CPU_PROFILE_80386,
        .initial_speed = IBMPC_MACHINE_RUNTIME_SPEED_TURBO,
        .floppy_format = IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1200K, .bios_count = 2u, .prepare = ibmpc_machine_test_backend_prepare,
        .context = &ibmpc_machine_test_backend_attachments, .attach_context = ibmpc_machine_test_backend_attach_context};
    ibmpc_machine_backend_request request = {.floppy = {"disk"},
        .floppy_count = 1u, .floppy_mode = {LIB_STORAGE_MEDIUM_READONLY},
        .fixed_disk = {"hard"}, .fixed_disk_count = 1u,
        .fixed_disk_mode = {LIB_STORAGE_MEDIUM_OVERLAY}, .memory_bytes = 1024u};
    ibmpc_machine_runtime_config config;
    const ibmpc_machine_runtime_config empty = {0};
    ibmpc_machine_backend_machine machine;
    ibmpc_machine_backend_information info;
    ibmpc_machine_runtime_speed app_speed;
    ibmpc_product_extensions extensions;
    emulator_session_command_result result;
    const struct {
        lib_status status;
        lib_u32 releases, attachments, creations, descriptions, destroys;
    } expected[] = {
        {LIB_STATUS_OK, 1u, 1u, 1u, 1u, 1u},
        {LIB_STATUS_UNSUPPORTED, 0u, 0u, 0u, 0u, 0u},
        {LIB_STATUS_NO_MEMORY, 1u, 1u, 1u, 0u, 0u},
        {LIB_STATUS_INVALID_STATE, 1u, 1u, 1u, 1u, 1u},
        {LIB_STATUS_IO_ERROR, 1u, 1u, 0u, 0u, 0u},
        {LIB_STATUS_INVALID_STATE, 1u, 1u, 1u, 0u, 1u}
    };

    lib_memory_set(&config, 0xff, sizeof(config));
    if (ibmpc_machine_backend_configure_machine(&binding, LIB_NULL, &config) != LIB_STATUS_INVALID_ARGUMENT ||
        lib_memory_compare(&config, &empty, sizeof(config)) != 0 ||
        ibmpc_machine_backend_configure_machine(LIB_NULL, &request, &config) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_machine_backend_configure_machine(&binding, &request, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT)
        return 1;
    for (lib_size phase = 0u; phase < sizeof(expected) / sizeof(expected[0]); ++phase) {
        ibmpc_machine_test_backend_phase = (lib_u32)phase;
        ibmpc_machine_test_backend_speed_status = phase == 5u ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK;
        ibmpc_machine_test_backend_releases = ibmpc_machine_test_backend_creations = 0u;
        ibmpc_machine_test_backend_descriptions = ibmpc_machine_test_backend_attachments = 0u;
        ibmpc_machine_test_backend_destroy_calls = 0u;
        machine = (ibmpc_machine_backend_machine){.composition.machine = &ibmpc_machine_test_backend_candidate};
        if (ibmpc_machine_backend_compose_machine(&binding, &request, &machine) != expected[phase].status)
            return 2;
        if (phase == 0u) machine.composition.destroy(machine.composition.machine);
        if ((phase != 0u && (machine.composition.machine != LIB_NULL || machine.composition.driver.context != LIB_NULL)) ||
            ibmpc_machine_test_backend_releases != expected[phase].releases ||
            ibmpc_machine_test_backend_attachments != expected[phase].attachments ||
            ibmpc_machine_test_backend_creations != expected[phase].creations ||
            ibmpc_machine_test_backend_descriptions != expected[phase].descriptions ||
            ibmpc_machine_test_backend_destroy_calls != expected[phase].destroys) return 3;
    }
    ibmpc_machine_test_backend_speed_status = LIB_STATUS_OK;
    if (ibmpc_machine_test_backend_observed.cpu_profile != binding.cpu || ibmpc_machine_test_backend_observed.bios_count != 2u ||
        ibmpc_machine_test_backend_observed.memory_bytes != request.memory_bytes ||
        ibmpc_machine_test_backend_observed.floppy_image[0] != (const char *)request.floppy[0] ||
        ibmpc_machine_test_backend_observed.floppy_image[1] != LIB_NULL ||
        ibmpc_machine_test_backend_observed.floppy_mode[0] != LIB_STORAGE_MEDIUM_READONLY ||
        ibmpc_machine_test_backend_observed.fixed_disk_image[0] != (const char *)request.fixed_disk[0] ||
        ibmpc_machine_test_backend_observed.fixed_disk_mode[0] != LIB_STORAGE_MEDIUM_OVERLAY) return 4;
    ibmpc_machine_test_backend_phase = 0u;
    if (ibmpc_machine_backend_compose_machine(&binding, &request, &machine) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_speed != IBMPC_MACHINE_RUNTIME_SPEED_TURBO ||
        machine.information(machine.context, machine.composition.machine, &info) != LIB_STATUS_OK ||
        info.machine_name != binding.name || lib_text_compare(info.cpu_name, "80386") != 0 ||
        info.memory_bytes != 1024u || info.fixed_disk_cylinders != 40u ||
        info.fixed_disk_image_bytes != 4096u || info.floppy_image_bytes != 360u ||
        !info.floppy_media_inserted || !info.fixed_disk_present ||
        !info.fixed_disk_media_connected || !info.external_firmware) return 5;
    if (machine.set_speed(machine.composition.machine, IBMPC_MACHINE_RUNTIME_SPEED_TURBO) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_speed != IBMPC_MACHINE_RUNTIME_SPEED_TURBO ||
        machine.get_speed(machine.composition.machine, &app_speed) != LIB_STATUS_OK ||
        app_speed != IBMPC_MACHINE_RUNTIME_SPEED_TURBO ||
        machine.set_speed(machine.composition.machine, IBMPC_MACHINE_RUNTIME_SPEED_STANDARD) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_speed != IBMPC_MACHINE_RUNTIME_SPEED_STANDARD) return 6;
    ibmpc_machine_test_backend_speed_status = LIB_STATUS_INVALID_STATE;
    app_speed = IBMPC_MACHINE_RUNTIME_SPEED_TURBO;
    if (machine.get_speed(machine.composition.machine, &app_speed) != ibmpc_machine_test_backend_speed_status ||
        app_speed != IBMPC_MACHINE_RUNTIME_SPEED_TURBO ||
        machine.set_speed(machine.composition.machine, IBMPC_MACHINE_RUNTIME_SPEED_TURBO) != ibmpc_machine_test_backend_speed_status ||
        ibmpc_machine_test_backend_speed != IBMPC_MACHINE_RUNTIME_SPEED_STANDARD) return 8;
    ibmpc_machine_test_backend_speed_status = LIB_STATUS_OK;
    if (ibmpc_machine_backend_configure_standard_extensions(&machine, &extensions) != LIB_STATUS_OK ||
        extensions.command.help.count != 4u ||
        lib_text_compare(extensions.command.help.rows[3].key, "floppy eject") ||
        extensions.command.submit == LIB_NULL ||
        !extensions.command.submit(extensions.command.context, LIB_NULL,
            EMULATOR_SESSION_MACHINE_STOPPED, "info",
            &(emulator_product_monitor_arguments){0}, &result) ||
        !result.arm_prompt || lib_text_compare_n(result.text, "Device Info\r\n",
            sizeof("Device Info\r\n") - 1u) != 0 ||
        !lib_text_find_substring(result.text, "CPU:               Intel 80386\r\nRAM Size:          1 KB\r\n") ||
        !lib_text_find_substring(result.text, "Hard Disk Drive:   40 cylinders, 4096 bytes, connected\r\n"))
        return 7;
    {
        const char *values[] = {"TuRbO", "extra"};
        emulator_product_monitor_arguments arguments = {1u, values};
        if (!extensions.command.submit(extensions.command.context, LIB_NULL,
                EMULATOR_SESSION_MACHINE_STOPPED, "SpEeD", &arguments, &result) ||
            ibmpc_machine_test_backend_speed != IBMPC_MACHINE_RUNTIME_SPEED_TURBO) return 9;
        arguments.count = 2u;
        if (extensions.command.submit(extensions.command.context, LIB_NULL,
                EMULATOR_SESSION_MACHINE_STOPPED, "speed", &arguments, &result)) return 10;
        if (extensions.command.submit(extensions.command.context, LIB_NULL,
                EMULATOR_SESSION_MACHINE_STOPPED, "info", &arguments, &result)) return 11;
    }
    if (!extensions.command.submit(extensions.command.context, LIB_NULL,
            EMULATOR_SESSION_MACHINE_STOPPED, "FlOpPy",
            &(emulator_product_monitor_arguments){0}, &result) ||
        !result.arm_prompt || lib_text_compare(result.text,
            "Usage: floppy insert <readonly|direct|overlay> <image> | eject\r\n")) return 14;
    if (!extensions.command.submit(extensions.command.context, LIB_NULL,
            EMULATOR_SESSION_MACHINE_RUNNING, "floppy",
            &(emulator_product_monitor_arguments){0}, &result) ||
        lib_text_compare(result.text, "Cannot change floppy media now.\r\n")) return 15;
    const lib_u32 before = ibmpc_machine_test_backend_releases;
    ibmpc_machine_test_backend_reject_release = LIB_TRUE;
    if (machine.composition.destroy(machine.composition.machine) != LIB_STATUS_IO_ERROR ||
        ibmpc_machine_test_backend_releases != before) return 12;
    ibmpc_machine_test_backend_reject_release = LIB_FALSE;
    if (machine.composition.destroy(machine.composition.machine) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_releases != before + 1u) return 13;
    return 0;
}
