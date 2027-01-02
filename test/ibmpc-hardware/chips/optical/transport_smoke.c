#include "lib/types/test_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/optical/optical.h"

typedef struct ibmpc_hardware_test_chips_optical_medium {
    lib_u32 sectors;
    lib_bool changed;
    lib_bool error;
} ibmpc_hardware_test_chips_optical_medium;

static lib_u32 ibmpc_hardware_test_chips_optical_probe(void *context, lib_bool *changed)
{
    ibmpc_hardware_test_chips_optical_medium *m = context;
    *changed = m->changed;
    m->changed = LIB_FALSE;
    return m->sectors;
}

static lib_bool ibmpc_hardware_test_chips_optical_read_blocks(void *context, lib_u32 lba, lib_u32 count, lib_u8 *data)
{
    ibmpc_hardware_test_chips_optical_medium *m = context;
    lib_test_assert(lba == 1 && count == 2);
    if (m->error) return LIB_FALSE;
    lib_memory_set(data, 0x53, count * IBMPC_HARDWARE_CHIPS_OPTICAL_CD_SECTOR);
    return LIB_TRUE;
}

static ibmpc_hardware_test_chips_optical_medium ibmpc_hardware_test_chips_optical_disc;
static const ibmpc_hardware_chips_optical_device ibmpc_hardware_test_chips_optical_source = {ibmpc_hardware_test_chips_optical_probe, ibmpc_hardware_test_chips_optical_read_blocks, "Test    Optical         1.00", &ibmpc_hardware_test_chips_optical_disc};

static void ibmpc_hardware_test_chips_optical_check_media(void)
{
    static ibmpc_hardware_chips_optical_mmc cmd;
    ibmpc_hardware_chips_optical_disc unit = {0};
    cmd.cdb[0] = 0xa0;
    cmd.cdb[9] = 16;
    lib_test_assert(ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source));
    lib_test_assert(cmd.length == 16 && cmd.data[3] == 8 && !cmd.data[8]);
    cmd.cdb[2] = 1;
    lib_test_assert(ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source) && cmd.length == 8);
    lib_memory_set(cmd.cdb, 0, sizeof(cmd.cdb));
    ibmpc_hardware_test_chips_optical_disc.sectors = 3;
    lib_test_assert(ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source));
    ibmpc_hardware_test_chips_optical_disc.changed = LIB_TRUE;
    lib_test_assert(!ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source));
    lib_test_assert(unit.key == 6 && unit.asc == 0x28);
    cmd.cdb[0] = 0x28;
    cmd.cdb[5] = 1;
    cmd.cdb[8] = 2;
    lib_test_assert(ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source));
    lib_test_assert(cmd.length == 4096 && cmd.data[4095] == 0x53);
    cmd.cdb[0] = 0xa8;
    cmd.cdb[8] = 0;
    cmd.cdb[9] = 2;
    lib_test_assert(ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source) && cmd.length == 4096);
    ibmpc_hardware_test_chips_optical_disc.error = LIB_TRUE;
    lib_test_assert(!ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source) && !cmd.length);
    lib_test_assert(unit.key == 3 && unit.asc == 0x11);
    cmd.cdb[0] = 0x1e;
    cmd.cdb[4] = 1;
    lib_test_assert(ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source));
    cmd.cdb[0] = 0x1b;
    cmd.cdb[4] = 2;
    lib_test_assert(!ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source) && unit.asc == 0x53);
    cmd.cdb[0] = 0x1e;
    lib_test_assert(ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source));
    cmd.cdb[0] = 0x1b;
    lib_test_assert(ibmpc_hardware_chips_optical_mmc_execute(&cmd, &unit, &ibmpc_hardware_test_chips_optical_source) && unit.unloaded);
}

