#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"

#include "x86-nxvm/product/ini_interface.h"
#include "x86-nxvm/product/startup_interface.h"
#include "lib/base/process_interface.h"

static const char *executable_directory = "C:\\apps";

lib_status lib_base_process_executable_directory(char *output, lib_size capacity)
{
    lib_size length = lib_text_length(executable_directory);
    if (length >= capacity) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(output, executable_directory, length + 1u);
    return LIB_STATUS_OK;
}

static lib_bool text_equal(const lib_u8 *left, const char *right)
{
    return lib_text_compare((const char *)left, right) == 0;
}

static lib_bool parse(lib_u8 *text, x86_nxvm_product_request *request)
{
    return x86_nxvm_product_ini_parse((const lib_u8 *)"unit-root",
        (const lib_u8 *)"product.ini", text, request) == LIB_STATUS_OK;
}

lib_i32 main(void)
{
    static lib_u8 valid[] =
        "[machine]\nmemory_kib=640\n[presentation]\n"
        "console_control=1\n[media]\nfloppy0=boot.img|overlay\n"
        "floppy1=C:/owner/second.img|readonly\nfixed_disk0=disk.img|direct\n"
        "fixed_disk1=backup.img|readonly\n";
    static lib_u8 duplicate[] = "[media]\nfloppy0=one.img|overlay\nfloppy0=two.img|overlay\n";
    static lib_u8 sparse[] = "[media]\nfloppy1=two.img|overlay\n";
    static lib_u8 forbidden[] = "[machine]\nprofile=ibm-5170-model-339\n";
    static lib_u8 bad_mode[] = "[media]\nfixed_disk0=disk.img|transient\n";
    static lib_u8 root[] = "[media]\nfloppy0=boot.img|overlay\n";
    x86_nxvm_product_request request;
    x86_nxvm_product_request cleared_request = {0};
    lib_u8 executable_ini_path[1024];
    lib_u8 rejected_path[] = "unchanged";
    lib_size executable_ini_length;

    static lib_u8 literal[] = "[media]\nfixed_disk0=disk#1;2.img|direct\n";
    if (!parse(literal, &request) ||
        !text_equal(request.fixed_disk[0], "unit-root/disk#1;2.img")) return 1;

    static const char *const boolean_values[] = {
        "0", "1", "true", "false", "TRUE", "FALSE", "2", "-1", "01", "", "yes", "on"
    };
    for (lib_size i = 0u; i < sizeof(boolean_values) / sizeof(boolean_values[0]); ++i) {
        lib_u8 text[80];
        lib_c_snprintf((char *)text, sizeof(text), "[presentation]\nconsole_control=%s\n",
            boolean_values[i]);
        lib_memory_set(&request, 0xff, sizeof(request));
        if (i < 2u) {
            if (!parse(text, &request) || request.console_control != (i == 1u)) return 1;
        } else if (parse(text, &request) ||
            lib_memory_compare(&request, &cleared_request, sizeof(request))) return 1;
    }

    lib_memory_set(&request, 0xff, sizeof(request));
    if (x86_nxvm_product_ini_load(LIB_NULL, &request) != LIB_STATUS_INVALID_ARGUMENT ||
        lib_memory_compare(&request, &cleared_request, sizeof(request)) ||
        x86_nxvm_product_ini_load((const lib_u8 *)"product.ini", LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        !parse(valid, &request) || request.memory_bytes != 640u * 1024u ||
        !request.console_control ||
        request.floppy_count != 2u || request.fixed_disk_count != 2u ||
        !text_equal(request.floppy[0u], "unit-root/boot.img") ||
        !text_equal(request.floppy[1u], "C:/owner/second.img") ||
        request.floppy_mode[0u] != LIB_STORAGE_MEDIUM_OVERLAY ||
        request.floppy_mode[1u] != LIB_STORAGE_MEDIUM_READONLY ||
        !text_equal(request.fixed_disk[0u], "unit-root/disk.img") ||
        !text_equal(request.fixed_disk[1u], "unit-root/backup.img") ||
        request.fixed_disk_mode[1u] != LIB_STORAGE_MEDIUM_READONLY ||
        request.fixed_disk_mode[0u] != LIB_STORAGE_MEDIUM_DIRECT) return 1;
    lib_memory_set(&request, 0xff, sizeof(request));
    if (x86_nxvm_product_ini_load((const lib_u8 *)"", &request) != LIB_STATUS_INTERNAL_ERROR ||
        lib_memory_compare(&request, &cleared_request, sizeof(request))) return 1;
    lib_memory_set(&request, 0xff, sizeof(request));
    if (parse(duplicate, &request) ||
        lib_memory_compare(&request, &cleared_request, sizeof(request)) ||
        parse(sparse, &request) || parse(forbidden, &request) || parse(bad_mode, &request))
        return 1;
    if (x86_nxvm_product_ini_parse((const lib_u8 *)"\\", (const lib_u8 *)"\\product.ini", root,
            &request) != LIB_STATUS_OK || !text_equal(request.floppy[0u], "\\boot.img")) return 1;
    if (x86_nxvm_product_ini_executable_path("product.ini", executable_ini_path,
            sizeof(executable_ini_path)) !=
            LIB_STATUS_OK) return 1;
    executable_ini_length = lib_text_length((const char *)executable_ini_path);
    if (executable_ini_length < sizeof("product.ini") ||
        !text_equal(executable_ini_path + executable_ini_length - sizeof("product.ini") + 1u,
            "product.ini")) return 1;
    if (x86_nxvm_product_ini_executable_path("product.ini", rejected_path,
            sizeof("product.ini")) !=
            LIB_STATUS_INVALID_ARGUMENT || !text_equal(rejected_path, "unchanged")) return 1;
    {
        static const char *const directories[] = {"C:\\", "/", "\\\\server\\share\\", "C:\\apps"};
        static const char *const expected[] = {"C:\\product.ini", "/product.ini",
            "\\\\server\\share\\product.ini", "C:\\apps\\product.ini"};
        for (lib_size index = 0u; index < sizeof(directories) / sizeof(directories[0]); ++index) {
            executable_directory = directories[index];
            if (x86_nxvm_product_ini_executable_path("product.ini", executable_ini_path,
                    lib_text_length(expected[index]) + 1u) != LIB_STATUS_OK ||
                !text_equal(executable_ini_path, expected[index])) return 1;
        }
    }
    lib_c_printf("NXVM-INI:OK\n");
    return 0;
}
