#include "lib/types/test_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-nxvm/chips/optical/optical.h"

typedef struct medium {
    lib_u32 sectors;
    lib_bool changed;
    lib_bool error;
} medium;

static lib_u32 probe(void *context, lib_bool *changed)
{
    medium *m = context;
    *changed = m->changed;
    m->changed = LIB_FALSE;
    return m->sectors;
}

static lib_bool read_blocks(void *context, lib_u32 lba, lib_u32 count, lib_u8 *data)
{
    medium *m = context;
    lib_test_assert(lba == 1 && count == 2);
    if (m->error) return LIB_FALSE;
    lib_memory_set(data, 0x53, count * X86_CD_SECTOR);
    return LIB_TRUE;
}

static medium disc;
static const x86_optical source = {probe, read_blocks, "Test    Optical         1.00", &disc};

static void check_media(void)
{
    static x86_mmc cmd;
    x86_disc unit = {0};
    disc.sectors = 3;
    lib_test_assert(x86_mmc_execute(&cmd, &unit, &source));
    disc.changed = LIB_TRUE;
    lib_test_assert(!x86_mmc_execute(&cmd, &unit, &source));
    lib_test_assert(unit.key == 6 && unit.asc == 0x28);
    cmd.cdb[0] = 0x28;
    cmd.cdb[5] = 1;
    cmd.cdb[8] = 2;
    lib_test_assert(x86_mmc_execute(&cmd, &unit, &source));
    lib_test_assert(cmd.length == 4096 && cmd.data[4095] == 0x53);
    cmd.cdb[0] = 0xa8;
    cmd.cdb[8] = 0;
    cmd.cdb[9] = 2;
    lib_test_assert(x86_mmc_execute(&cmd, &unit, &source) && cmd.length == 4096);
    disc.error = LIB_TRUE;
    lib_test_assert(!x86_mmc_execute(&cmd, &unit, &source) && !cmd.length);
    lib_test_assert(unit.key == 3 && unit.asc == 0x11);
    cmd.cdb[0] = 0x1e;
    cmd.cdb[4] = 1;
    lib_test_assert(x86_mmc_execute(&cmd, &unit, &source));
    cmd.cdb[0] = 0x1b;
    cmd.cdb[4] = 2;
    lib_test_assert(!x86_mmc_execute(&cmd, &unit, &source) && unit.asc == 0x53);
    cmd.cdb[0] = 0x1e;
    lib_test_assert(x86_mmc_execute(&cmd, &unit, &source));
    cmd.cdb[0] = 0x1b;
    lib_test_assert(x86_mmc_execute(&cmd, &unit, &source) && unit.unloaded);
}

static void check_usb_disc(void)
{
    static x86_usb_disc device;
    device.drive = source;
    device.identity = 0x12345678;
    lib_u8 bytes[64] = {0x80,6,0,1,0,0,18,0};
    x86_usb_disc_reset(&device);
    lib_test_assert(x86_usb_packet(&device, 0, 0, bytes, 8) == 8);
    lib_test_assert(x86_usb_packet(&device, 0, 2, bytes, 64) == 18);
    lib_test_assert(bytes[1] == 1 && bytes[7] == 64 && bytes[8] == 0x78 && bytes[11] == 0x12);
    lib_u8 config[8] = {0,9,1};
    lib_test_assert(x86_usb_packet(&device, 0, 0, config, 8) == 8);

    /* Bulk INQUIRY, short data and status with the original tag. */
    lib_u8 cbw[31] = {'U','S','B','C',9,0,0,0,64,0,0,0,0x80,0,6,0x12,0,0,0,36};
    lib_test_assert(x86_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(x86_usb_packet(&device, 1, 2, bytes, 64) == 36);
    lib_test_assert(bytes[0] == 5 && bytes[1] == 0x80);
    lib_test_assert(x86_usb_packet(&device, 1, 2, bytes, 13) == 13);
    lib_test_assert(!lib_memory_compare(bytes, "USBS", 4) &&
        bytes[4] == 9 && bytes[8] == 28 && !bytes[12]);

    /* Empty drive, then REQUEST SENSE. */
    cbw[8] = cbw[15] = 0;
    lib_test_assert(x86_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(x86_usb_packet(&device, 1, 2, bytes, 13) == 13 && bytes[12] == 1);
    cbw[8] = cbw[19] = 18;
    cbw[15] = 3;
    lib_test_assert(x86_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(x86_usb_packet(&device, 1, 2, bytes, 18) == 18);
    lib_test_assert(bytes[2] == 2 && bytes[12] == 0x3a);
    lib_test_assert(x86_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_u8 descriptor[8] = {0x80,6,0,1,0,0,18,0};
    lib_test_assert(x86_usb_packet(&device, 0, 0, descriptor, 8) == 8);
    x86_usb_disc_reset(&device);
    lib_test_assert(x86_usb_packet(&device, 0, 2, bytes, 64) == 0);
    lib_test_assert(x86_usb_packet(&device, 1, 2, bytes, 64) < 0);
    lib_test_assert(!device.sending && !device.configuration);
}

static void level(void *context, lib_bool asserted)
{
    *(lib_bool *)context = asserted;
}

static void check_hub(void)
{
    lib_bool pending = LIB_FALSE;
    x86_optical_bus bus = {.irq = level, .context = &pending};
    x86_ohci *hc = x86_ohci_create(bus, 0x12345678);
    lib_test_assert(hc && x86_ohci_read(hc, 21) == 0x100);
    x86_ohci_write(hc, 4, 0x80000040u);
    x86_ohci_connect(hc, 0, &source);
    lib_test_assert(x86_ohci_service(hc, 1000000, LIB_FALSE) && pending);
    x86_ohci_write(hc, 21, 0x10010);
    lib_test_assert(x86_ohci_read(hc, 21) == 0x100103);
    x86_ohci_write(hc, 3, 64);
    lib_test_assert(!pending);
    x86_ohci_connect(hc, 0, LIB_NULL);
    lib_test_assert(x86_ohci_read(hc, 21) == 0x10100);
    x86_ohci_connect(hc, 0, &source);
    lib_test_assert(x86_ohci_read(hc, 21) == 0x10101);
    x86_ohci_reset(hc);
    lib_test_assert(!pending && x86_ohci_read(hc, 21) == 0x101);
    x86_ohci_destroy(hc);
}

lib_i32 main(void)
{
    check_usb_disc();
    check_media();
    check_hub();
    return 0;
}