static void ibmpc_hardware_test_chips_optical_check_usb_disc(void)
{
    static ibmpc_hardware_chips_optical_usb_disc device;
    device.drive = ibmpc_hardware_test_chips_optical_source;
    device.identity = 0x12345678;
    lib_u8 bytes[64] = {0x80,6,0,1,0,0,18,0};
    ibmpc_hardware_chips_optical_usb_disc_reset(&device);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 0, 0, bytes, 8) == 8);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 0, 2, bytes, 64) == 18);
    lib_test_assert(bytes[1] == 1 && bytes[7] == 64 && bytes[8] == 0x78 && bytes[11] == 0x12);
    lib_u8 config[8] = {0,9,1};
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 0, 0, config, 8) == 8);

    /* Bulk INQUIRY, short data and status with the original tag. */
    lib_u8 cbw[31] = {'U','S','B','C',9,0,0,0,64,0,0,0,0x80,0,6,0x12,0,0,0,36};
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 1, 2, bytes, 64) == 36);
    lib_test_assert(bytes[0] == 5 && bytes[1] == 0x80);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 1, 2, bytes, 13) == 13);
    lib_test_assert(!lib_memory_compare(bytes, "USBS", 4) &&
        bytes[4] == 9 && bytes[8] == 28 && !bytes[12]);

    /* Empty drive, then REQUEST SENSE. */
    cbw[8] = cbw[15] = 0;
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 1, 2, bytes, 13) == 13 && bytes[12] == 1);
    cbw[8] = cbw[19] = 18;
    cbw[15] = 3;
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 1, 2, bytes, 18) == 18);
    lib_test_assert(bytes[2] == 2 && bytes[12] == 0x3a);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_u8 descriptor[8] = {0x80,6,0,1,0,0,18,0};
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 0, 0, descriptor, 8) == 8);
    ibmpc_hardware_chips_optical_usb_disc_reset(&device);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 0, 2, bytes, 64) == 0);
    lib_test_assert(ibmpc_hardware_chips_optical_usb_packet(&device, 1, 2, bytes, 64) < 0);
    lib_test_assert(!device.sending && !device.configuration);
}

static void ibmpc_hardware_test_chips_optical_level(void *context, lib_bool asserted)
{
    *(lib_bool *)context = asserted;
}

static lib_u32 ibmpc_hardware_test_chips_optical_ram[384];

static lib_bool ibmpc_hardware_test_chips_optical_memory(void *context, lib_u32 address, void *data, lib_size bytes, lib_bool write)
{
    (void)context;
    if (address > sizeof(ibmpc_hardware_test_chips_optical_ram) || bytes > sizeof(ibmpc_hardware_test_chips_optical_ram) - address) return LIB_FALSE;
    lib_u8 *p = (lib_u8 *)ibmpc_hardware_test_chips_optical_ram + address;
    if (write) lib_memory_copy(p, data, bytes);
    else lib_memory_copy(data, p, bytes);
    return LIB_TRUE;
}

static void ibmpc_hardware_test_chips_optical_wake(void *context)
{
    (void)context;
}

typedef struct ibmpc_hardware_test_chips_optical_signals {
    lib_bool irq;
    lib_u32 wakes;
} ibmpc_hardware_test_chips_optical_signals;

static void ibmpc_hardware_test_chips_optical_count_wake(void *context)
{
    ++((ibmpc_hardware_test_chips_optical_signals *)context)->wakes;
}

