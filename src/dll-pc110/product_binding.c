#include "lib/types/memory_interface.h"
#include "dll-pc110/product_binding_interface.h"
#include "dll-pc110/product_context.h"
#include "dll-pc110/pc110_cmos_interface.h"
#include "dll-pc110/pc110_plan_interface.h"
#include "ibmpc-machine/backend/startup_interface.h"

#ifndef DLL_PC110_MACHINE_KEY
#error "PC110 build must select one fixed machine key."
#endif

static lib_status dll_pc110_prepare(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out)
{
    lib_u8 path[1024];
    lib_u8 image[IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES];
    ibmpc_machine_runtime_assets selected;
    lib_bool present = LIB_FALSE;
    lib_status status;

    if (config == LIB_NULL || assets == LIB_NULL || out == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out = (ibmpc_machine_runtime_construction){0};
    status = ibmpc_machine_backend_ini_executable_path(dll_pc110_cmos_name,
        path, sizeof(path));
    if (status == LIB_STATUS_OK)
        status = dll_pc110_cmos_load((const char *)path, image, &present);
    if (status != LIB_STATUS_OK) return status;
    selected = *assets;
    if (present) selected.cmos_seed = (ibmpc_machine_runtime_asset_bytes){image, sizeof(image)};
    status = dll_pc110_machine_construction_create(config, &selected, out);
    if (status == LIB_STATUS_OK && present && image[0x0du] == 0x80u) {
        lib_memory_copy(out->rtc_seed, image, sizeof(out->rtc_seed));
        out->rtc_seed_present = LIB_TRUE;
    }
    return status;
}

static lib_bool dll_pc110_product_submit(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments, emulator_session_command_result *out)
{
    dll_pc110_product_context *product = context;
    if (product == LIB_NULL) return LIB_FALSE;
    if (dll_pc110_product_card_submit(&product->cards, machine, state, name, arguments, out)) return LIB_TRUE;
    return product->standard.command.submit(product->standard.command.context, machine, state, name, arguments, out);
}

static lib_status dll_pc110_product_configure_extensions(void *context,
    ibmpc_machine_backend_machine *machine, ibmpc_product_extensions *out)
{
    dll_pc110_product_context *product = context;
    lib_status status;
    if (product == LIB_NULL || out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_machine_backend_configure_standard_extensions(machine, &product->standard);
    if (status != LIB_STATUS_OK) return status;
    if (product->standard.command.help.count + 2u > sizeof(product->help) / sizeof(product->help[0]))
        return LIB_STATUS_LIMIT_EXCEEDED;
    for (lib_size index = 0u; index < product->standard.command.help.count; ++index)
        product->help[index] = product->standard.command.help.rows[index];
    product->help[product->standard.command.help.count] = (emulator_product_help_row){
        "pccard insert <a|b> <mode> <common> <attribute>", "schedule a memory card while stopped"};
    product->help[product->standard.command.help.count + 1u] = (emulator_product_help_row){
        "pccard eject <a|b>", "schedule card removal while stopped"};
    *out = (ibmpc_product_extensions){.command.context = product,
        .command.submit = dll_pc110_product_submit,
        .command.help = {product->help, product->standard.command.help.count + 2u}};
    return LIB_STATUS_OK;
}

static lib_status dll_pc110_save_configuration(void *context, ibmpc_machine_runtime_instance *machine)
{
    dll_pc110_product_context *product = context;
    lib_u8 path[1024];
    lib_status status;
    if (product == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_machine_backend_ini_executable_path(dll_pc110_cmos_name, path, sizeof(path));
    if (status == LIB_STATUS_OK) status = dll_pc110_cmos_save((const char *)path, machine);
    if (status != LIB_STATUS_OK) return status;
    status = dll_pc110_machine_close_audio(product);
    if (status == LIB_STATUS_OK) status = dll_pc110_machine_release_cards(product);
    if (status == LIB_STATUS_OK) status = dll_pc110_product_cards_close_pending(&product->cards);
    return status;
}

const ibmpc_machine_backend_machine_binding dll_pc110_machine = {
    .name = DLL_PC110_MACHINE_KEY,
    .execution = &ibmpc_machine_backend_execution_request,
    .allow_strict_data_reload = LIB_TRUE,
    .cpu = X86_CORE_BASE_CPU_PROFILE_80486SX,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    /* The selected PC110 firmware performs long, intentional port-61 delay
     * loops during POST.  Reuse the existing non-pacing runner policy rather
     * than special-casing BIOS code; the user may still select standard. */
    .initial_speed = IBMPC_MACHINE_RUNTIME_SPEED_TURBO,
    .floppy_format = IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K,
    .bios_count = 1u,
    .firmware = &dll_pc110_firmware_assets,
    .prepare = dll_pc110_prepare,
    .attach_context = dll_pc110_machine_attach_product,
    .save_configuration = dll_pc110_save_configuration,
    .configure_extensions = dll_pc110_product_configure_extensions
};
