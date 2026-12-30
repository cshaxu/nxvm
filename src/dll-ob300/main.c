#include "nxvm_storage_interface.h"
#include "lib/types/memory_interface.h"
#include "dll-ob300/ob300_board_interface.h"
#include "dll-ob300/ob300_card_identity.h"
#include "dll-ob300/ob300_machine_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-machine/backend/pc_interface.h"

#define DLL_OB300_SYSTEM_CARD_PATH "../../nxvm-assets/media-nxvm/ob300/system10-aba-common.bin"
#define DLL_OB300_CMOS_FILE "myob300/myob300.cmos"

static lib_status dll_ob300_product_load_cmos(ibmpc_machine_runtime_construction *out)
{
    lib_u8 path[EMULATOR_MACHINE_PATH_CAPACITY];
    lib_storage_file_writer *file = LIB_NULL;
    void *image = LIB_NULL;
    lib_size bytes = 0u;
    lib_status status = ibmpc_machine_backend_ini_executable_path(DLL_OB300_CMOS_FILE,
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
    exe_nxvm_storage_release(image);
    return status;
}

static lib_status dll_ob300_product_save_cmos(void *context, ibmpc_machine_runtime_instance *machine)
{
    lib_u8 image[IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES];
    lib_u8 path[EMULATOR_MACHINE_PATH_CAPACITY];
    lib_status status = ibmpc_machine_runtime_capture_cmos(machine, image, sizeof(image));

    (void)context;
    if (status == LIB_STATUS_OK)
        status = ibmpc_machine_runtime_capture_rtc(machine, image, IBMPC_MACHINE_RUNTIME_RTC_SEED_BYTES);
    if (status == LIB_STATUS_OK)
        status = ibmpc_machine_backend_ini_executable_path(DLL_OB300_CMOS_FILE, path, sizeof(path));
    if (status == LIB_STATUS_OK)
        status = lib_storage_file_write_all((const char *)path, image, sizeof(image));
    if (status != LIB_STATUS_OK)
        lib_c_fprintf(lib_c_stderr, "HP OmniBook 300 could not save %s.\n", DLL_OB300_CMOS_FILE);
    return status;
}

static lib_status dll_ob300_product_prepare(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out)
{
    lib_u8 path[EMULATOR_MACHINE_PATH_CAPACITY];
    lib_status status;

    (void)assets;
    status = ibmpc_machine_backend_ini_executable_path(DLL_OB300_SYSTEM_CARD_PATH,
        path, sizeof(path));
    if (status != LIB_STATUS_OK) return status;
    status = dll_ob300_machine_prepare(config, (const char *)path, out);
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr,
            "HP OmniBook 300 could not prepare the machine. Check the INI and external System Card.\n");
        return status;
    }
    const dll_ob300_board_setup *setup = out->profile.context;
    const dll_ob300_card_image *image = &setup->common;
    if (dll_ob300_card_identity_matches(image->data, image->bytes)) {
        status = dll_ob300_product_load_cmos(out);
        if (status == LIB_STATUS_OK) return status;
        lib_c_fprintf(lib_c_stderr, "HP OmniBook 300 could not load %s.\n", DLL_OB300_CMOS_FILE);
    } else {
        status = LIB_STATUS_INVALID_ARGUMENT;
        lib_c_fprintf(lib_c_stderr,
            "HP OmniBook 300 System Card does not match the supported System 1.0 ABA image.\n");
    }
    out->profile.release(out->profile.context);
    *out = (ibmpc_machine_runtime_construction){0};
    return status;
}

static lib_status dll_ob300_product_configure_extensions(void *context,
    ibmpc_machine_backend_machine *machine, ibmpc_product_extensions *out_extensions)
{
    static const ibmpc_product_hotkey power = {
        .help = {"Ctrl+Alt+O", "operate the OmniBook power switch"}
    };
    lib_status status = ibmpc_machine_backend_configure_standard_extensions(machine, out_extensions);

    (void)context;
    if (status != LIB_STATUS_OK) return status;
    out_extensions->hotkey.hotkeys = &power;
    out_extensions->hotkey.hotkey_count = 1u;
    return LIB_STATUS_OK;
}

static lib_i32 dll_ob300_launch(const nxvm_backend_request *request)
{
    const ibmpc_machine_backend_machine_binding binding = {
        .name = "hp-omnibook-300",
        .execution = &ibmpc_machine_backend_execution_request,
        .cpu = X86_CORE_BASE_CPU_PROFILE_AM386SXLV,
        .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
        .initial_speed = IBMPC_MACHINE_RUNTIME_SPEED_TURBO,
        .floppy_format = IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K,
        .prepare = dll_ob300_product_prepare,
        .save_configuration = dll_ob300_product_save_cmos,
        .configure_extensions = dll_ob300_product_configure_extensions
    };

    return ibmpc_machine_backend_pc_run(request, "ob300", &binding);
}

NXVM_BACKEND_DEFINE("HP OmniBook 300", dll_ob300_launch)