static void ibmpc_hardware_test_chips_optical_check_scsi(void)
{
    ibmpc_hardware_test_chips_optical_signals signals = {0};
    ibmpc_hardware_chips_optical_bus bus = {ibmpc_hardware_test_chips_optical_level, ibmpc_hardware_test_chips_optical_memory,
        ibmpc_hardware_test_chips_optical_count_wake, &signals};
    ibmpc_hardware_chips_optical_scsi *s = ibmpc_hardware_chips_optical_scsi_create(bus, &ibmpc_hardware_test_chips_optical_source, 1);
    lib_test_assert(s);
    for (lib_u32 first = 0; first < 2; ++first) {
        ibmpc_hardware_chips_optical_scsi_reset(s);
        signals.wakes = 0;
        const lib_u8 inquiry[] = {0x80, 0x12, 0, 0, 0, 36, 0};
        for (lib_size i = 0; i < sizeof(inquiry); ++i)
            ibmpc_hardware_chips_optical_scsi_write(s, 8, 1, inquiry[i]);
        ibmpc_hardware_chips_optical_scsi_write(s, 12, 1, 0x42);
        lib_u32 cause;
        ibmpc_hardware_chips_optical_scsi_read(s, 20, 0, &cause);
        lib_test_assert(cause == 0x18 && !signals.irq);
        ibmpc_hardware_chips_optical_scsi_write(s, 0, 1, 36);
        ibmpc_hardware_chips_optical_scsi_write(s, 0x44, 4, 36);
        ibmpc_hardware_chips_optical_scsi_write(s, first ? 12 : 0x40, 1, first ? 0x90 : 0x83);
        lib_test_assert(!signals.wakes && !ibmpc_hardware_chips_optical_scsi_service(s));
        ibmpc_hardware_chips_optical_scsi_write(s, first ? 0x40 : 12, 1, first ? 0x83 : 0x90);
        lib_test_assert(signals.wakes == 1 && ibmpc_hardware_chips_optical_scsi_service(s));
        lib_test_assert(signals.irq && !ibmpc_hardware_chips_optical_scsi_service(s) && (ibmpc_hardware_test_chips_optical_ram[0] & 255u) == 5u);
        ibmpc_hardware_chips_optical_scsi_read(s, 20, 0, &cause);
        lib_test_assert(cause == 0x10 && !signals.irq);
    }
    ibmpc_hardware_chips_optical_scsi_reset(s);
    ibmpc_hardware_chips_optical_scsi_write(s, 12, 1, 0x90);
    ibmpc_hardware_chips_optical_scsi_write(s, 0x40, 1, 2);
    ibmpc_hardware_chips_optical_scsi_write(s, 0x40, 1, 0x83);
    lib_test_assert(signals.wakes == 1 && !ibmpc_hardware_chips_optical_scsi_service(s));
    ibmpc_hardware_chips_optical_scsi_destroy(s);
}

