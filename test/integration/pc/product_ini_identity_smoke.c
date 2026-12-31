#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "test/ibmpc-machine/backend/setup/ini_fixture_interface.h"
#include "lib/types/win32/scalar_interface.h"

#include "test/setup/console_process_interface.h"

static lib_bool ibmpc_machine_test_backend_integration_write_ini(const char *path, const char *text)
{
    lib_c_file *file = lib_c_fopen(path, "wb");
    lib_size length = lib_text_length(text);
    lib_bool written;

    if (file == LIB_NULL) return LIB_FALSE;
    written = lib_c_fwrite(text, 1u, length, file) == length;
    return lib_c_fclose(file) == 0 && written;
}

static lib_bool ibmpc_machine_test_backend_integration_rejects_missing_ini(const char *executable, const char *directory)
{
    STARTUPINFOA startup = {.cb = sizeof(startup)};
    PROCESS_INFORMATION process = {0};
    lib_win32_dword code = STILL_ACTIVE;
    lib_bool result;

    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    if (!CreateProcessA(executable, LIB_NULL, LIB_NULL, LIB_NULL, FALSE,
            CREATE_NEW_CONSOLE, LIB_NULL, directory, &startup, &process))
        return LIB_FALSE;
    result = WaitForSingleObject(process.hProcess, 5000u) == WAIT_OBJECT_0 &&
        GetExitCodeProcess(process.hProcess, &code) && code == 2u;
    if (!result) {
        (void)TerminateProcess(process.hProcess, 1u);
        (void)WaitForSingleObject(process.hProcess, 5000u);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return result;
}

int main(int argc, char **argv)
{
    static const char *const names[] = {"nxvm.ini", "my5160.ini", "my5170.ini"};
    static const char valid[] =
        "[common]\nbackend=extension.dll\nconsole_control=1\n[nes]\nrom=unused.nes\n[default]\n"
        "[runos]\nfixed_disk0=ignored.vhd\n";
    static const char *const commands[] = {
        "info\r", "speed\r", "speed turbo\r", "speed standard\r", "help\r", "exit\r"};
    static const char *const markers[] = {
        "Device Info", "Speed:", "Speed: turbo", "Speed: standard",
        "Control your virtual machine:", ""};
    char directory[MAX_PATH] = {0}, executable[MAX_PATH] = {0};
    char cwd[MAX_PATH] = {0}, cwd_ini[MAX_PATH] = {0};
    char media[MAX_PATH] = {0}, backend[MAX_PATH] = {0};
    char paths[sizeof(names) / sizeof(names[0])][MAX_PATH] = {{0}};
    ibmpc_machine_backend_request request;
    lib_i32 result = 1;

    if (argc != 4) return 2;
    /* Keep the host name bound by the import library. Rename the DLL to
     * prove selection follows only the adjacent configuration. */
    if (!GetTempFileNameA(argv[3], "ini", 0u, directory)) return 1;
    if (!DeleteFileA(directory) || !CreateDirectoryA(directory, LIB_NULL)) return 1;
    if (lib_c_snprintf(executable, sizeof(executable), "%s/nxvm%u.exe", directory,
            (lib_u32)(sizeof(void *) * 8u)) >=
            (lib_i32)sizeof(executable) ||
        lib_c_snprintf(backend, sizeof(backend), "%s/extension.dll", directory) >=
            (lib_i32)sizeof(backend) ||
        lib_c_snprintf(cwd, sizeof(cwd), "%s/cwd", directory) >= (lib_i32)sizeof(cwd) ||
        lib_c_snprintf(cwd_ini, sizeof(cwd_ini), "%s/%s", cwd, names[0]) >=
            (lib_i32)sizeof(cwd_ini) ||
        lib_c_snprintf(media, sizeof(media), "%s/probe.img", directory) >=
            (lib_i32)sizeof(media)) goto done;
    if (!CopyFileA(argv[1], executable, TRUE) || !CopyFileA(argv[2], backend, TRUE) ||
        !CreateDirectoryA(cwd, LIB_NULL))
        goto done;
    for (lib_size i = 0u; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (lib_c_snprintf(paths[i], sizeof(paths[i]), "%s/%s", directory, names[i]) >=
                (lib_i32)sizeof(paths[i]) ||
            (i != 0u && !ibmpc_machine_test_backend_integration_write_ini(paths[i], "[invalid]\nkey=value\n")))
            goto done;
    }
    /* The file loader must resolve media against this INI, independently of CWD.
     * Parsing needs no disk image; the real process checks below are media-free. */
    if (!ibmpc_machine_test_backend_integration_write_ini(paths[0],
            "[common]\nbackend=extension.dll\n[default]\nfloppy_disk0=probe.img\nfloppy_disk0_mode=readonly\n") ||
        ibmpc_machine_test_backend_setup_ini_load((const lib_u8 *)paths[0], &request) != LIB_STATUS_OK ||
        lib_text_compare((const char *)request.floppy[0], media) != 0) goto done;
    if (!ibmpc_machine_test_backend_integration_write_ini(paths[0], valid)) goto done;
    /* A correct adjacent INI wins despite wrong product files and invalid CWD INI. */
    if (!ibmpc_machine_test_backend_integration_write_ini(cwd_ini, "[invalid]\nkey=value\n") ||
        !test_console_process_run(executable, cwd, commands, markers,
            sizeof(commands) / sizeof(commands[0]))) goto done;
    if (!DeleteFileA(paths[0]) || !ibmpc_machine_test_backend_integration_write_ini(cwd_ini, valid)) goto done;
    for (lib_size i = 1u; i < sizeof(names) / sizeof(names[0]); ++i)
        if (!ibmpc_machine_test_backend_integration_write_ini(paths[i], valid)) goto done;
    /* A sibling product's INI or the correct name in CWD must not replace
     * a missing executable-adjacent file. */
    if (!ibmpc_machine_test_backend_integration_rejects_missing_ini(executable, cwd)) goto done;
    result = 0;
done:
    for (lib_size i = 0u; i < sizeof(names) / sizeof(names[0]); ++i)
        if (paths[i][0] != '\0') (void)DeleteFileA(paths[i]);
    if (cwd_ini[0] != '\0') (void)DeleteFileA(cwd_ini);
    if (cwd[0] != '\0') (void)RemoveDirectoryA(cwd);
    if (backend[0] != '\0') (void)DeleteFileA(backend);
    if (executable[0] != '\0') (void)DeleteFileA(executable);
    (void)RemoveDirectoryA(directory);
    if (result == 0) lib_c_printf("PC:PRODUCT-INI-IDENTITY:OK\n");
    return result;
}
