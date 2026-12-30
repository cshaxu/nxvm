#include "lib/storage/file_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "test/setup/console_process_interface.h"
#include <windows.h>

static lib_status app_mypc110_test_integration_write_bytes(const char *path, const void *bytes, lib_size count)
{
    lib_storage_file_writer *writer = LIB_NULL;
    lib_status status = lib_storage_file_writer_open(path,
        LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer);
    if (status == LIB_STATUS_OK) status = lib_storage_file_writer_write(writer, bytes, count);
    if (writer != LIB_NULL) {
        lib_status close_status = lib_storage_file_writer_close(&writer);
        if (status == LIB_STATUS_OK) status = close_status;
    }
    return status;
}

int main(int argc, char **argv)
{
    static const char ini[] = "[vm]\nbackend=board.dll\nconsole_control=1\n[machine]\n";
    static const char *const commands[] = {"reset\r", "exit\r"};
    static const char *const markers[] = {"Machine reset and paused.", ""};
    static const char *const lifecycle_commands[] = {
        "start\r", "pause\r", "resume\r", "reset\r", "resume\r", "stop\r", "exit\r"};
    static const char *const lifecycle_markers[] = {
        "Machine started.", "Machine paused.", "Machine resumed.",
        "Machine reset and paused.", "Machine resumed.", "Machine stopped.", ""};
    static const char *const set_rtc_commands[] = {
        "reset\r", "debug\r", "o 70 09\r", "o 71 26\r", "q\r", "exit\r"};
    static const char *const set_rtc_markers[] = {
        "Machine reset and paused.", "-", "-", "-", "> ", ""};
    static const char *const read_rtc_commands[] = {
        "reset\r", "debug\r", "o 70 09\r", "i 71\r", "q\r", "exit\r"};
    static const char *const read_rtc_markers[] = {
        "Machine reset and paused.", "-", "-", "00000026", "> ", ""};
    char directory[MAX_PATH] = {0}, executable[MAX_PATH] = {0}, backend[MAX_PATH] = {0};
    char ini_path[MAX_PATH] = {0}, cmos_path[MAX_PATH] = {0}, state[MAX_PATH] = {0};
    void *bytes = LIB_NULL;
    lib_size count = 0u;
    int result = 1;

    const lib_bool host = argc == 5 && lib_text_compare(argv[4], "host") == 0;
    const char *prefix = host ? "mypc110-host" : "mypc110";
    const char *other_prefix = host ? "mypc110" : "mypc110-host";
    char protected_path[MAX_PATH] = {0}, retired_path[MAX_PATH] = {0};
    const lib_u8 sentinel[] = {0x38, 0x17, 0x93};
    if (argc != 4 && !host) return 2;
    if (!GetTempFileNameA(argv[3], "pcm", 0u, directory) ||
        !DeleteFileA(directory) || !CreateDirectoryA(directory, LIB_NULL)) return 1;
    if (lib_c_snprintf(executable, sizeof(executable), "%s/nxvm%u.exe", directory,
            (lib_u32)(sizeof(void *) * 8u)) >=
            (lib_i32)sizeof(executable) ||
        lib_c_snprintf(backend, sizeof(backend), "%s/board.dll", directory) >=
            (lib_i32)sizeof(backend) ||
        lib_c_snprintf(ini_path, sizeof(ini_path), "%s/nxvm.ini", directory) >=
            (lib_i32)sizeof(ini_path) ||
        lib_c_snprintf(state, sizeof(state), "%s/mypc110", directory) >= (lib_i32)sizeof(state) ||
        !CreateDirectoryA(state, LIB_NULL) ||
        lib_c_snprintf(cmos_path, sizeof(cmos_path), "%s/%s-dstn.cmos", state, prefix) >=
            (lib_i32)sizeof(cmos_path) ||
        lib_c_snprintf(protected_path, sizeof(protected_path), "%s/%s-dstn.cmos",
            state, other_prefix) >= (lib_i32)sizeof(protected_path) ||
        lib_c_snprintf(retired_path, sizeof(retired_path), "%s/%s-tft.cmos",
            state, prefix) >= (lib_i32)sizeof(retired_path) ||
        app_mypc110_test_integration_write_bytes(retired_path, sentinel, sizeof(sentinel)) != LIB_STATUS_OK ||
        app_mypc110_test_integration_write_bytes(protected_path, sentinel, sizeof(sentinel)) != LIB_STATUS_OK ||
        !CopyFileA(argv[1], executable, TRUE) || !CopyFileA(argv[2], backend, TRUE) ||
        app_mypc110_test_integration_write_bytes(ini_path, ini, sizeof(ini) - 1u) != LIB_STATUS_OK) goto done;
    if (!test_console_process_run(executable, directory, commands, markers, 2u) ||
        lib_storage_file_read_owned(cmos_path, 128u, &bytes, &count) != LIB_STATUS_OK ||
        count != 128u) goto done;
    /* Legacy files have only configuration RAM; their clock bytes are zero. */
    lib_memory_set(bytes, 0, 0x0eu);
    ((lib_u8 *)bytes)[0x3bu] = 0x5au;
    if (app_mypc110_test_integration_write_bytes(cmos_path, bytes, count) != LIB_STATUS_OK) goto done;
    lib_release(bytes);
    bytes = LIB_NULL;
    if (!test_console_process_run(executable, directory, commands, markers, 2u) ||
        lib_storage_file_read_owned(cmos_path, 128u, &bytes, &count) != LIB_STATUS_OK ||
        count != 128u || ((lib_u8 *)bytes)[0x09u] != 0u ||
        ((lib_u8 *)bytes)[0x0du] != 0x80u || ((lib_u8 *)bytes)[0x3bu] != 0x5au)
        goto done;
    /* Restore a valid RTC image through the real product configuration path. */
    ((lib_u8 *)bytes)[0x09u] = 0x24u;
    ((lib_u8 *)bytes)[0x0bu] = 0x02u;
    ((lib_u8 *)bytes)[0x0du] = 0x80u;
    ((lib_u8 *)bytes)[0x3bu] = 0x5au;
    if (app_mypc110_test_integration_write_bytes(cmos_path, bytes, count) != LIB_STATUS_OK) goto done;
    lib_release(bytes);
    bytes = LIB_NULL;
    if (!test_console_process_run(executable, directory, commands, markers, 2u) ||
        lib_storage_file_read_owned(cmos_path, 128u, &bytes, &count) != LIB_STATUS_OK ||
        count != 128u || ((lib_u8 *)bytes)[0x0du] != 0x80u ||
        ((lib_u8 *)bytes)[0x09u] != 0x24u ||
        ((lib_u8 *)bytes)[0x3bu] != 0x5au) goto done;
    if (!test_console_process_run(executable, directory, lifecycle_commands,
            lifecycle_markers, sizeof(lifecycle_commands) / sizeof(lifecycle_commands[0])))
        goto done;
    if (!test_console_process_run(executable, directory, set_rtc_commands,
            set_rtc_markers, sizeof(set_rtc_commands) / sizeof(set_rtc_commands[0])) ||
        !test_console_process_run(executable, directory, read_rtc_commands,
            read_rtc_markers, sizeof(read_rtc_commands) / sizeof(read_rtc_commands[0])))
        goto done;
    lib_release(bytes);
    bytes = LIB_NULL;
    if (lib_storage_file_read_owned(cmos_path, 128u, &bytes, &count) != LIB_STATUS_OK ||
        count != 128u || ((lib_u8 *)bytes)[0x3bu] != 0x5au) goto done;
    lib_release(bytes);
    bytes = LIB_NULL;
    if (lib_storage_file_read_owned(retired_path, sizeof(sentinel), &bytes, &count) !=
            LIB_STATUS_OK || count != sizeof(sentinel) ||
        lib_memory_compare(bytes, sentinel, count) != 0) goto done;
    lib_release(bytes);
    bytes = LIB_NULL;
    if (lib_storage_file_read_owned(protected_path, sizeof(sentinel), &bytes, &count) !=
            LIB_STATUS_OK || count != sizeof(sentinel) ||
        ((lib_u8 *)bytes)[0] != sentinel[0] || ((lib_u8 *)bytes)[1] != sentinel[1] ||
        ((lib_u8 *)bytes)[2] != sentinel[2]) goto done;
    result = 0;
done:
    if (protected_path[0] != '\0') (void)DeleteFileA(protected_path);
    lib_release(bytes);
    if (cmos_path[0] != '\0') (void)DeleteFileA(cmos_path);
    if (retired_path[0] != '\0') (void)DeleteFileA(retired_path);
    if (ini_path[0] != '\0') (void)DeleteFileA(ini_path);
    if (backend[0] != '\0') (void)DeleteFileA(backend);
    if (executable[0] != '\0') (void)DeleteFileA(executable);
    if (state[0] != '\0') (void)RemoveDirectoryA(state);
    (void)RemoveDirectoryA(directory);
    if (result == 0) lib_c_printf("PC110:CMOS-PRODUCT:OK\n");
    return result;
}
