#include "lib/types/types_interface.h"
#include "lib/types/file.h"

#include "x86-nxvm/product/factory_interface.h"
#include "x86-nxvm/machine/machine_interface.h"

static const emulator_product_help_row x86_nxvm_product_standard_help_rows[] = {
    {"info", "list device information"},
    {"speed [standard|turbo]", ""},
    {"floppy insert <mode> <image>", "insert drive A media while stopped/paused"},
    {"floppy eject", "eject drive A media while stopped/paused"}
};

static lib_status x86_nxvm_product_information_read(const x86_nxvm_product_machine *machine,
    x86_nxvm_product_information *out_info)
{
    if (machine == LIB_NULL || machine->composition.machine == LIB_NULL ||
        machine->information == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    return machine->information(machine->context, machine->composition.machine,
        out_info);
}

static lib_status x86_nxvm_product_speed_read(const x86_nxvm_product_machine *machine,
    x86_nxvm_machine_speed *out_speed)
{
    if (machine == LIB_NULL || machine->composition.machine == LIB_NULL ||
        machine->get_speed == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    return machine->get_speed(machine->composition.machine, out_speed);
}

static lib_status x86_nxvm_product_speed_write(const x86_nxvm_product_machine *machine,
    x86_nxvm_machine_speed speed)
{
    if (machine == LIB_NULL || machine->composition.machine == LIB_NULL ||
        machine->set_speed == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    return machine->set_speed(machine->composition.machine, speed);
}

static void x86_nxvm_product_extension_append(emulator_session_command_result *out,
    const char *format, ...)
{
    lib_size used;
    lib_i32 written;
    lib_c_va_list arguments;

    if (out == LIB_NULL || format == LIB_NULL) return;
    used = lib_text_length((const char *)out->text);
    if (used >= sizeof(out->text)) return;
    lib_c_va_start(arguments, format);
    written = lib_c_vsnprintf((char *)out->text + used,
        sizeof(out->text) - used, format, arguments);
    lib_c_va_end(arguments);
    if (written < 0) {
        out->text[used] = '\0';
        return;
    }
    out->arm_prompt = LIB_TRUE;
}

static lib_bool x86_nxvm_product_extension_equal(const char *text, const char *word)
{
    while (*text != '\0' && *word != '\0') {
        char value = *text++;
        if (value >= 'A' && value <= 'Z') value += 'a' - 'A';
        if (value != *word++) return LIB_FALSE;
    }
    return *text == '\0' && *word == '\0';
}

static lib_bool x86_nxvm_product_extension_floppy_mode(const char *text,
    lib_storage_medium_mode *out_mode)
{
    if (x86_nxvm_product_extension_equal(text, "direct"))
        *out_mode = LIB_STORAGE_MEDIUM_DIRECT;
    else if (x86_nxvm_product_extension_equal(text, "readonly"))
        *out_mode = LIB_STORAGE_MEDIUM_READONLY;
    else if (x86_nxvm_product_extension_equal(text, "overlay"))
        *out_mode = LIB_STORAGE_MEDIUM_OVERLAY;
    else
        return LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool x86_nxvm_product_extension_floppy(emulator_machine *machine,
    emulator_session_machine_state state,
    const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out)
{
    lib_storage_medium_mode mode;

    if (state == EMULATOR_SESSION_MACHINE_RUNNING) {
        x86_nxvm_product_extension_append(out, "Cannot change floppy media now.\r\n");
        return LIB_TRUE;
    }
    if (arguments->count == 1u &&
        x86_nxvm_product_extension_equal(arguments->values[0], "eject")) {
        x86_nxvm_product_extension_append(out,
            emulator_machine_set_removable_media(machine, LIB_NULL,
                LIB_STORAGE_MEDIUM_OVERLAY) ?
            "Floppy disk ejected.\r\n" : "Cannot eject floppy disk.\r\n");
        return LIB_TRUE;
    }
    if (arguments->count != 3u ||
        !x86_nxvm_product_extension_equal(arguments->values[0], "insert") ||
        !x86_nxvm_product_extension_floppy_mode(arguments->values[1], &mode) ||
        arguments->values[2][0] == '\0') {
        x86_nxvm_product_extension_append(out,
            "Usage: floppy insert <readonly|direct|overlay> <image> | floppy eject\r\n");
        return LIB_TRUE;
    }
    x86_nxvm_product_extension_append(out,
        emulator_machine_set_removable_media(machine, arguments->values[2], mode) ?
        "Floppy disk inserted.\r\n" : "Cannot read floppy disk.\r\n");
    return LIB_TRUE;
}

static lib_bool x86_nxvm_product_standard_extension(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *name, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out)
{
    const x86_nxvm_product_machine *app = context;
    x86_nxvm_product_information information;
    x86_nxvm_machine_speed speed;

    (void)machine;
    if (app == LIB_NULL || name == LIB_NULL || arguments == LIB_NULL || out == LIB_NULL)
        return LIB_FALSE;
    *out = (emulator_session_command_result){0};
    if (x86_nxvm_product_extension_equal(name, "info") && arguments->count == 0u) {
        if (x86_nxvm_product_information_read(app, &information) != LIB_STATUS_OK) {
            x86_nxvm_product_extension_append(out, "Machine information unavailable.\r\n");
            return LIB_TRUE;
        }
        x86_nxvm_product_extension_append(out,
            "Device Info\r\n===========\r\nMachine:           %s\r\n"
            "%s%s\r\nRAM Size:          %u %s\r\n"
            "Floppy Disk Drive: %u bytes, %s\r\n",
            information.machine_name,
            information.host_service ? "Execution:         Host ISA + x87 (compatibility)\r\nConfigured CPU:    " :
                "CPU:               Intel ", information.cpu_name,
            (lib_u32)(information.memory_bytes < (1u << 20) ?
                information.memory_bytes >> 10 : information.memory_bytes >> 20),
            information.memory_bytes < (1u << 20) ? "KB" : "MB",
            (lib_u32)information.floppy_image_bytes,
            information.floppy_media_inserted ? "inserted" : "not inserted");
        if (information.strict_data_reload)
            x86_nxvm_product_extension_append(out,
                "Data segments:     Strict reload (no zero-descriptor substitution)\r\n");
        if (information.service_poll_ticks)
            x86_nxvm_product_extension_append(out,
                "Repeated input:    %u ticks per poll, up to %u ms deferred\r\n",
                information.service_poll_ticks, X86_CORE_MACHINE_POLL_MAX_DEFERRED_MS);
        if (information.fixed_disk_present)
            x86_nxvm_product_extension_append(out,
                "Hard Disk Drive:   %u cylinders, %u bytes, %s\r\n",
                (lib_u32)information.fixed_disk_cylinders,
                (lib_u32)information.fixed_disk_image_bytes,
                information.fixed_disk_media_connected ? "connected" : "disconnected");
        x86_nxvm_product_extension_append(out, "\r\nBIOS: %s\r\nRunning: %s\r\n",
            information.external_firmware ? "external ROM mapped at F0000h" :
                "profile ROM mapped",
            state == EMULATOR_SESSION_MACHINE_RUNNING ? "Yes" : "No");
        return LIB_TRUE;
    }
    if (x86_nxvm_product_extension_equal(name, "speed") && arguments->count == 0u) {
        if (x86_nxvm_product_speed_read(app, &speed) == LIB_STATUS_OK)
            x86_nxvm_product_extension_append(out, "Speed: %s\r\n",
                speed == X86_NXVM_MACHINE_SPEED_TURBO ? "turbo" : "standard");
        return LIB_TRUE;
    }
    if (x86_nxvm_product_extension_equal(name, "speed") && arguments->count == 1u &&
        (x86_nxvm_product_extension_equal(arguments->values[0], "standard") ||
         x86_nxvm_product_extension_equal(arguments->values[0], "turbo"))) {
        speed = x86_nxvm_product_extension_equal(arguments->values[0], "turbo") ?
            X86_NXVM_MACHINE_SPEED_TURBO : X86_NXVM_MACHINE_SPEED_STANDARD;
        if (x86_nxvm_product_speed_write(app, speed) == LIB_STATUS_OK)
            x86_nxvm_product_extension_append(out, "Speed: %s\r\n",
                speed == X86_NXVM_MACHINE_SPEED_TURBO ? "turbo" : "standard");
        else
            x86_nxvm_product_extension_append(out,
                "Cannot change speed while session is running.\r\n");
        return LIB_TRUE;
    }
    if (x86_nxvm_product_extension_equal(name, "floppy"))
        return x86_nxvm_product_extension_floppy(machine, state, arguments, out);
    return LIB_FALSE;
}

lib_status x86_nxvm_product_configure_standard_extensions(x86_nxvm_product_machine *app,
    x86_ibmpc_product_command_extensions *out_extensions)
{
    if (app == LIB_NULL || out_extensions == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_extensions = (x86_ibmpc_product_command_extensions){
        .context = app,
        .submit = x86_nxvm_product_standard_extension,
        .help = {x86_nxvm_product_standard_help_rows,
            sizeof(x86_nxvm_product_standard_help_rows) / sizeof(x86_nxvm_product_standard_help_rows[0])}
    };
    return LIB_STATUS_OK;
}
