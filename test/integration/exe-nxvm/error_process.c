#include "../../../tools/test-launcher/private_console_interface.h"
#include <string.h>

/* Hold an exclusive lock or an idle pipe writer until the host exits.
 * The launcher's job owns the entire probe on timeout or cancellation. */
int main(int argc, char **argv)
{
    PROCESS_INFORMATION child;
    HANDLE lock = INVALID_HANDLE_VALUE, writer = NULL;
    DWORD result;
    if (argc != 3 && argc != 4) return 125;
    if (argc == 4) {
        lock = CreateFileW(L"../nxvm.ini", GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (lock == INVALID_HANDLE_VALUE) return 125;
    }
    if (!strcmp(argv[2], "native")) {
        if (!test_private_console_child(argv[1], NULL, &child)) return 125;
    } else {
        DWORD bytes;
        WCHAR desktop[96], executable[32768], command[] = L"nxvm.exe";
        HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
        if (!strcmp(argv[2], "pipe")) {
            SECURITY_ATTRIBUTES inherit = {sizeof(inherit), NULL, TRUE};
            if (!CreatePipe(&input, &writer, &inherit, 0) ||
                !SetHandleInformation(writer, HANDLE_FLAG_INHERIT, 0) ||
                !SetStdHandle(STD_INPUT_HANDLE, input)) return 125;
        } else if (GetFileType(input) != FILE_TYPE_DISK) return 125;
        if (!GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME,
                desktop, sizeof(desktop), &bytes) ||
            !MultiByteToWideChar(CP_ACP, 0, argv[1], -1, executable, 32768) ||
            !test_private_launch(desktop, executable, command, NULL, 0, FALSE, &child)) return 125;
        CloseHandle(input);
    }
    CloseHandle(child.hThread);
    if (WaitForSingleObject(child.hProcess, 4000) != WAIT_OBJECT_0 ||
        !GetExitCodeProcess(child.hProcess, &result)) return 125;
    CloseHandle(child.hProcess);
    if (writer) CloseHandle(writer);
    if (lock != INVALID_HANDLE_VALUE) CloseHandle(lock);
    return (int)result;
}
