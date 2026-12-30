#ifndef NXVM_PRODUCT_TEST_SETUP_INI_FIXTURE_INTERFACE_H
#define NXVM_PRODUCT_TEST_SETUP_INI_FIXTURE_INTERFACE_H

#include "lib/ini/ini_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "nxvm-product/composition/ini_interface.h"

/* Standalone hardware tests consume fixture files without loading a host. */
static inline lib_status nxvm_product_test_setup_document(const char *anchor,
    const lib_u8 *name, lib_u8 *document, nxvm_product_composition_request *out_request)
{
    nxvm_product_composition_settings settings = {0};
    char *cursor = (char *)document;
    const char *section = LIB_NULL, *key, *value;
    const char *keys[16];
    lib_size count = 0;
    lib_bool control = LIB_FALSE;
    lib_ini_kind kind;
    while ((kind = lib_ini_next(&cursor, &key, &value)) != LIB_INI_END) {
        if (kind == LIB_INI_SECTION) {
            section = key;
            continue;
        }
        if (!section || kind != LIB_INI_PAIR || count == 16u)
            return LIB_STATUS_INVALID_ARGUMENT;
        for (lib_size i = 0; i < count; ++i)
            if (!lib_text_compare(key, keys[i])) return LIB_STATUS_INVALID_ARGUMENT;
        keys[count++] = key;
        if (!lib_text_compare(section, "vm")) {
            if (!lib_text_compare(key, "console_control")) {
                if (lib_text_compare(value, "1") && lib_text_compare(value, "0"))
                    return LIB_STATUS_INVALID_ARGUMENT;
                control = value[0] == '1';
            }
        } else if (lib_text_compare(section, "machine") ||
            nxvm_product_composition_ini_set(&settings, key, value) != LIB_STATUS_OK)
            return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!section) return LIB_STATUS_INVALID_ARGUMENT;
    lib_status status = nxvm_product_composition_ini_apply(&settings, (const char *)name, anchor, out_request);
    if (status == LIB_STATUS_OK) out_request->console_control = control;
    return status;
}

static inline lib_status nxvm_product_test_setup_ini_parse(const lib_u8 *directory, const lib_u8 *name,
    lib_u8 *document, nxvm_product_composition_request *out_request)
{
    lib_u8 anchor[NXVM_PRODUCT_COMPOSITION_REQUEST_PATH_MAX + 1u];
    if (!out_request) return LIB_STATUS_INVALID_ARGUMENT;
    *out_request = (nxvm_product_composition_request){0};
    if (!directory || !name || !document) return LIB_STATUS_INVALID_ARGUMENT;
    /* An oversized base cannot fit any relative medium. Rooted names still
     * resolve independently, even with a separator-free anchor. */
    if (!nxvm_product_composition_ini_join(anchor, sizeof(anchor), directory, (const lib_u8 *)""))
        return nxvm_product_test_setup_document(".", name, document, out_request);
    return nxvm_product_test_setup_document((const char *)anchor, name, document, out_request);
}

static inline lib_status nxvm_product_test_setup_ini_load(const lib_u8 *path, nxvm_product_composition_request *out_request)
{
    char *document;
    const char *anchor = (const char *)path;
    lib_status status;

    if (out_request == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_request = (nxvm_product_composition_request) {0};
    if (path == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_file_read_text((const char *)path, 64u * 1024u, &document);
    if (status == LIB_STATUS_INVALID_ARGUMENT || status == LIB_STATUS_NO_MEMORY) return status;
    if (status != LIB_STATUS_OK) return LIB_STATUS_INTERNAL_ERROR;
    if (!lib_text_find_character(anchor, '/') && !lib_text_find_character(anchor, '\\'))
        anchor = "./";
    status = nxvm_product_test_setup_document(anchor, path, (lib_u8 *)document, out_request);
    lib_release(document);
    return status;
}

#endif
