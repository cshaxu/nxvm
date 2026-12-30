#include "product/config.h"
#include "lib/base/process_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

lib_bool app_mynes_product_config_parse(const nxvm_backend_request *request,
    app_mynes_product_startup_config *out_config)
{
    if (request->argc != 1) return LIB_FALSE;
    app_mynes_product_startup_config config = {
        .display = request->display == 0 ? KVM_TYPES_SESSION_CONSOLE : KVM_TYPES_SESSION_WINDOW,
        .console_control = request->console_control != 0,
        .initial_full_screen = request->initial_full_screen == 1
    };
    for (lib_size i = 0; i < request->count; ++i) {
        const nxvm_backend_pair *pair = &request->pairs[i];
        if (lib_text_compare(pair->section, "machine")) return LIB_FALSE;
        if (!pair->key) continue;
        if (lib_text_compare(pair->key, "rom")) return LIB_FALSE;
        const lib_size length = lib_text_length(pair->value);
        if (!length || length >= sizeof(config.rom_path)) return LIB_FALSE;
        lib_memory_copy(config.rom_path, pair->value, length + 1u);
        if (!lib_base_process_resolve((char *)config.rom_path, sizeof(config.rom_path),
                request->ini_path)) return LIB_FALSE;
    }
    *out_config = config;
    return LIB_TRUE;
}
