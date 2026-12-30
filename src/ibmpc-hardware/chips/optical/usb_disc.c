#include "ibmpc-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

static const lib_u8 ibmpc_hardware_chips_optical_device_descriptor[] = {
    18,1, 0x10,1, 0,0,0,64, 0,0, 0,0, 0,1, 0,0,0,1
};

static const lib_u8 ibmpc_hardware_chips_optical_configuration[] = {
    9,2,32,0,1,1,0,0x80,50,
    9,4,0,0,2,8,6,0x50,0,
    7,5,0x81,2,64,0,0,
    7,5,2,2,64,0,0
};

void ibmpc_hardware_chips_optical_usb_disc_reset(ibmpc_hardware_chips_optical_usb_disc *device)
{
    device->address = device->next_address = device->configuration = 0;
    device->remaining = 0;
    device->disc = (ibmpc_hardware_chips_optical_disc){0};
    device->sending = LIB_FALSE;
    device->short_packet = LIB_FALSE;
    device->offset = device->command.length = 0;
}

/* Control replies use a separate buffer so endpoint requests cannot
 * overwrite an outstanding bulk read. */
static int ibmpc_hardware_chips_optical_setup(ibmpc_hardware_chips_optical_usb_disc *device, const lib_u8 *request)
{
    lib_u8 *p = device->control;
    lib_u32 size = 0;
    switch ((request[0] << 8) | request[1]) {
    case 0x8006:
        if (request[3] == 1) {
            size = sizeof(ibmpc_hardware_chips_optical_device_descriptor);
            lib_memory_copy(p, ibmpc_hardware_chips_optical_device_descriptor, size);
            lib_memory_copy(p + 8, &device->identity, 4);
        } else if (request[3] == 2) {
            size = sizeof(ibmpc_hardware_chips_optical_configuration);
            lib_memory_copy(p, ibmpc_hardware_chips_optical_configuration, size);
        } else return -1;
        break;
    case 5: device->next_address = request[2] & 127u; break;
    case 9: device->configuration = request[2]; break;
    case 0x8008: p[size++] = device->configuration; break;
    case 0x8000:
    case 0x8100:
    case 0x8200: p[size++] = 0; p[size++] = 0; break;
    case 0x810a:
    case 0xa1fe: p[size++] = 0; break; /* Interface 0, max LUN 0 */
    case 0x21ff: /* Bulk-only reset */
        device->sending = LIB_FALSE;
        device->short_packet = LIB_FALSE;
        device->offset = device->command.length = 0;
        break;
    case 0x0201:
    case 0x010b: break;
    default: return -1;
    }
    lib_u32 limit = request[6] | ((lib_u32)request[7] << 8);
    device->remaining = size < limit ? size : limit;
    return 8;
}

static int ibmpc_hardware_chips_optical_bulk_command(ibmpc_hardware_chips_optical_usb_disc *device, const lib_u8 *cbw, lib_u32 bytes)
{
    if (bytes != 31 || lib_memory_compare(cbw, "USBC", 4) ||
        cbw[13] || !cbw[14] || cbw[14] > sizeof(device->command.cdb)) return -1;
    lib_u32 requested;
    lib_memory_copy(&requested, cbw + 8, 4);
    if (requested && cbw[12] != 0x80) return -1;
    ibmpc_hardware_chips_optical_mmc *command = &device->command;
    lib_memory_set(command->cdb, 0, sizeof(command->cdb));
    lib_memory_copy(command->cdb, cbw + 15, cbw[14]);
    lib_bool ok = ibmpc_hardware_chips_optical_mmc_execute(command, &device->disc, &device->drive);
    if (command->length > requested) command->length = requested;
    lib_u32 residue = requested - command->length;
    lib_memory_copy(device->status, "USBS", 4);
    lib_memory_copy(device->status + 4, cbw + 4, 4);
    lib_memory_copy(device->status + 8, &residue, 4);
    device->status[12] = ok ? 0 : 1;
    device->offset = 0;
    device->sending = LIB_TRUE;
    device->short_packet = residue && !(command->length % 64);
    return 31;
}

static int ibmpc_hardware_chips_optical_bulk_read(ibmpc_hardware_chips_optical_usb_disc *device, lib_u8 *data, lib_u32 bytes)
{
    if (!device->sending) return -1;
    lib_u32 count = device->command.length - device->offset;
    if (count) {
        if (count > bytes) count = bytes;
        lib_memory_copy(data, device->command.data + device->offset, count);
        device->offset += count;
        if (count < bytes) device->short_packet = LIB_FALSE;
        return (int)count;
    }
    if (device->short_packet) {
        device->short_packet = LIB_FALSE;
        return 0;
    }
    if (bytes < sizeof(device->status)) return -1;
    lib_memory_copy(data, device->status, sizeof(device->status));
    device->sending = LIB_FALSE;
    return sizeof(device->status);
}

int ibmpc_hardware_chips_optical_usb_packet(ibmpc_hardware_chips_optical_usb_disc *device, unsigned endpoint,
    unsigned direction, lib_u8 *data, lib_u32 bytes)
{
    if (!endpoint) {
        if (!direction && bytes == 8) return ibmpc_hardware_chips_optical_setup(device, data);
        if (!bytes) {
            device->address = device->next_address;
            return 0;
        }
        if (direction != 2) return -1;
        lib_u32 size = device->remaining;
        if (size > bytes) size = bytes;
        lib_memory_copy(data, device->control, size);
        device->remaining = 0;
        return (int)size;
    }
    if (!device->configuration) return -1;
    if (endpoint == 2 && direction == 1) return ibmpc_hardware_chips_optical_bulk_command(device, data, bytes);
    if (endpoint == 1 && direction == 2) return ibmpc_hardware_chips_optical_bulk_read(device, data, bytes);
    return -1;
}