static void ibmpc_hardware_test_chips_optical_check_mpt(void)
{
    lib_bool irq = LIB_FALSE;
    ibmpc_hardware_chips_optical_bus bus = {ibmpc_hardware_test_chips_optical_level, ibmpc_hardware_test_chips_optical_memory, ibmpc_hardware_test_chips_optical_wake, &irq};
    static const char board_name[] = "Test controller!";
    ibmpc_hardware_chips_optical_mpt *m = ibmpc_hardware_chips_optical_mpt_create(
        bus, &ibmpc_hardware_test_chips_optical_source, 1, board_name);
    lib_test_assert(m && ibmpc_hardware_chips_optical_mpt_read(m, 0) == 0x10000000);
    /* IOC Facts, RequestFrameSize is in dwords. */
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0x42030000);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0x03000000);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0);
    for (unsigned i = 0; i < 32; ++i) {
        lib_u32 value = ibmpc_hardware_chips_optical_mpt_read(m, 0);
        if (i == 13) lib_test_assert((value & 0xffff) == 128);
        ibmpc_hardware_chips_optical_mpt_write(m, 0x30, 0);
    }
    ibmpc_hardware_chips_optical_mpt_write(m, 0x30, 0);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0x42060000);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0x02000002);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0x10800);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 64);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0);
    ibmpc_hardware_chips_optical_mpt_write(m, 0, 0);
    for (unsigned i = 0; i < 10; ++i) {
        lib_u32 value = ibmpc_hardware_chips_optical_mpt_read(m, 0);
        if (i == 1) lib_test_assert((value & 0xffff) == 0x205);
        ibmpc_hardware_chips_optical_mpt_write(m, 0x30, 0);
    }
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x30) == 1);
    ibmpc_hardware_chips_optical_mpt_write(m, 0x30, 0);
    ibmpc_hardware_chips_optical_mpt_write(m, 0x34, 0);
    /* Windows 7 reads and updates IOC Page 1 before scanning the SPI bus. */
    lib_u32 *q = ibmpc_hardware_test_chips_optical_ram + 256;
    q[0] = 0x04000002;
    q[5] = 0x01010000;
    q[7] = 0xd5000010;
    q[8] = 256;
    ibmpc_hardware_test_chips_optical_ram[65] = 0x10;
    ibmpc_hardware_chips_optical_mpt_write(m, 0x44, 768);
    ibmpc_hardware_chips_optical_mpt_write(m, 0x40, 1024);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_service(m) && ibmpc_hardware_test_chips_optical_ram[195] == 0);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == 0x80000180u);
    ibmpc_hardware_test_chips_optical_ram[65] = 0;
    q[0] = 0x04000001;
    q[7] = 0xd1000010;
    ibmpc_hardware_chips_optical_mpt_write(m, 0x44, 768);
    ibmpc_hardware_chips_optical_mpt_write(m, 0x40, 1024);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_service(m) && ibmpc_hardware_test_chips_optical_ram[65] == 0x10);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == 0x80000180u);
    q[5] = 0x09000000;
    q[7] = 0xd100004c;
    ibmpc_hardware_chips_optical_mpt_write(m, 0x44, 768);
    ibmpc_hardware_chips_optical_mpt_write(m, 0x40, 1024);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_service(m) && ibmpc_hardware_test_chips_optical_ram[64] == 0x09001300);
    lib_test_assert(!lib_memory_compare(ibmpc_hardware_test_chips_optical_ram + 71, board_name, sizeof(board_name) - 1));
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == 0x80000180u);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == LIB_UINT32_MAX && !irq);
    lib_memory_set(q, 0, 512);
    q[1] = 6;
    q[2] = 37;
    q[6] = 0x12;
    q[7] = 36;
    q[10] = 36;
    q[12] = 0x10000008;
    q[13] = 256;
    q[14] = 0xd100001c;
    q[15] = 512;
    ibmpc_hardware_chips_optical_mpt_write(m, 0x40, 1024);
    lib_test_assert(!irq && ibmpc_hardware_chips_optical_mpt_service(m) && irq);
    lib_test_assert((ibmpc_hardware_test_chips_optical_ram[64] & 255u) == 5 && ibmpc_hardware_test_chips_optical_ram[128] == 0x74736554);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == 37);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == LIB_UINT32_MAX && !irq);
    /* Cross the former frame limit with 36 discontiguous 64-bit SGEs. */
    for (unsigned i = 0; i < 36; ++i) {
        q[12 + 3 * i] = i == 35 ? 0xd3000001u : 0x12000001u;
        q[13 + 3 * i] = 512 + 2 * i;
        q[14 + 3 * i] = 0;
    }
    lib_memory_set(ibmpc_hardware_test_chips_optical_ram + 128, 0xff, 72);
    ibmpc_hardware_chips_optical_mpt_write(m, 0x40, 1024);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_service(m) && irq);
    lib_test_assert(ibmpc_hardware_test_chips_optical_ram[132] == 0xff65ff54u && ibmpc_hardware_test_chips_optical_ram[133] == 0xff74ff73u);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == 37);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == LIB_UINT32_MAX && !irq);
    q[0] = 1;
    ibmpc_hardware_chips_optical_mpt_write(m, 0x44, 768);
    ibmpc_hardware_chips_optical_mpt_write(m, 0x40, 1024);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_service(m) && irq);
    lib_test_assert(ibmpc_hardware_chips_optical_mpt_read(m, 0x44) == 0x80000180u);
    lib_test_assert(ibmpc_hardware_test_chips_optical_ram[195] == 0x00430800);
    ibmpc_hardware_chips_optical_mpt_write(m, 0x40, 1024);
    ibmpc_hardware_chips_optical_mpt_reset(m);
    lib_test_assert(!irq && !ibmpc_hardware_chips_optical_mpt_service(m));
    ibmpc_hardware_chips_optical_mpt_destroy(m);
}

