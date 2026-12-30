#include "lib/types/file_interface.h"
#include "product/config.h"
#include "lib/base/process_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

lib_bool dll_nes_product_config_parse(const nxvm_backend_request *request,
    dll_nes_product_startup_config *out_config)
{
    if (request->argc != 1) return LIB_FALSE;
    dll_nes_product_startup_config config = {
        .display = request->display == 0 ? KVM_TYPES_SESSION_CONSOLE : KVM_TYPES_SESSION_WINDOW,
        .console_control = request->console_control != 0,
        .initial_full_screen = request->initial_full_screen == 1
    };
    for (lib_size i = 0; i < request->count; ++i) {
        const nxvm_backend_pair *pair = &request->pairs[i];
        if (lib_text_compare(pair->section, "machine")) {
            lib_c_fprintf(lib_c_stderr, "NES: unexpected [%s], expected [machine].\n", pair->section);
            return LIB_FALSE;
        }
        if (!pair->key) continue;
        const lib_size length = lib_text_length(pair->value);
        if (lib_text_compare(pair->key, "rom") || !length || length >= sizeof(config.rom_path) ||
            (pair->value[1] == ':' && pair->value[2] != '/' && pair->value[2] != '\\')) {
            lib_c_fprintf(lib_c_stderr, "NES: [machine] %s=%.256s: expected rom with a valid path.\n",
                pair->key, pair->value);
            return LIB_FALSE;
        }
        lib_memory_copy(config.rom_path, pair->value, length + 1u);
        if (!lib_base_process_resolve((char *)config.rom_path, sizeof(config.rom_path),
                request->ini_path)) return LIB_FALSE;
    }
    *out_config = config;
    return LIB_TRUE;
}
