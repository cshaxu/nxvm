#include "nxvm_backend_interface.h"
#include "lib/types/text_interface.h"

#if defined(APP_HOST_TEST_NO_QUERY)
__declspec(dllexport) void app_host_test_integration_other(void)
{
}
#else
static lib_i32 app_host_test_integration_launch(const nxvm_backend_request *request)
{
    const nxvm_backend_pair *pairs = request->pairs;
    if (request->argc != 2 || lib_text_compare(request->argv[1], "fixture action") ||
        request->console_control != 0 || request->display != 1 ||
        request->initial_full_screen != 1 || request->count != 2u ||
        lib_text_compare(pairs[0].section, "extension") || pairs[0].key ||
        lib_text_compare(pairs[1].section, "extension") ||
        lib_text_compare(pairs[1].key, "display") ||
        lib_text_compare(pairs[1].value, "fixture")) return 1;
    return 37;
}

#if defined(APP_HOST_TEST_BAD_ABI)
__declspec(dllexport) const nxvm_backend_descriptor *nxvm_backend_query(void)
{
    static const nxvm_backend_descriptor descriptor = {
        sizeof(nxvm_backend_descriptor), NXVM_BACKEND_ABI + 1u,
        "fixture", app_host_test_integration_launch
    };
    return &descriptor;
}
#else
NXVM_BACKEND_DEFINE("fixture", app_host_test_integration_launch)
#endif
#endif
