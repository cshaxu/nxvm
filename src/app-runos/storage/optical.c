#include "optical_interface.h"
#include "lib/types/win32/file_interface.h"
#include <winioctl.h>

void runos_optical_close(runos_optical *drive)
{
    if (drive->handle) CloseHandle(drive->handle);
    drive->handle = LIB_NULL;
    drive->sectors = 0;
}

/* Never accept a drive letter rebound to a volume of another type. */
static HANDLE open_drive(char letter)
{
    char path[] = "\\\\.\\A:";
    path[4] = letter;
    HANDLE file = lib_win32_create_file_a(path, LIB_WIN32_GENERIC_READ,
        LIB_WIN32_FILE_SHARE_READ | LIB_WIN32_FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        LIB_NULL, LIB_WIN32_OPEN_EXISTING, LIB_WIN32_FILE_ATTRIBUTE_NORMAL, LIB_NULL);
    if (file == LIB_WIN32_INVALID_HANDLE_VALUE) return LIB_NULL;
    STORAGE_DEVICE_NUMBER number;
    DWORD bytes;
    if (DeviceIoControl(file, IOCTL_STORAGE_GET_DEVICE_NUMBER, LIB_NULL, 0,
            &number, sizeof(number), &bytes, LIB_NULL) && number.DeviceType == FILE_DEVICE_CD_ROM)
        return file;
    CloseHandle(file);
    return LIB_NULL;
}

void runos_optical_refresh(runos_optical *drive)
{
    if (!drive->handle) drive->handle = open_drive(drive->letter);
    if (!drive->handle) return;
    GET_LENGTH_INFORMATION size;
    DWORD bytes, change = 0;
    if (!DeviceIoControl(drive->handle, IOCTL_STORAGE_CHECK_VERIFY2, LIB_NULL, 0,
            &change, sizeof(change), &bytes, LIB_NULL) ||
        !DeviceIoControl(drive->handle, IOCTL_DISK_GET_LENGTH_INFO, LIB_NULL, 0,
            &size, sizeof(size), &bytes, LIB_NULL) ||
        size.Length.QuadPart <= 0 || size.Length.QuadPart / RUNOS_CD_SECTOR > LIB_UINT32_MAX) {
        runos_optical_close(drive);
        return;
    }
    drive->sectors = (lib_u32)(size.Length.QuadPart / RUNOS_CD_SECTOR);
    drive->generation = change;
}

lib_size runos_optical_discover(runos_optical *drives, lib_size capacity)
{
    DWORD mask = GetLogicalDrives();
    lib_size count = 0;
    char root[] = "A:\\";
    for (; mask && count < capacity; mask >>= 1, ++root[0]) {
        if (!(mask & 1u) || root[0] == 'C' || GetDriveTypeA(root) != DRIVE_CDROM) continue;
        drives[count] = (runos_optical){.letter = root[0]};
        runos_optical_refresh(&drives[count++]);
    }
    return count;
}

lib_bool runos_optical_read(runos_optical *drive, lib_u32 lba, lib_u32 count, lib_u8 *bytes)
{
    if (lba >= drive->sectors || count > drive->sectors - lba ||
        count > LIB_UINT32_MAX / RUNOS_CD_SECTOR) return LIB_FALSE;
    LARGE_INTEGER offset;
    offset.QuadPart = (LONGLONG)lba * RUNOS_CD_SECTOR;
    DWORD actual, length = count * RUNOS_CD_SECTOR;
    return SetFilePointerEx(drive->handle, offset, LIB_NULL, FILE_BEGIN) &&
        ReadFile(drive->handle, bytes, length, &actual, LIB_NULL) && actual == length;
}
