#include "lib/types/types_interface.h"

#include "x86-nxvm/product/factory_interface.h"
#include "x86-nxvm/machine/machine_interface.h"

static lib_status x86_nxvm_product_bind(void *machine, emulator_machine *emulator);
static lib_status x86_nxvm_product_release_machine(void *machine);
static lib_status x86_nxvm_product_read_information(const void *context, const void *machine,
    x86_nxvm_product_information *out_info);
static lib_status x86_nxvm_product_read_speed(const void *machine,
    x86_nxvm_machine_speed *out_speed);
static lib_status x86_nxvm_product_write_speed(void *machine, x86_nxvm_machine_speed speed);

lib_status x86_nxvm_product_configure_machine(const x86_nxvm_product_machine_binding *binding,
    const x86_nxvm_product_request *request,
    x86_nxvm_machine_config *out_config)
{
    lib_size index;

    if (out_config == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(out_config, 0, sizeof(*out_config));
    if (binding == LIB_NULL || request == LIB_NULL || (lib_text_compare((const char *)request->display, "console") != 0 &&
         lib_text_compare((const char *)request->display, "window") != 0)) return LIB_STATUS_INVALID_ARGUMENT;
    out_config->cpu_profile = binding->cpu;
    out_config->fpu_profile = binding->fpu;
    out_config->floppy_format = binding->floppy_format;
    out_config->memory_bytes = request->memory_bytes;
    out_config->bios_count = binding->bios_count;
    for (index = 0u; index < X86_NXVM_MACHINE_FLOPPY_SLOT_COUNT; ++index) {
        out_config->floppy_image[index] = index < request->floppy_count ?
            (const char *)request->floppy[index] : LIB_NULL;
        out_config->floppy_mode[index] = request->floppy_mode[index];
    }
    for (index = 0u; index < X86_NXVM_MACHINE_FIXED_DISK_SLOT_COUNT; ++index) {
        out_config->fixed_disk_image[index] = index < request->fixed_disk_count ?
            (const char *)request->fixed_disk[index] : LIB_NULL;
        out_config->fixed_disk_mode[index] = request->fixed_disk_mode[index];
    }
    return LIB_STATUS_OK;
}

static lib_status x86_nxvm_product_admit_execution(
    const x86_nxvm_product_machine_binding *binding,
    x86_nxvm_machine_construction *construction)
{
    const x86_nxvm_product_execution *request = binding->execution;
    if (request == LIB_NULL) return LIB_STATUS_OK;
    if (request->machine_name == LIB_NULL)
        return request->service_rate == 0u && request->required_capabilities == 0u &&
            !request->service_poll_ticks && !request->strict_data_reload ?
            LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT;
    if (binding->name == LIB_NULL || lib_text_compare(binding->name, request->machine_name) ||
        (binding->cpu != X86_CORE_CPU_PROFILE_DEFAULT && binding->cpu != request->cpu) ||
        (request->strict_data_reload && !binding->allow_strict_data_reload) ||
        binding->fpu != request->fpu ||
        construction->core_config.cpu_profile != request->cpu ||
        construction->core_config.fpu_profile != request->fpu)
        return LIB_STATUS_UNSUPPORTED;
    return x86_nxvm_machine_require_service(construction, request->service_rate,
        request->required_capabilities, request->strict_data_reload, request->service_poll_ticks);
}

lib_status x86_nxvm_product_compose_machine(const x86_nxvm_product_machine_binding *binding,
    const x86_nxvm_product_request *request, x86_nxvm_product_machine *out_machine)
{
    x86_nxvm_machine_config config;
    x86_nxvm_machine_construction construction;
    x86_nxvm_machine *machine = LIB_NULL;
    emulator_machine_driver driver = {0};
    lib_status status;

    if (out_machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = (x86_nxvm_product_machine){0};
    if (binding == LIB_NULL || binding->prepare == LIB_NULL ||
        (binding->initial_speed != X86_NXVM_MACHINE_SPEED_STANDARD &&
         binding->initial_speed != X86_NXVM_MACHINE_SPEED_TURBO))
        return LIB_STATUS_INVALID_ARGUMENT;
    status = x86_nxvm_product_configure_machine(binding, request, &config);
    if (status == LIB_STATUS_OK)
        status = binding->prepare(&config, binding->firmware, &construction);
    if (status == LIB_STATUS_OK) {
        status = x86_nxvm_product_admit_execution(binding, &construction);
        if (status == LIB_STATUS_OK && binding->attach_context != LIB_NULL)
            status = binding->attach_context(binding->context, &construction);
        if (status != LIB_STATUS_OK && construction.profile.release != LIB_NULL)
            construction.profile.release(construction.profile.context);
    }
    if (status == LIB_STATUS_OK)
        status = x86_nxvm_machine_create(&config, &construction, &machine);
    if (status == LIB_STATUS_OK)
        status = x86_nxvm_machine_set_speed(machine, binding->initial_speed);
    if (status == LIB_STATUS_OK)
        status = x86_nxvm_machine_describe_emulator_driver(machine, &driver);
    if (status != LIB_STATUS_OK) {
        x86_nxvm_machine_destroy(machine);
        return status;
    }
    *out_machine = (x86_nxvm_product_machine){
        .composition = {
            .machine = machine,
            .driver = driver,
            .bind = x86_nxvm_product_bind,
            .destroy = x86_nxvm_product_release_machine},
        .context = binding,
        .information = x86_nxvm_product_read_information,
        .get_speed = x86_nxvm_product_read_speed,
        .set_speed = x86_nxvm_product_write_speed
    };
    return LIB_STATUS_OK;
}

static lib_status x86_nxvm_product_bind(void *machine, emulator_machine *emulator)
{ return x86_nxvm_machine_bind_emulator_machine(machine, emulator); }

static lib_status x86_nxvm_product_release_machine(void *machine)
{
    return x86_nxvm_machine_destroy(machine);
}

static lib_status x86_nxvm_product_read_information(const void *context, const void *machine,
    x86_nxvm_product_information *out_info)
{
    const x86_nxvm_product_machine_binding *binding = context;
    x86_nxvm_machine_information info;
    lib_status status = x86_nxvm_machine_get_information(machine, &info);

    if (status != LIB_STATUS_OK) return status;
    *out_info = (x86_nxvm_product_information){
        .machine_name = binding->name,
        .host_service = info.host_service,
        .strict_data_reload = info.host_service && binding->execution != LIB_NULL &&
            binding->execution->strict_data_reload,
        .service_poll_ticks = info.host_service && binding->execution != LIB_NULL ?
            binding->execution->service_poll_ticks : 0u,
        .cpu_name = x86_core_cpu_profile_name(info.cpu_profile),
        .memory_bytes = info.memory_bytes,
        .floppy_image_bytes = info.floppy_image_bytes,
        .floppy_media_inserted = info.floppy_media_inserted ? LIB_TRUE : LIB_FALSE,
        .fixed_disk_present = info.fixed_disk_present ? LIB_TRUE : LIB_FALSE,
        .fixed_disk_cylinders = info.fixed_disk_cylinders,
        .fixed_disk_image_bytes = info.fixed_disk_image_bytes,
        .fixed_disk_media_connected = info.fixed_disk_media_connected ? LIB_TRUE : LIB_FALSE,
        .external_firmware = info.external_firmware ? LIB_TRUE : LIB_FALSE
    };
    return LIB_STATUS_OK;
}

static lib_status x86_nxvm_product_read_speed(const void *machine, x86_nxvm_machine_speed *out_speed)
{
    return x86_nxvm_machine_get_speed(machine, out_speed);
}

static lib_status x86_nxvm_product_write_speed(void *machine, x86_nxvm_machine_speed speed)
{
    return x86_nxvm_machine_set_speed(machine, speed);
}

lib_status x86_nxvm_product_configure_ui(const x86_nxvm_product_request *request,
    x86_ibmpc_product_ui_options *out_ui)
{
    if (request == LIB_NULL || out_ui == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (lib_text_compare((const char *)request->display, "console") == 0)
        out_ui->display = EMULATOR_SESSION_DISPLAY_CONSOLE;
    else if (lib_text_compare((const char *)request->display, "window") == 0)
        out_ui->display = EMULATOR_SESSION_DISPLAY_WINDOW;
    else
        return LIB_STATUS_INVALID_ARGUMENT;
    out_ui->console_control = request->console_control != 0 ? LIB_TRUE : LIB_FALSE;
    return LIB_STATUS_OK;
}
