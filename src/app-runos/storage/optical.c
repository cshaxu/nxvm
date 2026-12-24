#include "optical_interface.h"
#include "lib/types/win32/file_interface.h"
#include "lib/types/memory_interface.h"
#include <winioctl.h>

#define WINDOW_SECTORS 256u

static void discard_window(runos_optical *drive)
{
    lib_release(drive->window);
    drive->window = LIB_NULL;
    drive->next = drive->end = 0;
}

void runos_optical_close(runos_optical *drive)
{
    if (drive->handle) CloseHandle(drive->handle);
    discard_window(drive);
    drive->handle = LIB_NULL;
    drive->sectors = 0;
}

/* Never accept a drive letter rebound to a volume of another type. */
static HANDLE open_drive(char letter, lib_u32 *id)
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
            &number, sizeof(number), &bytes, LIB_NULL) && number.DeviceType == FILE_DEVICE_CD_ROM) {
        *id = number.DeviceNumber;
        return file;
    }
    CloseHandle(file);
    return LIB_NULL;
}

static void runos_optical_refresh(runos_optical *drive)
{
    if (!drive->letter) return;
    if (!drive->handle) {
        lib_u32 number;
        drive->handle = open_drive(drive->letter, &number);
        if (drive->handle && number != drive->number) runos_optical_close(drive);
    }
    if (!drive->handle) return;
    GET_LENGTH_INFORMATION size;
    DWORD bytes, change = 0;
    /* CHECK_VERIFY2 can succeed with no count on a mounted DVD. */
    if (!DeviceIoControl(drive->handle, IOCTL_STORAGE_CHECK_VERIFY, LIB_NULL, 0,
            &change, sizeof(change), &bytes, LIB_NULL)) {
        runos_optical_close(drive);
        return;
    }
    const lib_bool counted = bytes == sizeof(change);
    if (drive->sectors && counted && drive->counted && change == drive->generation) return;
    discard_window(drive);
    drive->counted = counted;
    if (!DeviceIoControl(drive->handle, IOCTL_DISK_GET_LENGTH_INFO, LIB_NULL, 0,
            &size, sizeof(size), &bytes, LIB_NULL) ||
        size.Length.QuadPart <= 0 || size.Length.QuadPart / X86_CD_SECTOR > LIB_UINT32_MAX) {
        runos_optical_close(drive);
        return;
    }
    drive->sectors = (lib_u32)(size.Length.QuadPart / X86_CD_SECTOR);
    drive->generation = change;
}

static runos_optical_bus transport(HANDLE file)
{
    STORAGE_PROPERTY_QUERY query = {StorageDeviceProperty, PropertyStandardQuery, {0}};
    union {
        STORAGE_DEVICE_DESCRIPTOR descriptor;
        lib_u8 bytes[1024];
    } info;
    DWORD bytes;
    if (!DeviceIoControl(file, IOCTL_STORAGE_QUERY_PROPERTY, &query, sizeof(query),
            &info, sizeof(info), &bytes, LIB_NULL) || bytes < sizeof(info.descriptor))
        return RUNOS_OPTICAL_OTHER;
    switch (info.descriptor.BusType) {
    case BusTypeAta:
    case BusTypeAtapi:
    case BusTypeSata: return RUNOS_OPTICAL_ATA;
    case BusTypeUsb: return RUNOS_OPTICAL_USB;
    case BusTypeScsi:
    case BusTypeVirtual:
    case BusTypeFileBackedVirtual: return RUNOS_OPTICAL_SCSI;
    default: return RUNOS_OPTICAL_OTHER;
    }
}

lib_u32 runos_optical_letters(void)
{
    DWORD letters = GetLogicalDrives() & ~4u;
    char root[] = "A:\\";
    for (DWORD bit = 1; bit <= letters; bit <<= 1, ++root[0]) {
        if ((letters & bit) && GetDriveTypeA(root) != DRIVE_CDROM) letters &= ~bit;
    }
    return letters;
}

lib_bool runos_optical_probe(runos_optical *drive, char letter)
{
    lib_u32 number;
    HANDLE file = open_drive(letter, &number);
    if (!file) return LIB_FALSE;
    *drive = (runos_optical){
        .handle = file, .letter = letter, .number = number, .bus = transport(file)
    };
    runos_optical_refresh(drive);
    return LIB_TRUE;
}

lib_size runos_optical_discover(runos_optical *drives, lib_size capacity, lib_bool usb)
{
    lib_u32 mask = runos_optical_letters();
    lib_size count = 0;
    for (char letter = 'A'; mask && count < capacity; mask >>= 1, ++letter) {
        if (!(mask & 1u)) continue;
        runos_optical item;
        if (!runos_optical_probe(&item, letter)) continue;
        if (usb && item.bus == RUNOS_OPTICAL_USB) {
            runos_optical_close(&item);
            continue;
        }
        lib_size i = 0;
        while (i < count && drives[i].number != item.number) ++i;
        if (i == count) drives[count++] = item;
        else runos_optical_close(&item);
    }
    return count;
}

static lib_bool read_device(runos_optical *drive, lib_u32 lba, lib_u32 count, lib_u8 *bytes)
{
    LARGE_INTEGER offset;
    offset.QuadPart = (LONGLONG)lba * X86_CD_SECTOR;
    DWORD actual, length = count * X86_CD_SECTOR;
    return SetFilePointerEx(drive->handle, offset, LIB_NULL, FILE_BEGIN) &&
        ReadFile(drive->handle, bytes, length, &actual, LIB_NULL) && actual == length;
}

/* Only the next contiguous request may consume verified data. Random
 * reads go straight to the device. A failed lookahead never changes
 * the outcome of a shorter, valid transfer. */
static lib_bool read_blocks(void *context, lib_u32 lba, lib_u32 count, lib_u8 *bytes)
{
    runos_optical *drive = context;
    if (!drive->counted) return read_device(drive, lba, count, bytes);

    const lib_bool sequential = drive->next && lba == drive->next;
    drive->next = lba + count;
    if (sequential && drive->next <= drive->end) {
        lib_memory_copy(bytes, drive->window + (WINDOW_SECTORS - (drive->end - lba)) * X86_CD_SECTOR,
            count * X86_CD_SECTOR);
        return LIB_TRUE;
    }

    drive->end = 0;
    if (sequential && count < WINDOW_SECTORS && drive->sectors - lba >= WINDOW_SECTORS) {
        if (!drive->window) drive->window = lib_allocate(WINDOW_SECTORS * X86_CD_SECTOR);
        if (drive->window && read_device(drive, lba, WINDOW_SECTORS, drive->window)) {
            drive->end = lba + WINDOW_SECTORS;
            lib_memory_copy(bytes, drive->window, count * X86_CD_SECTOR);
            return LIB_TRUE;
        }
    }
    return read_device(drive, lba, count, bytes);
}

static lib_u32 probe(void *context, lib_bool *changed)
{
    runos_optical *drive = context;
    const lib_u32 sectors = drive->sectors, generation = drive->generation;
    runos_optical_refresh(drive);
    *changed = sectors != drive->sectors || generation != drive->generation;
    return drive->sectors;
}

x86_optical runos_optical_source(runos_optical *drive)
{
    return (x86_optical){probe, read_blocks, "RunOS   DVD-ROM         1.00", drive};
}