static void ibmpc_hardware_test_chips_optical_check_hub(void)
{
    lib_bool pending = LIB_FALSE;
    ibmpc_hardware_chips_optical_bus bus = {.irq = ibmpc_hardware_test_chips_optical_level, .context = &pending};
    ibmpc_hardware_chips_optical_ohci *hc = ibmpc_hardware_chips_optical_ohci_create(bus, 0x12345678);
    lib_test_assert(hc && ibmpc_hardware_chips_optical_ohci_read(hc, 21) == 0x100);
    ibmpc_hardware_chips_optical_ohci_write(hc, 4, 0x80000040u);
    ibmpc_hardware_chips_optical_ohci_connect(hc, 0, &ibmpc_hardware_test_chips_optical_source);
    lib_test_assert(ibmpc_hardware_chips_optical_ohci_service(hc, 1000000, LIB_FALSE) && pending);
    ibmpc_hardware_chips_optical_ohci_write(hc, 21, 0x10010);
    lib_test_assert(ibmpc_hardware_chips_optical_ohci_read(hc, 21) == 0x100103);
    ibmpc_hardware_chips_optical_ohci_write(hc, 3, 64);
    lib_test_assert(!pending);
    ibmpc_hardware_chips_optical_ohci_connect(hc, 0, LIB_NULL);
    lib_test_assert(ibmpc_hardware_chips_optical_ohci_read(hc, 21) == 0x10100);
    ibmpc_hardware_chips_optical_ohci_connect(hc, 0, &ibmpc_hardware_test_chips_optical_source);
    lib_test_assert(ibmpc_hardware_chips_optical_ohci_read(hc, 21) == 0x10101);
    ibmpc_hardware_chips_optical_ohci_reset(hc);
    lib_test_assert(!pending && ibmpc_hardware_chips_optical_ohci_read(hc, 21) == 0x101);
    ibmpc_hardware_chips_optical_ohci_destroy(hc);
}

typedef struct ibmpc_hardware_test_chips_optical_function {
    lib_u8 address;
    unsigned calls;
} ibmpc_hardware_test_chips_optical_function;

static void ibmpc_hardware_test_chips_optical_reset_function(void *context)
{
    ibmpc_hardware_test_chips_optical_function *device = context;
    device->address = 0;
    device->calls = 0;
}

static int ibmpc_hardware_test_chips_optical_packet(void *context, unsigned endpoint, unsigned direction,
    lib_u8 *data, lib_u32 bytes)
{
    ibmpc_hardware_test_chips_optical_function *device = context;
    lib_test_assert(endpoint == 1 && direction == 2 && bytes == 8);
    ++device->calls;
    if (device->calls == 1 || device->calls == 4) return IBMPC_HARDWARE_CHIPS_OPTICAL_USB_NAK;
    lib_memory_set(data, 0x53, bytes);
    return (int)bytes;
}

