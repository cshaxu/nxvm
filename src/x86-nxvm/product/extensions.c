#include "lib/types/memory_interface.h"
#include "lib/base/text_interface.h"
#include "ibmpc-product/floppy_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"

#include "x86-nxvm/product/factory_interface.h"
#include "x86-nxvm/machine/machine_interface.h"

static const emulator_product_help_row x86_nxvm_product_standard_help_rows[] = {
    {"info", "list device information"},
    {"speed [standard|turbo]", ""},
    {"floppy insert <mode> <image>", "insert drive A media while stopped/paused"},
    {"floppy eject", "eject drive A media while stopped/paused"}
};

static void x86_nxvm_product_extension_append(emulator_session_command_result *out,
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

static lib_bool x86_nxvm_product_extension_speed(const x86_nxvm_product_machine *app,
    const emulator_product_monitor_arguments *arguments, emulator_session_command_result *out)
{
    x86_nxvm_machine_speed speed;
    void *target = app->composition.machine;

    if (arguments->count == 0u) {
        if (target == LIB_NULL || app->get_speed == LIB_NULL ||
            app->get_speed(target, &speed) != LIB_STATUS_OK)
            return LIB_TRUE;
    } else {
        if (arguments->count != 1u) return LIB_FALSE;
        if (lib_base_text_ascii_equal(arguments->values[0], "standard"))
            speed = X86_NXVM_MACHINE_SPEED_STANDARD;
        else if (lib_base_text_ascii_equal(arguments->values[0], "turbo"))
            speed = X86_NXVM_MACHINE_SPEED_TURBO;
        else return LIB_FALSE;
        if (target == LIB_NULL || app->set_speed == LIB_NULL ||
            app->set_speed(target, speed) != LIB_STATUS_OK) {
            x86_nxvm_product_extension_append(out,
                "Cannot change speed while session is running.\r\n");
            return LIB_TRUE;
        }
    }
    x86_nxvm_product_extension_append(out, "Speed: %s\r\n",
        speed == X86_NXVM_MACHINE_SPEED_TURBO ? "turbo" : "standard");
    return LIB_TRUE;
}

static lib_bool x86_nxvm_product_standard_extension(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *name, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out)
{
    const x86_nxvm_product_machine *app = context;
    x86_nxvm_product_information information;

    if (app == LIB_NULL || name == LIB_NULL || arguments == LIB_NULL || out == LIB_NULL)
        return LIB_FALSE;
    *out = (emulator_session_command_result){0};
    if (lib_base_text_ascii_equal(name, "info") && arguments->count == 0u) {
        if (app->composition.machine == LIB_NULL || app->information == LIB_NULL ||
            app->information(app->context, app->composition.machine, &information) != LIB_STATUS_OK) {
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
    if (lib_base_text_ascii_equal(name, "speed"))
        return x86_nxvm_product_extension_speed(app, arguments, out);
    if (!ibmpc_product_floppy.submit(ibmpc_product_floppy.context, machine, state,
            name, arguments, out)) return LIB_FALSE;
    /* Keep the established PC monitor wording. Floppy owns dispatch and I/O. */
    static const struct { const char *shared, *local; } messages[] = {
        {"Floppy inserted.\r\n", "Floppy disk inserted.\r\n"},
        {"Floppy ejected.\r\n", "Floppy disk ejected.\r\n"},
        {"Cannot eject floppy.\r\n", "Cannot eject floppy disk.\r\n"},
        {"Cannot insert floppy.\r\n", "Cannot read floppy disk.\r\n"},
        {"Usage: floppy insert <readonly|direct|overlay> <image> | eject\r\n",
         "Usage: floppy insert <readonly|direct|overlay> <image> | floppy eject\r\n"}
    };
    for (lib_size i = 0; i < sizeof(messages) / sizeof(messages[0]); ++i) {
        if (!lib_text_compare((const char *)out->text, messages[i].shared)) {
            lib_memory_copy(out->text, messages[i].local, lib_text_length(messages[i].local) + 1u);
            break;
        }
    }
    return LIB_TRUE;
}

lib_status x86_nxvm_product_configure_standard_extensions(x86_nxvm_product_machine *app,
    ibmpc_product_extensions *out_extensions)
{
    if (app == LIB_NULL || out_extensions == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_extensions = (ibmpc_product_extensions){
        .command.context = app,
        .command.submit = x86_nxvm_product_standard_extension,
        .command.help = {x86_nxvm_product_standard_help_rows,
            sizeof(x86_nxvm_product_standard_help_rows) / sizeof(x86_nxvm_product_standard_help_rows[0])}
    };
    return LIB_STATUS_OK;
}
