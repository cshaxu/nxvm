#include "lib/types/memory_interface.h"
#include "lib/base/text_interface.h"
#include "ibmpc-product/floppy_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-machine/backend/factory_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

static void ibmpc_machine_backend_extension_append(emulator_session_command_result *out,
    const char *format, ...)
{
    lib_size used;
    lib_i32 written;
    lib_c_va_list arguments;

    used = lib_text_length((const char *)out->text);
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

static lib_bool ibmpc_machine_backend_extension_speed(const ibmpc_machine_backend_machine *app,
    const emulator_product_monitor_arguments *arguments, emulator_session_command_result *out)
{
    ibmpc_machine_runtime_speed speed;
    void *target = app->composition.machine;

    if (arguments->count == 0u) {
        if (target == LIB_NULL || app->get_speed == LIB_NULL ||
            app->get_speed(target, &speed) != LIB_STATUS_OK)
            return LIB_TRUE;
    } else {
        if (arguments->count != 1u) return LIB_FALSE;
        if (lib_base_text_ascii_equal(arguments->values[0], "standard"))
            speed = IBMPC_MACHINE_RUNTIME_SPEED_STANDARD;
        else if (lib_base_text_ascii_equal(arguments->values[0], "turbo"))
            speed = IBMPC_MACHINE_RUNTIME_SPEED_TURBO;
        else return LIB_FALSE;
        if (target == LIB_NULL || app->set_speed == LIB_NULL ||
            app->set_speed(target, speed) != LIB_STATUS_OK) {
            ibmpc_machine_backend_extension_append(out,
                "Cannot change speed while session is running.\r\n");
            return LIB_TRUE;
        }
    }
    ibmpc_machine_backend_extension_append(out, "Speed: %s\r\n",
        speed == IBMPC_MACHINE_RUNTIME_SPEED_TURBO ? "turbo" : "standard");
    return LIB_TRUE;
}

static lib_bool ibmpc_machine_backend_extension_info(const ibmpc_machine_backend_machine *app,
    emulator_session_machine_state state, emulator_session_command_result *out)
{
    ibmpc_machine_backend_information information;

    if (app->composition.machine == LIB_NULL || app->information == LIB_NULL ||
        app->information(app->context, app->composition.machine, &information) != LIB_STATUS_OK) {
        ibmpc_machine_backend_extension_append(out, "Machine information unavailable.\r\n");
        return LIB_TRUE;
    }
    const lib_bool kib = information.memory_bytes < (1u << 20);
    ibmpc_machine_backend_extension_append(out,
        "Device Info\r\n===========\r\nMachine:           %s\r\n"
        "%s%s\r\nRAM Size:          %u %s\r\n"
        "Floppy Disk Drive: %u bytes, %s\r\n",
        information.machine_name,
        information.host_service ? "Execution:         Host ISA + x87 (compatibility)\r\nConfigured CPU:    " :
            "CPU:               Intel ", information.cpu_name,
        (lib_u32)(information.memory_bytes >> (kib ? 10 : 20)), kib ? "KB" : "MB",
        (lib_u32)information.floppy_image_bytes,
        information.floppy_media_inserted ? "inserted" : "not inserted");
    if (information.strict_data_reload)
        ibmpc_machine_backend_extension_append(out,
            "Data segments:     Strict reload (no zero-descriptor substitution)\r\n");
    if (information.service_poll_ticks)
        ibmpc_machine_backend_extension_append(out,
            "Repeated input:    %u ticks per poll, up to %u ms deferred\r\n",
            information.service_poll_ticks, X86_CORE_BASE_MACHINE_POLL_MAX_DEFERRED_MS);
    if (information.fixed_disk_present)
        ibmpc_machine_backend_extension_append(out,
            "Hard Disk Drive:   %u cylinders, %u bytes, %s\r\n",
            (lib_u32)information.fixed_disk_cylinders,
            (lib_u32)information.fixed_disk_image_bytes,
            information.fixed_disk_media_connected ? "connected" : "disconnected");
    ibmpc_machine_backend_extension_append(out, "\r\nBIOS: %s\r\nRunning: %s\r\n",
        information.external_firmware ? "external ROM mapped at F0000h" :
            "profile ROM mapped",
        state == EMULATOR_SESSION_MACHINE_RUNNING ? "Yes" : "No");
    return LIB_TRUE;
}

static lib_bool ibmpc_machine_backend_standard_extension(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *name, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out)
{
    const ibmpc_machine_backend_machine *app = context;

    *out = (emulator_session_command_result){0};
    if (lib_base_text_ascii_equal(name, "info") && arguments->count == 0u)
        return ibmpc_machine_backend_extension_info(app, state, out);

    if (lib_base_text_ascii_equal(name, "speed"))
        return ibmpc_machine_backend_extension_speed(app, arguments, out);
    return ibmpc_product_floppy.submit(ibmpc_product_floppy.context, machine, state,
        name, arguments, out);
}

lib_status ibmpc_machine_backend_configure_standard_extensions(ibmpc_machine_backend_machine *app,
    ibmpc_product_extensions *out_extensions)
{
    if (app == LIB_NULL || out_extensions == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    app->help[0] = (emulator_product_help_row){"info", "list device information"};
    app->help[1] = (emulator_product_help_row){"speed [standard|turbo]", ""};
    lib_memory_copy(app->help + 2, ibmpc_product_floppy.help.rows,
        IBMPC_PRODUCT_FLOPPY_HELP_COUNT * sizeof(app->help[0]));
    *out_extensions = (ibmpc_product_extensions){
        .command.context = app,
        .command.submit = ibmpc_machine_backend_standard_extension,
        .command.help = {app->help, sizeof(app->help) / sizeof(app->help[0])}
    };
    return LIB_STATUS_OK;
}
