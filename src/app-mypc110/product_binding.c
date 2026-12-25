#include "lib/types/memory_interface.h"
#include "app-mypc110/product_binding_interface.h"
#include "app-mypc110/product_context.h"
#include "app-mypc110/pc110_cmos_interface.h"
#include "app-mypc110/pc110_plan_interface.h"
#include "nxvm-product/composition/startup_interface.h"

#ifndef APP_MYPC110_MACHINE_KEY
#error "MyPC110 build must select one fixed machine key."
#endif

static lib_status app_mypc110_prepare(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out)
{
    lib_u8 path[1024];
    lib_u8 image[NXVM_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES];
    nxvm_machine_runtime_assets selected;
    lib_bool present = LIB_FALSE;
    lib_status status;

    if (config == LIB_NULL || assets == LIB_NULL || out == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out = (nxvm_machine_runtime_construction){0};
    status = nxvm_product_composition_ini_executable_path(app_mypc110_cmos_name,
        path, sizeof(path));
    if (status == LIB_STATUS_OK)
        status = app_mypc110_cmos_load((const char *)path, image, &present);
    if (status != LIB_STATUS_OK) return status;
    selected = *assets;
    if (present) selected.cmos_seed = (nxvm_machine_runtime_asset_bytes){image, sizeof(image)};
    status = app_mypc110_machine_construction_create(config, &selected, out);
    if (status == LIB_STATUS_OK && present && image[0x0du] == 0x80u) {
        lib_memory_copy(out->rtc_seed, image, sizeof(out->rtc_seed));
        out->rtc_seed_present = LIB_TRUE;
    }
    return status;
}

static lib_bool app_mypc110_product_submit(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments, emulator_session_command_result *out)
{
    app_mypc110_product_context *product = context;
    if (product == LIB_NULL) return LIB_FALSE;
    if (app_mypc110_product_card_submit(&product->cards, machine, state, name, arguments, out)) return LIB_TRUE;
    return product->standard.command.submit(product->standard.command.context, machine, state, name, arguments, out);
}

static lib_status app_mypc110_product_configure_extensions(void *context,
    nxvm_product_composition_machine *machine, ibmpc_product_extensions *out)
{
    app_mypc110_product_context *product = context;
    lib_status status;
    if (product == LIB_NULL || out == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = nxvm_product_composition_configure_standard_extensions(machine, &product->standard);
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
        .command.submit = app_mypc110_product_submit,
        .command.help = {product->help, product->standard.command.help.count + 2u}};
    return LIB_STATUS_OK;
}

static lib_status app_mypc110_save_configuration(void *context, nxvm_machine_runtime_instance *machine)
{
    app_mypc110_product_context *product = context;
    lib_u8 path[1024];
    lib_status status;
    if (product == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = nxvm_product_composition_ini_executable_path(app_mypc110_cmos_name, path, sizeof(path));
    if (status == LIB_STATUS_OK) status = app_mypc110_cmos_save((const char *)path, machine);
    if (status != LIB_STATUS_OK) return status;
    status = app_mypc110_machine_close_audio(product);
    if (status == LIB_STATUS_OK) status = app_mypc110_machine_release_cards(product);
    if (status == LIB_STATUS_OK) status = app_mypc110_product_cards_close_pending(&product->cards);
    return status;
}

const nxvm_product_composition_machine_binding app_mypc110_machine = {
    .name = APP_MYPC110_MACHINE_KEY,
    .execution = &nxvm_product_composition_execution_request,
    .allow_strict_data_reload = LIB_TRUE,
    .cpu = X86_CORE_BASE_CPU_PROFILE_80486SX,
    .fpu = X86_CORE_BASE_FPU_PROFILE_NONE,
    /* The selected PC110 firmware performs long, intentional port-61 delay
     * loops during POST.  Reuse the existing non-pacing runner policy rather
     * than special-casing BIOS code; the user may still select standard. */
    .initial_speed = NXVM_MACHINE_RUNTIME_SPEED_TURBO,
    .floppy_format = NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K,
    .bios_count = 1u,
    .firmware = &app_mypc110_firmware_assets,
    .prepare = app_mypc110_prepare,
    .attach_context = app_mypc110_machine_attach_product,
    .save_configuration = app_mypc110_save_configuration,
    .configure_extensions = app_mypc110_product_configure_extensions
};
