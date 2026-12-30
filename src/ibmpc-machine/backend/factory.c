#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

#include "ibmpc-machine/backend/factory_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

static lib_status ibmpc_machine_backend_bind(void *machine, emulator_machine *emulator);
static lib_status ibmpc_machine_backend_release_machine(void *machine);
static lib_status ibmpc_machine_backend_read_information(const void *context, const void *machine,
    ibmpc_machine_backend_information *out_info);
static lib_status ibmpc_machine_backend_read_speed(const void *machine,
    ibmpc_machine_runtime_speed *out_speed);
static lib_status ibmpc_machine_backend_write_speed(void *machine, ibmpc_machine_runtime_speed speed);

lib_status ibmpc_machine_backend_configure_machine(const ibmpc_machine_backend_machine_binding *binding,
    const ibmpc_machine_backend_request *request,
    ibmpc_machine_runtime_config *out_config)
{
    lib_size index;

    if (out_config == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(out_config, 0, sizeof(*out_config));
    if (binding == LIB_NULL || request == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    out_config->cpu_profile = binding->cpu;
    out_config->fpu_profile = binding->fpu;
    out_config->floppy_format = binding->floppy_format;
    out_config->memory_bytes = request->memory_bytes;
    out_config->bios_count = binding->bios_count;
    for (index = 0u; index < IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT; ++index) {
        out_config->floppy_image[index] = index < request->floppy_count ?
            (const char *)request->floppy[index] : LIB_NULL;
        out_config->floppy_mode[index] = request->floppy_mode[index];
    }
    for (index = 0u; index < IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT; ++index) {
        out_config->fixed_disk_image[index] = index < request->fixed_disk_count ?
            (const char *)request->fixed_disk[index] : LIB_NULL;
        out_config->fixed_disk_mode[index] = request->fixed_disk_mode[index];
    }
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_backend_admit_execution(
    const ibmpc_machine_backend_machine_binding *binding,
    ibmpc_machine_runtime_construction *construction)
{
    const ibmpc_machine_backend_execution *request = binding->execution;
    if (request == LIB_NULL) return LIB_STATUS_OK;
    if (request->machine_name == LIB_NULL)
        return request->service_rate == 0u && request->required_capabilities == 0u &&
            !request->service_poll_ticks && !request->strict_data_reload ?
            LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT;
    if (binding->name == LIB_NULL || lib_text_compare(binding->name, request->machine_name) ||
        (binding->cpu != X86_CORE_BASE_CPU_PROFILE_DEFAULT && binding->cpu != request->cpu) ||
        (request->strict_data_reload && !binding->allow_strict_data_reload) ||
        binding->fpu != request->fpu ||
        construction->core_config.cpu_profile != request->cpu ||
        construction->core_config.fpu_profile != request->fpu)
        return LIB_STATUS_UNSUPPORTED;
    return ibmpc_machine_runtime_require_service(construction, request->service_rate,
        request->required_capabilities, request->strict_data_reload, request->service_poll_ticks);
}

lib_status ibmpc_machine_backend_compose_machine(const ibmpc_machine_backend_machine_binding *binding,
    const ibmpc_machine_backend_request *request, ibmpc_machine_backend_machine *out_machine)
{
    ibmpc_machine_runtime_config config;
    ibmpc_machine_runtime_construction construction;
    ibmpc_machine_runtime_instance *machine;
    emulator_machine_driver driver = {0};
    lib_status status;

    if (out_machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = (ibmpc_machine_backend_machine){0};
    if (binding == LIB_NULL || binding->prepare == LIB_NULL ||
        (binding->initial_speed != IBMPC_MACHINE_RUNTIME_SPEED_STANDARD &&
         binding->initial_speed != IBMPC_MACHINE_RUNTIME_SPEED_TURBO))
        return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_machine_backend_configure_machine(binding, request, &config);
    if (status != LIB_STATUS_OK) return status;
    status = binding->prepare(&config, binding->firmware, &construction);
    if (status != LIB_STATUS_OK) return status;

    status = ibmpc_machine_backend_admit_execution(binding, &construction);
    if (status == LIB_STATUS_OK && binding->attach_context != LIB_NULL)
        status = binding->attach_context(binding->context, &construction);
    if (status != LIB_STATUS_OK) {
        if (construction.profile.release != LIB_NULL)
            construction.profile.release(construction.profile.context);
        return status;
    }

    /* Create consumes the prepared profile even when creation fails. */
    const unsigned floppy = construction.floppy_slot_count;
    const unsigned fixed = construction.fixed_disk_slot_count;
    status = ibmpc_machine_runtime_create(&config, &construction, &machine);
    if (status != LIB_STATUS_OK) {
        if (request->floppy_count > floppy || request->fixed_disk_count > fixed) {
            const lib_bool fdd = request->floppy_count > floppy;
            const char *key = fdd ? "floppy_disk" : "fixed_disk";
            const unsigned slot = fdd ? floppy : fixed;
            lib_c_fprintf(lib_c_stderr,
                "%s: nxvm.ini [machine] %s%u=%.256s: only %u %s drive(s). Remove %s%u and %s%u_mode.\n",
                binding->name, key, slot, (const char *)(fdd ? request->floppy[slot] : request->fixed_disk[slot]),
                slot, fdd ? "floppy" : "fixed", key, slot, key, slot);
        } else lib_c_fprintf(lib_c_stderr, "%s: machine creation failed (status %d).\n",
            binding->name, (int)status);
        return status;
    }
    status = ibmpc_machine_runtime_set_speed(machine, binding->initial_speed);
    if (status == LIB_STATUS_OK)
        status = ibmpc_machine_runtime_describe_emulator_driver(machine, &driver);
    if (status != LIB_STATUS_OK) {
        ibmpc_machine_runtime_destroy(machine);
        return status;
    }
    *out_machine = (ibmpc_machine_backend_machine){
        .composition = {
            .machine = machine,
            .driver = driver,
            .bind = ibmpc_machine_backend_bind,
            .destroy = ibmpc_machine_backend_release_machine},
        .context = binding,
        .information = ibmpc_machine_backend_read_information,
        .get_speed = ibmpc_machine_backend_read_speed,
        .set_speed = ibmpc_machine_backend_write_speed
    };
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_backend_bind(void *machine, emulator_machine *emulator)
{ return ibmpc_machine_runtime_bind_emulator_machine(machine, emulator); }

static lib_status ibmpc_machine_backend_release_machine(void *machine)
{
    return ibmpc_machine_runtime_destroy(machine);
}

static lib_status ibmpc_machine_backend_read_information(const void *context, const void *machine,
    ibmpc_machine_backend_information *out_info)
{
    const ibmpc_machine_backend_machine_binding *binding = context;
    ibmpc_machine_runtime_information info;
    lib_status status = ibmpc_machine_runtime_get_information(machine, &info);

    if (status != LIB_STATUS_OK) return status;
    const ibmpc_machine_backend_execution *execution = info.host_service ? binding->execution : LIB_NULL;
    *out_info = (ibmpc_machine_backend_information){
        .machine_name = binding->name,
        .host_service = info.host_service,
        .strict_data_reload = execution != LIB_NULL && execution->strict_data_reload,
        .service_poll_ticks = execution != LIB_NULL ? execution->service_poll_ticks : 0u,
        .cpu_name = info.cpu_name,
        .memory_bytes = info.memory_bytes,
        .floppy_image_bytes = info.floppy_image_bytes,
        .floppy_media_inserted = info.floppy_media_inserted,
        .fixed_disk_present = info.fixed_disk_present,
        .fixed_disk_cylinders = info.fixed_disk_cylinders,
        .fixed_disk_image_bytes = info.fixed_disk_image_bytes,
        .fixed_disk_media_connected = info.fixed_disk_media_connected,
        .external_firmware = info.external_firmware
    };
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_backend_read_speed(const void *machine, ibmpc_machine_runtime_speed *out_speed)
{
    return ibmpc_machine_runtime_get_speed(machine, out_speed);
}

static lib_status ibmpc_machine_backend_write_speed(void *machine, ibmpc_machine_runtime_speed speed)
{
    return ibmpc_machine_runtime_set_speed(machine, speed);
}

lib_status ibmpc_machine_backend_configure_ui(const ibmpc_machine_backend_request *request,
    ibmpc_product_ui_options *out_ui)
{
    if (request == LIB_NULL || out_ui == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    out_ui->console_control = request->console_control != 0;
    out_ui->kvm.display = request->window ? KVM_TYPES_SESSION_WINDOW : KVM_TYPES_SESSION_CONSOLE;
    out_ui->kvm.window.full_screen = request->full_screen;
    return LIB_STATUS_OK;
}