static void ibmpc_hardware_test_chips_optical_check_function(void)
{
    lib_bool pending = LIB_FALSE;
    ibmpc_hardware_chips_optical_bus bus = {.irq = ibmpc_hardware_test_chips_optical_level,
        .dma = ibmpc_hardware_test_chips_optical_memory, .context = &pending};
    ibmpc_hardware_chips_optical_ohci *hc = ibmpc_hardware_chips_optical_ohci_create(bus, 0);
    ibmpc_hardware_test_chips_optical_function device = {7, 0};
    ibmpc_hardware_chips_optical_usb_function binding = {&device, ibmpc_hardware_test_chips_optical_reset_function,
        ibmpc_hardware_test_chips_optical_packet, &device.address};
    lib_test_assert(hc);
    ibmpc_hardware_chips_optical_ohci_connect(hc, 0, &ibmpc_hardware_test_chips_optical_source);
    ibmpc_hardware_chips_optical_ohci_write(hc, 21, 0x10010);
    ibmpc_hardware_chips_optical_ohci_attach(hc, 1, &binding);
    lib_test_assert(!device.address && ibmpc_hardware_chips_optical_ohci_read(hc, 22) == 0x10101);
    ibmpc_hardware_chips_optical_ohci_write(hc, 22, 0x10010);
    device.address = 5;
    lib_memory_set(ibmpc_hardware_test_chips_optical_ram, 0, sizeof(ibmpc_hardware_test_chips_optical_ram));
    lib_u32 *hcca = ibmpc_hardware_test_chips_optical_ram + 64;
    lib_u32 *ed = ibmpc_hardware_test_chips_optical_ram + 128;
    lib_u32 *td = ibmpc_hardware_test_chips_optical_ram + 136;
    lib_u32 *data = ibmpc_hardware_test_chips_optical_ram + 192;
    ed[0] = 0x81085; /* Eight-byte IN packets, endpoint 1 at address 5. */
    ed[1] = 560;
    ed[2] = 544;
    td[0] = 0xf2000000u;
    td[1] = 768;
    td[2] = 560;
    td[3] = 783;
    ibmpc_hardware_chips_optical_ohci_write(hc, 4, 0x80000002u);
    ibmpc_hardware_chips_optical_ohci_write(hc, 6, 256);
    ibmpc_hardware_chips_optical_ohci_write(hc, 10, 512);
    ibmpc_hardware_chips_optical_ohci_write(hc, 1, 0xa0);
    ibmpc_hardware_chips_optical_ohci_write(hc, 2, 4);
    /* NAK leaves the TD untouched. Two subsequent packets retire it once. */
    lib_test_assert(!ibmpc_hardware_chips_optical_ohci_service(hc, 1000000, LIB_TRUE));
    lib_test_assert(device.calls == 1 && !hcca[33] && !data[0] && ed[2] == 544);
    lib_test_assert(td[0] == 0xf2000000u && td[1] == 768 && td[2] == 560 && td[3] == 783);
    lib_test_assert(!ibmpc_hardware_chips_optical_ohci_service(hc, 2000000, LIB_TRUE));
    lib_test_assert(ed[2] == 546 && td[1] == 776 && data[0] == 0x53535353 && !data[2]);
    lib_test_assert(ibmpc_hardware_chips_optical_ohci_service(hc, 3000000, LIB_TRUE));
    lib_test_assert(device.calls == 3 && ed[2] == 560 && !td[1] && data[3] == 0x53535353 && hcca[33] == 544);
    ibmpc_hardware_chips_optical_ohci_write(hc, 3, 2);
    /* A delayed frame still visits the scheduled interrupt slot. */
    hcca[33] = 0;
    hcca[4] = hcca[6] = 512;
    ed[2] = 544;
    td[0] = 0xf0000000u;
    td[1] = 768;
    td[2] = 560;
    td[3] = 775;
    ibmpc_hardware_chips_optical_ohci_write(hc, 1, 0x84);
    lib_test_assert(!ibmpc_hardware_chips_optical_ohci_service(hc, 5000000, LIB_TRUE));
    lib_test_assert(device.calls == 4 && !hcca[33] && ed[2] == 544);
    lib_test_assert(ibmpc_hardware_chips_optical_ohci_service(hc, 6000000, LIB_TRUE));
    lib_test_assert(device.calls == 5 && hcca[33] == 544 && ed[2] == 562);
    ibmpc_hardware_chips_optical_ohci_write(hc, 22, 16);
    lib_test_assert(!device.address && !device.calls);
    ibmpc_hardware_chips_optical_ohci_attach(hc, 1, LIB_NULL);
    lib_test_assert(ibmpc_hardware_chips_optical_ohci_read(hc, 22) == 0x10100);
    lib_test_assert(ibmpc_hardware_chips_optical_ohci_read(hc, 21) == 0x100103);
    ibmpc_hardware_chips_optical_ohci_destroy(hc);
}

lib_i32 main(void)
{
    ibmpc_hardware_test_chips_optical_check_usb_disc();
    ibmpc_hardware_test_chips_optical_check_media();
    ibmpc_hardware_test_chips_optical_check_hub();
    ibmpc_hardware_test_chips_optical_check_scsi();
    ibmpc_hardware_test_chips_optical_check_mpt();
    ibmpc_hardware_test_chips_optical_check_function();
    return 0;
}
