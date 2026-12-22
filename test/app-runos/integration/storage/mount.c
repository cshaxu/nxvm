#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include <windows.h>
#include <winioctl.h>
#include <virtdisk.h>

/* Offline verification of the disposable, single-partition DOS fixture. */
static DWORD query_device(const WCHAR *path, DWORD code, void *buffer, DWORD bytes)
{
    DWORD returned;
    HANDLE device = CreateFileW(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, 0, NULL);
    if (device == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD error = DeviceIoControl(device, code, NULL, 0, buffer, bytes,
        &returned, NULL) ? ERROR_SUCCESS : GetLastError();
    CloseHandle(device);
    return error;
}

static DWORD read_marker(const WCHAR *path)
{
    static const char expected[] = "runos64\r\n";
    char data[sizeof(expected)];
    DWORD count;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD error = ReadFile(file, data, sizeof(data), &count, NULL) ?
        ERROR_SUCCESS : GetLastError();
    CloseHandle(file);
    if (error != ERROR_SUCCESS) return error;
    if (count != sizeof(expected) - 1u ||
        lib_memory_compare(data, expected, count) != 0) return ERROR_INVALID_DATA;
    return ERROR_SUCCESS;
}

static DWORD find_marker(DWORD disk)
{
    static const WCHAR file[] = L"\\RUNOS.TXT";
    WCHAR path[MAX_PATH + ARRAYSIZE(file)];
    HANDLE search = FindFirstVolumeW(path, MAX_PATH);
    if (search == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD error = ERROR_NOT_READY;
    do {
        VOLUME_DISK_EXTENTS extents;
        /* Volume handles require the GUID path without its trailing slash. */
        WCHAR *slash = path + lstrlenW(path) - 1;
        *slash = 0;
        if (query_device(path, IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS,
                &extents, sizeof(extents)) == ERROR_SUCCESS &&
            extents.NumberOfDiskExtents == 1u && extents.Extents[0].DiskNumber == disk) {
            lib_memory_copy(slash, file, sizeof(file));
            error = read_marker(path);
            break;
        }
    } while (FindNextVolumeW(search, path, MAX_PATH));
    FindVolumeClose(search);
    return error;
}

static DWORD verify_disk(HANDLE disk)
{
    WCHAR path[MAX_PATH];
    ULONG bytes = sizeof(path);
    DWORD error = GetVirtualDiskPhysicalPath(disk, &bytes, path);
    if (error != ERROR_SUCCESS) return error;
    STORAGE_DEVICE_NUMBER device;
    error = query_device(path, IOCTL_STORAGE_GET_DEVICE_NUMBER, &device, sizeof(device));
    if (error != ERROR_SUCCESS) return error;

    /* Volume discovery may trail synchronous disk attachment. */
    const ULONGLONG deadline = GetTickCount64() + 10000u;
    do {
        error = find_marker(device.DeviceNumber);
        if (error != ERROR_NOT_READY) break;
        Sleep(100u);
    } while (GetTickCount64() < deadline);
    return error;
}

static DWORD mount_fixed(HANDLE disk)
{
    GET_VIRTUAL_DISK_INFO info = {.Version = GET_VIRTUAL_DISK_INFO_PROVIDER_SUBTYPE};
    ULONG bytes = sizeof(info);
    DWORD error = GetVirtualDiskInformation(disk, &bytes, &info, NULL);
    if (error != ERROR_SUCCESS) return error;
    if (info.ProviderSubtype != 2u) return ERROR_NOT_SUPPORTED;

    ATTACH_VIRTUAL_DISK_PARAMETERS params = {.Version = ATTACH_VIRTUAL_DISK_VERSION_1};
    return AttachVirtualDisk(disk, NULL, ATTACH_VIRTUAL_DISK_FLAG_READ_ONLY |
        ATTACH_VIRTUAL_DISK_FLAG_NO_DRIVE_LETTER, 0u, &params, NULL);
}

static int failure(const char *stage, DWORD code)
{
    lib_c_fprintf(lib_c_stderr, "%s failed (Win32 %lu)\n", stage, code);
    return 1;
}

int wmain(int argc, WCHAR **argv)
{
    if (argc != 2 || !IsCharAlphaW(argv[1][0]) || argv[1][1] != L':' ||
        (argv[1][2] != L'\\' && argv[1][2] != L'/'))
        return failure("Absolute disposable VHD path", ERROR_BAD_PATHNAME);

    VIRTUAL_STORAGE_TYPE type = {
        VIRTUAL_STORAGE_TYPE_DEVICE_VHD, VIRTUAL_STORAGE_TYPE_VENDOR_MICROSOFT
    };
    OPEN_VIRTUAL_DISK_PARAMETERS params = {
        .Version = OPEN_VIRTUAL_DISK_VERSION_1, .Version1.RWDepth = 1u
    };
    HANDLE disk;
    DWORD error = OpenVirtualDisk(&type, argv[1], VIRTUAL_DISK_ACCESS_READ,
        OPEN_VIRTUAL_DISK_FLAG_NONE, &params, &disk);
    if (error != ERROR_SUCCESS) return failure("OpenVirtualDisk", error);
    error = mount_fixed(disk);
    if (error != ERROR_SUCCESS) {
        CloseHandle(disk);
        return failure("Fixed VHD read-only attach", error);
    }

    error = verify_disk(disk);
    DWORD detach = DetachVirtualDisk(disk, DETACH_VIRTUAL_DISK_FLAG_NONE, 0u);
    CloseHandle(disk);
    if (detach != ERROR_SUCCESS) return failure("DetachVirtualDisk", detach);
    if (error != ERROR_SUCCESS) return failure("Volume and marker verification", error);
    lib_c_printf("Offline VHD marker verified and detached\n");
    return 0;
}
