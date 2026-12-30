#include "lib/types/memory_interface.h"
#include "app-myob300/ob300_board_interface.h"
#include "app-myob300/ob300_card_identity.h"
#include "app-myob300/ob300_machine_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/file_interface.h"
#include "nxvm_pc_backend_interface.h"

#define APP_MYOB300_SYSTEM_CARD_PATH "../../nxvm-assets/media-nxvm/ob300/system10-aba-common.bin"
#define APP_MYOB300_CMOS_FILE "myob300/myob300.cmos"

static lib_status app_myob300_product_load_cmos(nxvm_machine_runtime_construction *out)
{
    lib_u8 path[EMULATOR_MACHINE_PATH_CAPACITY];
    lib_storage_file_writer *file = LIB_NULL;
    void *image = LIB_NULL;
    lib_size bytes = 0u;
    lib_status status = nxvm_product_composition_ini_executable_path(APP_MYOB300_CMOS_FILE,
        path, sizeof(path));

    /* An empty file represents a machine with no previous configuration. */
    if (status == LIB_STATUS_OK)
        status = lib_storage_file_writer_open((const char *)path,
            LIB_STORAGE_FILE_WRITER_APPEND, &file);
    if (status == LIB_STATUS_OK) status = lib_storage_file_writer_close(&file);
    if (status == LIB_STATUS_OK)
        status = lib_storage_file_read_owned((const char *)path,
            sizeof(out->cmos_seed), &image, &bytes);
    if (status == LIB_STATUS_OK && bytes != 0u) {
        if (bytes != sizeof(out->cmos_seed)) status = LIB_STATUS_INVALID_ARGUMENT;
        else {
            lib_memory_copy(out->cmos_seed, image, bytes);
            out->cmos_seed_bytes = bytes;
            out->cmos_seed_present = LIB_TRUE;
            lib_memory_copy(out->rtc_seed, image, sizeof(out->rtc_seed));
            out->rtc_seed_present = LIB_TRUE;
        }
    }
    lib_release(image);
    return status;
}

static lib_status app_myob300_product_save_cmos(void *context, nxvm_machine_runtime_instance *machine)
{
    lib_u8 image[NXVM_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES];
    lib_u8 path[EMULATOR_MACHINE_PATH_CAPACITY];
    lib_status status = nxvm_machine_runtime_capture_cmos(machine, image, sizeof(image));

    (void)context;
    if (status == LIB_STATUS_OK)
        status = nxvm_machine_runtime_capture_rtc(machine, image, NXVM_MACHINE_RUNTIME_RTC_SEED_BYTES);
    if (status == LIB_STATUS_OK)
        status = nxvm_product_composition_ini_executable_path(APP_MYOB300_CMOS_FILE, path, sizeof(path));
    if (status == LIB_STATUS_OK)
        status = lib_storage_file_write_all((const char *)path, image, sizeof(image));
    if (status != LIB_STATUS_OK)
        lib_c_fprintf(lib_c_stderr, "MyOB300 could not save %s.\n", APP_MYOB300_CMOS_FILE);
    return status;
}

static lib_status app_myob300_product_prepare(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out)
{
    lib_u8 path[EMULATOR_MACHINE_PATH_CAPACITY];
    lib_status status;

    (void)assets;
    status = nxvm_product_composition_ini_executable_path(APP_MYOB300_SYSTEM_CARD_PATH,
        path, sizeof(path));
    if (status != LIB_STATUS_OK) return status;
    status = app_myob300_machine_prepare(config, (const char *)path, out);
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr,
            "MyOB300 could not prepare the machine. Check the INI and external System Card.\n");
        return status;
    }
    const app_myob300_board_setup *setup = out->profile.context;
    const app_myob300_card_image *image = &setup->common;
    if (app_myob300_card_identity_matches(image->data, image->bytes)) {
        status = app_myob300_product_load_cmos(out);
        if (status == LIB_STATUS_OK) return status;
        lib_c_fprintf(lib_c_stderr, "MyOB300 could not load %s.\n", APP_MYOB300_CMOS_FILE);
    } else {
        status = LIB_STATUS_INVALID_ARGUMENT;
        lib_c_fprintf(lib_c_stderr,
            "MyOB300 System Card does not match the supported System 1.0 ABA image.\n");
    }
    out->profile.release(out->profile.context);
    *out = (nxvm_machine_runtime_construction){0};
    return status;
}

static lib_status app_myob300_product_configure_extensions(void *context,
    nxvm_product_composition_machine *machine, ibmpc_product_extensions *out_extensions)
{
    static const ibmpc_product_hotkey power = {
        .help = {"Ctrl+Alt+O", "operate the OmniBook power switch"}
    };
    lib_status status = nxvm_product_composition_configure_standard_extensions(machine, out_extensions);

    (void)context;
    if (status != LIB_STATUS_OK) return status;
    out_extensions->hotkey.hotkeys = &power;
    out_extensions->hotkey.hotkey_count = 1u;
    return LIB_STATUS_OK;
}

static lib_i32 app_myob300_launch(const nxvm_backend_request *request)
{
    const nxvm_product_composition_machine_binding binding = {
        .name = "hp-omnibook-300",
        .execution = &nxvm_product_composition_execution_request,
        .cpu = X86_CORE_BASE_CPU_PROFILE_AM386SXLV,
        .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
        .initial_speed = NXVM_MACHINE_RUNTIME_SPEED_TURBO,
        .floppy_format = NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K,
        .prepare = app_myob300_product_prepare,
        .save_configuration = app_myob300_product_save_cmos,
        .configure_extensions = app_myob300_product_configure_extensions
    };

    return nxvm_pc_backend_run("MyOB300", request,
        __DATE__ " " __TIME__, &binding);
}

NXVM_BACKEND_DEFINE("myob300", app_myob300_launch)
