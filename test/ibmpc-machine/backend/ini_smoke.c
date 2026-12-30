#include "setup/ini_fixture_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-machine/backend/ini_interface.h"
#include "ibmpc-machine/backend/startup_interface.h"
#include "lib/base/process_interface.h"

static const char *ibmpc_machine_test_backend_executable_directory = "C:\\apps";

lib_status lib_base_process_executable_directory(char *output, lib_size capacity)
{
    lib_size length = lib_text_length(ibmpc_machine_test_backend_executable_directory);
    if (length >= capacity) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(output, ibmpc_machine_test_backend_executable_directory, length + 1u);
    return LIB_STATUS_OK;
}

static lib_bool ibmpc_machine_test_backend_text_equal(const lib_u8 *left, const char *right)
{
    return lib_text_compare((const char *)left, right) == 0;
}

static lib_bool ibmpc_machine_test_backend_parse(lib_u8 *text, ibmpc_machine_backend_request *request)
{
    return ibmpc_machine_test_backend_setup_ini_parse((const lib_u8 *)"unit-root",
        (const lib_u8 *)"product.ini", text, request) == LIB_STATUS_OK;
}

static lib_bool ibmpc_machine_test_backend_memory_limit(void)
{
    lib_u8 maximum[] = "[default]\nmemory_kib=18014398509481983\n";
    lib_u8 overflow[] = "[default]\nmemory_kib=18014398509481984\n";
    lib_u8 maximum32[] = "[default]\nmemory_kib=4194303\n";
    lib_u8 overflow32[] = "[default]\nmemory_kib=4194304\n";
    lib_u8 bad_digit[] = "[default]\nmemory_kib=1/\n";
    ibmpc_machine_backend_request request;

    return ibmpc_machine_test_backend_parse(LIB_UPTR_IS_64_BIT ? maximum : maximum32, &request) &&
        request.memory_bytes == (LIB_SIZE_MAX / 1024u) * 1024u &&
        !ibmpc_machine_test_backend_parse(LIB_UPTR_IS_64_BIT ? overflow : overflow32, &request) &&
        !ibmpc_machine_test_backend_parse(bad_digit, &request);
}

