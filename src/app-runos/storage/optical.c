#include "optical_interface.h"
#include "lib/types/win32/file_interface.h"
#include "lib/types/memory_interface.h"
#include <winioctl.h>

#define WINDOW_SECTORS 512u

typedef struct optical_request {
    OVERLAPPED io;
    lib_bool pending;
} optical_request;

struct runos_optical_window {
    lib_u8 data[WINDOW_SECTORS * NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR];
    HANDLE reader;
    optical_request read, probe;
    DWORD change;
};

/* A verify can overlap the last read. Each operation owns its event so
 * completion of one cannot release a wait on the other. */
static lib_bool finish_io(HANDLE reader, optical_request *request, lib_bool cancel, DWORD *bytes)
{
    if (cancel) CancelIoEx(reader, &request->io);
    request->pending = LIB_FALSE;
    return GetOverlappedResult(reader, &request->io, bytes, TRUE);
}

void runos_optical_begin_probe(runos_optical *drive)
{
    struct runos_optical_window *window = drive->window;
    if (!window || !window->probe.io.hEvent || window->probe.pending) return;
    DWORD bytes;
    window->probe.io = (OVERLAPPED){.hEvent = window->probe.io.hEvent};
    window->probe.pending = DeviceIoControl(window->reader, IOCTL_STORAGE_CHECK_VERIFY,
        LIB_NULL, 0, &window->change, sizeof(window->change), &bytes, &window->probe.io) ||
        GetLastError() == ERROR_IO_PENDING;
}

void runos_optical_end_probe(runos_optical *drive)
{
    struct runos_optical_window *window = drive->window;
    DWORD bytes;
    if (window && window->probe.pending)
        finish_io(window->reader, &window->probe, LIB_TRUE, &bytes);
}

static lib_bool verify_medium(runos_optical *drive, DWORD *change, DWORD *bytes)
{
    struct runos_optical_window *window = drive->window;
    if (window && window->probe.pending) {
        if (!finish_io(window->reader, &window->probe, LIB_FALSE, bytes)) return LIB_FALSE;
        *change = window->change;
        return LIB_TRUE;
    }
    return DeviceIoControl(drive->handle, IOCTL_STORAGE_CHECK_VERIFY, LIB_NULL, 0,
        change, sizeof(*change), bytes, LIB_NULL);
}

static void discard_window(runos_optical *drive)
{
    struct runos_optical_window *window = drive->window;
    if (window && window->reader != LIB_WIN32_INVALID_HANDLE_VALUE) {
        DWORD bytes;
        runos_optical_end_probe(drive);
        if (window->read.pending) finish_io(window->reader, &window->read, LIB_TRUE, &bytes);
        if (window->probe.io.hEvent) CloseHandle(window->probe.io.hEvent);
        if (window->read.io.hEvent) CloseHandle(window->read.io.hEvent);
        CloseHandle(window->reader);
    }
    lib_release(window);
    drive->window = LIB_NULL;
    drive->next = drive->end = 0;
}

static void prefetch(struct runos_optical_window *window, lib_u32 lba)
{
    const lib_u64 offset = (lib_u64)lba * NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR;
    window->read.io = (OVERLAPPED){.Offset = (DWORD)offset,
        .OffsetHigh = (DWORD)(offset >> 32), .hEvent = window->read.io.hEvent};
    DWORD actual;
    window->read.pending = ReadFile(window->reader, window->data, sizeof(window->data),
        &actual, &window->read.io) || GetLastError() == ERROR_IO_PENDING;
}

