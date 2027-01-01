#include "private_console_interface.h"

int main(int argc, char **argv)
{
    if (!test_private_console(argc, argv)) return 1;
    HANDLE output = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    WCHAR text[2];
    DWORD count;
    COORD origin = {0};
    BOOL ok = WriteConsoleOutputCharacterW(output, L"OK", 2, origin, &count) && count == 2 &&
        ReadConsoleOutputCharacterW(output, text, 2, origin, &count) && count == 2 &&
        text[0] == L'O' && text[1] == L'K';
    CloseHandle(output);
    if (!ok) return 2;
    HWND window = CreateWindowW(L"STATIC", L"private", WS_OVERLAPPEDWINDOW,
        0, 0, 100, 100, NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!window) return 3;
    ShowWindow(window, SW_SHOW);
    ok = IsWindowVisible(window);
    DestroyWindow(window);
    return ok ? 0 : 4;
}
