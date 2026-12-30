#include "nxvm_backend_interface.h"
#include "nxvm_storage_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/text_interface.h"

#if defined(EXE_NXVM_TEST_NO_QUERY)
__declspec(dllexport) void exe_nxvm_test_integration_other(void)
{
}
#else
static lib_i32 exe_nxvm_test_integration_launch(const nxvm_backend_request *request)
{
    const nxvm_backend_pair *pairs = request->pairs;
    if (request->argc != 2 || lib_text_compare(request->argv[1], "fixture action") ||
        request->console_control != 0 || request->display != 1 ||
        request->initial_full_screen != 1 || request->count != 2u ||
        lib_text_compare(pairs[0].section, "extension") || pairs[0].key ||
        lib_text_compare(pairs[1].section, "extension") ||
        lib_text_compare(pairs[1].key, "display") ||
        lib_text_compare(pairs[1].value, "fixture")) return 1;
    const nxvm_backend_product *product = request->product;
    if (!product || lib_text_compare(product->machine, "fixture") ||
        !product->build_timestamp[0] || !product->banner[0]) return 1;
#if !defined(EXE_NXVM_TEST_BAD_ABI) && !defined(EXE_NXVM_TEST_OLD_LAYOUT)
    void *bytes = LIB_NULL;
    lib_size count = 0;
    if (lib_storage_file_read_owned(request->ini_path, 65536u, &bytes, &count) != LIB_STATUS_OK)
        return 1;
    exe_nxvm_storage_release(bytes);
    if (!count) return 1;
#endif
    product->show_banner(product, LIB_FALSE);
    return 37;
}

#if defined(EXE_NXVM_TEST_BAD_ABI) || defined(EXE_NXVM_TEST_OLD_LAYOUT)
__declspec(dllexport) const nxvm_backend_descriptor *nxvm_backend_query(void)
{
    static const nxvm_backend_descriptor descriptor = {
#if defined(EXE_NXVM_TEST_OLD_LAYOUT)
        8u + 3u * sizeof(void *), NXVM_BACKEND_ABI,
#else
        sizeof(nxvm_backend_descriptor), NXVM_BACKEND_ABI "0",
#endif
        "fixture", __DATE__ " " __TIME__, exe_nxvm_test_integration_launch
    };
    return &descriptor;
}
#else
NXVM_BACKEND_DEFINE("fixture", exe_nxvm_test_integration_launch)
#endif
#endif