void runos_optical_close(runos_optical *drive)
{
    discard_window(drive);
    if (drive->handle) CloseHandle(drive->handle);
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
    if (!verify_medium(drive, &change, &bytes)) {
        runos_optical_close(drive);
        return;
    }
    const lib_bool counted = bytes == sizeof(change);
    if (drive->sectors && counted && drive->counted && change == drive->generation) return;
    discard_window(drive);
    drive->counted = counted;
    if (!DeviceIoControl(drive->handle, IOCTL_DISK_GET_LENGTH_INFO, LIB_NULL, 0,
            &size, sizeof(size), &bytes, LIB_NULL) ||
        size.Length.QuadPart <= 0 || size.Length.QuadPart / NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR > LIB_UINT32_MAX) {
        runos_optical_close(drive);
        return;
    }
    drive->sectors = (lib_u32)(size.Length.QuadPart / NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR);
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

static lib_bool read_device(HANDLE handle, lib_u32 lba, lib_u32 count, lib_u8 *bytes)
{
    LARGE_INTEGER offset;
    offset.QuadPart = (LONGLONG)lba * NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR;
    DWORD actual, length = count * NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR;
    return SetFilePointerEx(handle, offset, LIB_NULL, FILE_BEGIN) &&
        ReadFile(handle, bytes, length, &actual, LIB_NULL) && actual == length;
}

static void fill_window(runos_optical *drive, lib_u32 lba, lib_u32 count)
{
    struct runos_optical_window *window = drive->window;
    if (!window) {
        window = lib_allocate(sizeof(*window));
        if (!window) return;
        window->reader = ReOpenFile(drive->handle, LIB_WIN32_GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_FLAG_OVERLAPPED);
        window->read = window->probe = (optical_request){0};
        if (window->reader != LIB_WIN32_INVALID_HANDLE_VALUE) {
            window->read.io.hEvent = CreateEventW(LIB_NULL, TRUE, FALSE, LIB_NULL);
            if (window->read.io.hEvent)
                window->probe.io.hEvent = CreateEventW(LIB_NULL, TRUE, FALSE, LIB_NULL);
        }
        drive->window = window;
    }
    /* Account for one equal demand read at the start of a stream.
     * Keep the unread suffix at its normal offset in the window. */
    const lib_u32 lead = count <= WINDOW_SECTORS / 2 ? count : 0;
    if (read_device(drive->handle, lba, WINDOW_SECTORS - lead,
            window->data + lead * NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR))
        drive->end = lba + WINDOW_SECTORS - lead;
}

static lib_bool read_blocks(void *context, lib_u32 lba, lib_u32 count, lib_u8 *bytes)
{
    runos_optical *drive = context;
    if (!drive->counted) return read_device(drive->handle, lba, count, bytes);

    const lib_bool sequential = drive->next && lba == drive->next;
    struct runos_optical_window *window = drive->window;
    drive->next = lba + count;
    if (window && window->read.pending) {
        DWORD actual;
        if (!finish_io(window->reader, &window->read, !sequential, &actual) || !sequential || actual != sizeof(window->data))
            return read_device(drive->handle, lba, count, bytes);
        drive->end = lba + WINDOW_SECTORS;
    }
    if (!sequential || drive->next > drive->end) {
        drive->end = 0;
        if (sequential && count < WINDOW_SECTORS && drive->sectors - lba >= WINDOW_SECTORS)
            fill_window(drive, lba, count);
        if (!drive->end) return read_device(drive->handle, lba, count, bytes);
        window = drive->window;
    }

    const lib_u32 offset = WINDOW_SECTORS - (drive->end - lba);
    lib_memory_copy(bytes, window->data + offset * NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR, count * NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR);
    /* Submit only after consuming the last byte of this window. */
    if (window->reader != LIB_WIN32_INVALID_HANDLE_VALUE && drive->end == drive->next &&
        drive->sectors - drive->next >= WINDOW_SECTORS) {
        drive->end = 0;
        prefetch(window, drive->next);
    }
    return LIB_TRUE;
}

static lib_u32 probe(void *context, lib_bool *changed)
{
    runos_optical *drive = context;
    const lib_u32 sectors = drive->sectors, generation = drive->generation;
    runos_optical_refresh(drive);
    *changed = sectors != drive->sectors || generation != drive->generation;
    return drive->sectors;
}

nxvm_hardware_chips_optical_device runos_optical_source(runos_optical *drive)
{
    return (nxvm_hardware_chips_optical_device){probe, read_blocks, "RunOS   DVD-ROM         1.00", drive};
}