lib_i32 main(void)
{
    static lib_u8 valid[] =
        "[common]\n"
        "console_control=1\n[default]\nmemory_kib=640\nfloppy_disk0=boot.img\nfloppy_disk0_mode=overlay\n"
        "floppy_disk1=C:/owner/second.img\nfloppy_disk1_mode=readonly\nfixed_disk0=disk.img\nfixed_disk0_mode=direct\n"
        "fixed_disk1=backup.img\nfixed_disk1_mode=readonly\n";
    static lib_u8 duplicate[] = "[default]\nfloppy_disk0=one.img\nfloppy_disk0_mode=overlay\nfloppy_disk0=two.img\nfloppy_disk0_mode=overlay\n";
    static lib_u8 sparse[] = "[default]\nfloppy_disk1=two.img\nfloppy_disk1_mode=overlay\n";
    static lib_u8 forbidden[] = "[default]\nprofile=ibm-5170-model-339\n";
    static lib_u8 bad_mode[] = "[default]\nfixed_disk0=disk.img\nfixed_disk0_mode=transient\n";
    static lib_u8 root[] = "[default]\nfloppy_disk0=boot.img\nfloppy_disk0_mode=overlay\n";
    ibmpc_machine_backend_request request;
    ibmpc_machine_backend_request cleared_request = {0};
    lib_u8 executable_ini_path[1024];
    lib_u8 rejected_path[] = "unchanged";
    lib_size executable_ini_length;

    lib_u8 reordered[] = "[default]\nfixed_disk0_mode=readonly\nfixed_disk0=a.img\nfloppy_disk0=b.img\n";
    lib_u8 orphan[] = "[default]\nfixed_disk0_mode=direct\n";
    lib_u8 legacy[] = "[default]\nfloppy_disk0=a.img|direct\n";
    if (!ibmpc_machine_test_backend_parse(reordered, &request) ||
        request.fixed_disk_mode[0] != LIB_STORAGE_MEDIUM_READONLY ||
        request.floppy_mode[0] != LIB_STORAGE_MEDIUM_OVERLAY ||
        ibmpc_machine_test_backend_parse(orphan, &request) ||
        ibmpc_machine_test_backend_parse(legacy, &request)) return 1;
    if (!ibmpc_machine_test_backend_memory_limit()) return 1;
    static lib_u8 literal[] = "[default]\nfixed_disk0=disk#1;2.img\nfixed_disk0_mode=direct\n";
    if (!ibmpc_machine_test_backend_parse(literal, &request) ||
        !ibmpc_machine_test_backend_text_equal(request.fixed_disk[0], "unit-root/disk#1;2.img")) return 1;

    lib_u8 paths[] = "[default]\nfloppy_disk0=C:/boot.img\nfloppy_disk0_mode=readonly\nfloppy_disk1=\\\\server\\share\\a.img\nfloppy_disk1_mode=overlay\n";
    if (!ibmpc_machine_test_backend_parse(paths, &request) ||
        !ibmpc_machine_test_backend_text_equal(request.floppy[0], "C:/boot.img") ||
        !ibmpc_machine_test_backend_text_equal(request.floppy[1], "\\\\server\\share\\a.img")) return 1;
    lib_u8 drive_relative[] = "[default]\nfixed_disk0=C:boot.img\n";
    lib_u8 drive[] = "[default]\nfloppy_disk0=d:\n";
    if (ibmpc_machine_test_backend_parse(drive_relative, &request) ||
        ibmpc_machine_test_backend_parse(drive, &request)) return 1;
    lib_u8 empty[] = "[default]\nfixed_disk0=\nfixed_disk0_mode=direct\n";
    if (ibmpc_machine_test_backend_parse(empty, &request) ||
        lib_memory_compare(&request, &cleared_request, sizeof(request))) return 1;

    lib_u8 oversized[IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX + 1u];
    lib_memory_set(oversized, 'a', sizeof(oversized) - 1u);
    oversized[sizeof(oversized) - 1u] = 0;
    lib_u8 absolute[] = "[default]\nfloppy_disk0=/a.img\nfloppy_disk0_mode=direct\n";
    lib_u8 relative[] = "[default]\nfloppy_disk0=a.img\nfloppy_disk0_mode=direct\n";
    if (ibmpc_machine_test_backend_setup_ini_parse(oversized, (const lib_u8 *)"p.ini", absolute,
            &request) != LIB_STATUS_OK ||
        !ibmpc_machine_test_backend_text_equal(request.floppy[0], "/a.img") ||
        ibmpc_machine_test_backend_setup_ini_parse(oversized, (const lib_u8 *)"p.ini", relative,
            &request) != LIB_STATUS_INVALID_ARGUMENT) return 1;

    static const char *const boolean_values[] = {
        "0", "1", "true", "false", "TRUE", "FALSE", "2", "-1", "01", "", "yes", "on"
    };
    for (lib_size i = 0u; i < sizeof(boolean_values) / sizeof(boolean_values[0]); ++i) {
        lib_u8 text[80];
        lib_c_snprintf((char *)text, sizeof(text), "[common]\nconsole_control=%s\n",
            boolean_values[i]);
        lib_memory_set(&request, 0xff, sizeof(request));
        if (i < 2u) {
            if (!ibmpc_machine_test_backend_parse(text, &request) || request.console_control != (i == 1u)) return 1;
        } else if (ibmpc_machine_test_backend_parse(text, &request) ||
            lib_memory_compare(&request, &cleared_request, sizeof(request))) return 1;
    }

    lib_memory_set(&request, 0xff, sizeof(request));
    if (ibmpc_machine_test_backend_setup_ini_load(LIB_NULL, &request) != LIB_STATUS_INVALID_ARGUMENT ||
        lib_memory_compare(&request, &cleared_request, sizeof(request)) ||
        ibmpc_machine_test_backend_setup_ini_load((const lib_u8 *)"product.ini", LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        !ibmpc_machine_test_backend_parse(valid, &request) || request.memory_bytes != 640u * 1024u ||
        !request.console_control ||
        request.floppy_count != 2u || request.fixed_disk_count != 2u ||
        !ibmpc_machine_test_backend_text_equal(request.floppy[0u], "unit-root/boot.img") ||
        !ibmpc_machine_test_backend_text_equal(request.floppy[1u], "C:/owner/second.img") ||
        request.floppy_mode[0u] != LIB_STORAGE_MEDIUM_OVERLAY ||
        request.floppy_mode[1u] != LIB_STORAGE_MEDIUM_READONLY ||
        !ibmpc_machine_test_backend_text_equal(request.fixed_disk[0u], "unit-root/disk.img") ||
        !ibmpc_machine_test_backend_text_equal(request.fixed_disk[1u], "unit-root/backup.img") ||
        request.fixed_disk_mode[1u] != LIB_STORAGE_MEDIUM_READONLY ||
        request.fixed_disk_mode[0u] != LIB_STORAGE_MEDIUM_DIRECT) return 1;
    lib_memory_set(&request, 0xff, sizeof(request));
    if (ibmpc_machine_test_backend_setup_ini_load((const lib_u8 *)"", &request) != LIB_STATUS_INTERNAL_ERROR ||
        lib_memory_compare(&request, &cleared_request, sizeof(request))) return 1;
    lib_memory_set(&request, 0xff, sizeof(request));
    if (ibmpc_machine_test_backend_parse(duplicate, &request) ||
        lib_memory_compare(&request, &cleared_request, sizeof(request)) ||
        ibmpc_machine_test_backend_parse(sparse, &request) || ibmpc_machine_test_backend_parse(forbidden, &request) || ibmpc_machine_test_backend_parse(bad_mode, &request))
        return 1;
    if (ibmpc_machine_test_backend_setup_ini_parse((const lib_u8 *)"\\", (const lib_u8 *)"\\product.ini", root,
            &request) != LIB_STATUS_OK || !ibmpc_machine_test_backend_text_equal(request.floppy[0u], "\\boot.img")) return 1;
    if (ibmpc_machine_backend_ini_executable_path("product.ini", executable_ini_path,
            sizeof(executable_ini_path)) !=
            LIB_STATUS_OK) return 1;
    executable_ini_length = lib_text_length((const char *)executable_ini_path);
    if (executable_ini_length < sizeof("product.ini") ||
        !ibmpc_machine_test_backend_text_equal(executable_ini_path + executable_ini_length - sizeof("product.ini") + 1u,
            "product.ini")) return 1;
    if (ibmpc_machine_backend_ini_executable_path("product.ini", rejected_path,
            sizeof("product.ini")) !=
            LIB_STATUS_INVALID_ARGUMENT || !ibmpc_machine_test_backend_text_equal(rejected_path, "unchanged")) return 1;
    {
        static const char *const directories[] = {"C:\\", "/", "\\\\server\\share\\", "C:\\apps"};
        static const char *const expected[] = {"C:\\product.ini", "/product.ini",
            "\\\\server\\share\\product.ini", "C:\\apps\\product.ini"};
        for (lib_size index = 0u; index < sizeof(directories) / sizeof(directories[0]); ++index) {
            ibmpc_machine_test_backend_executable_directory = directories[index];
            if (ibmpc_machine_backend_ini_executable_path("product.ini", executable_ini_path,
                    lib_text_length(expected[index]) + 1u) != LIB_STATUS_OK ||
                !ibmpc_machine_test_backend_text_equal(executable_ini_path, expected[index])) return 1;
        }
    }
    /* A root already ends in a separator. Fit exactly, then exceed by one. */
    for (lib_size extra = 0; extra <= 1u; ++extra) {
        lib_u8 document[IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX + 40u];
        const char prefix[] = "[default]\nfloppy_disk0=";
        const char suffix[] = "\n";
        const lib_size length = IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX - 2u + extra;
        lib_memory_copy(document, prefix, sizeof(prefix) - 1u);
        lib_memory_set(document + sizeof(prefix) - 1u, 'x', length);
        lib_memory_copy(document + sizeof(prefix) - 1u + length, suffix, sizeof(suffix));
        lib_status status = ibmpc_machine_test_backend_setup_ini_parse((const lib_u8 *)"/",
            (const lib_u8 *)"/product.ini", document, &request);
        if (!extra) {
            if (status != LIB_STATUS_OK || request.floppy[0][0] != '/' ||
                lib_text_length((const char *)request.floppy[0]) != length + 1u) return 1;
        } else if (status != LIB_STATUS_INVALID_ARGUMENT ||
            lib_memory_compare(&request, &cleared_request, sizeof(request))) return 1;
    }
    lib_c_printf("NXVM-INI:OK\n");
    return 0;
}
