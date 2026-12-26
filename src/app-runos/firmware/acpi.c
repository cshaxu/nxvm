#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "firmware_interface.h"
#include "fwcfg_interface.h"
#include "../board/power_interface.h"
#include "../board/resources_interface.h"

/* ACPI 1.0 throughout. The Windows 2000 HAL copies the entire FADT
 * into its fixed legacy layout. CF9 remains a hardware reset port.
 * SeaBIOS owns allocation and pointer relocation. FACS is 64-byte aligned. */
enum { APP_RUNOS_FIRMWARE_FACS = 0, APP_RUNOS_FIRMWARE_RSDT = 64, APP_RUNOS_FIRMWARE_FADT = APP_RUNOS_FIRMWARE_RSDT + 44, APP_RUNOS_FIRMWARE_MADT = APP_RUNOS_FIRMWARE_FADT + 116, APP_RUNOS_FIRMWARE_DSDT = APP_RUNOS_FIRMWARE_MADT + 84 };
static const char app_runos_firmware_root_name[] = "etc/acpi/rsdp";
#define APP_RUNOS_FIRMWARE_TABLES "etc/acpi/tables"

static lib_u8 app_runos_firmware_root[20] = "RSD PTR ";
static lib_u8 app_runos_firmware_commands[12][128];
static lib_size app_runos_firmware_count;

static void app_runos_firmware_put(lib_u8 *at, lib_u32 value)
{
    lib_memory_copy(at, &value, 4u);
}

static void app_runos_firmware_header(lib_u8 *at, const char *name, lib_u32 length, lib_u8 revision)
{
    lib_memory_copy(at, name, 4u);
    app_runos_firmware_put(at + 4, length);
    at[8] = revision;
    lib_memory_copy(at + 10, "RUNOS RUNOSPC ", 14u);
    app_runos_firmware_put(at + 24, 1u);
    lib_memory_copy(at + 28, "RNOS", 4u);
    app_runos_firmware_put(at + 32, 1u);
}

/* AML: S5, IMCR handoff, one processor and the PCI root. IDE uses
 * compatibility IRQ14. Display INTA routes to a fixed GSI. */
static const lib_u8 app_runos_firmware_aml[] = {
    /* Name (_S5, Package (4) { 5, 0, 0, 0 }) */
    0x08,'_','S','5','_', 0x12,7,4, 0x0a,APP_RUNOS_BOARD_S5_TYPE,0,0,0,
    /* OperationRegion (IMCR, SystemIO, 0x22, 2) */
    0x5b,0x80,'I','M','C','R', 1,0x0a,0x22,0x0a,2,
    /* Field (IMCR, ByteAcc, NoLock, Preserve) { INDX, 8, DATA, 8 } */
    0x5b,0x81,16,'I','M','C','R',1,'I','N','D','X',8,'D','A','T','A',8,
    /* Method (_PIC, 1) { Store (0x70, INDX) Store (Arg0, DATA) } */
    0x14,19,'_','P','I','C',1, 0x70,0x0a,0x70,'I','N','D','X',
    0x70,0x68,'D','A','T','A',
    /* Scope (_PR) { Processor (CPU0, 0, 0, 0) {} } */
    0x10,18,'_','P','R','_',0x5b,0x83,11,'C','P','U','0',0,0,0,0,0,0,
    /* Scope (_SB) { Device (PCI0) { PNP0A03, UID 0, bus 0 } } */
    0x10,0x47,0x16,'_','S','B','_', 0x5b,0x82,0x4f,0x15,'P','C','I','0',
    8,'_','H','I','D',0x0c,0x41,0xd0,0x0a,3,
    8,'_','U','I','D',0, 8,'_','B','B','N',0,
    /* _PRT: slots 3, 5, 6, 8 and 9, all functions, INTA, hardwired GSI. */
    8,'_','P','R','T', 0x12,62,5, 0x12,11,4,0x0c,255,255,3,0,0,0,0x0a,APP_RUNOS_BOARD_DISPLAY_IRQ,
    0x12,11,4,0x0c,255,255,5,0,0,0,0x0a,APP_RUNOS_BOARD_USB_IRQ,
    0x12,11,4,0x0c,255,255,6,0,0,0,0x0a,APP_RUNOS_BOARD_SCSI_IRQ,
    0x12,11,4,0x0c,255,255,8,0,0,0,0x0a,APP_RUNOS_BOARD_NET_IRQ,
    0x12,11,4,0x0c,255,255,9,0,0,0,0x0a,APP_RUNOS_BOARD_NET_IRQ,
    /* _CRS: bus zero, CF8 configuration, legacy I/O (including IDE)
     * and VGA, PCI I/O C000-CFFF and a profile-specific memory window. */
    8,'_','C','R','S',0x11,0x42,7,0x0a,110,
    0x88,13,0,2,12,0, 0,0, 0,0, 0,0, 0,0, 1,0,
    0x47,1,0xf8,12,0xf8,12,1,8,
    0x88,13,0,1,12,3, 0,0, 0,0, 0xf7,12, 0,0, 0xf8,12,
    0x87,23,0,0,12,1, 0,0,0,0, 0,0,10,0, 255,255,11,0, 0,0,0,0, 0,0,2,0,
    0x88,13,0,1,12,3, 0,0, 0,0xc0, 255,0xcf, 0,0, 0,16,
    0x87,23,0,0,12,1, 0,0,0,0,
};

/* Four little-endian DWORDs finish the PCI memory descriptor. */
enum { APP_RUNOS_FIRMWARE_PCI_FIELDS = 16 };
static const lib_u8 app_runos_firmware_isa_aml[] = {
    0x79,0,
    /* PCI0.ISA0 at 00:02.0. Child resources are fixed, edge triggered. */
    0x5b,0x82,0x45,8,'I','S','A','0', 8,'_','A','D','R',0x0c,0,0,2,0,
    0x5b,0x82,45,'K','B','D','0', 8,'_','H','I','D',0x0c,0x41,0xd0,3,3,
    8,'_','C','R','S',0x11,24,10,21,
    0x47,1,0x60,0,0x60,0,1,1, 0x47,1,0x64,0,0x64,0,1,1, 0x22,2,0, 0x79,0,
    0x5b,0x82,29,'M','O','U','0', 8,'_','H','I','D',0x0c,0x41,0xd0,15,19,
    8,'_','C','R','S',0x11,8,10,5, 0x22,0,16, 0x79,0,
    0x5b,0x82,37,'R','T','C','0', 8,'_','H','I','D',0x0c,0x41,0xd0,11,0,
    8,'_','C','R','S',0x11,16,10,13, 0x47,1,0x70,0,0x70,0,1,2, 0x22,0,1, 0x79,0,
};

/* Each optional ISA scope has one length byte, a 14-byte path and one 39-byte device. */
static const lib_u8 app_runos_firmware_com1[] = {
    0x10,54, 0x2f,3,'_','S','B','_','P','C','I','0','I','S','A','0',
    0x5b,0x82,37,'C','O','M','1', 8,'_','H','I','D',0x0c,0x41,0xd0,5,1,
    8,'_','C','R','S',0x11,16,10,13, 0x47,1,0xf8,3,0xf8,3,1,8, 0x22,16,0, 0x79,0,
};
static const lib_u8 app_runos_firmware_lpt1[] = {
    0x10,54, 0x2f,3,'_','S','B','_','P','C','I','0','I','S','A','0',
    0x5b,0x82,37,'L','P','T','1', 8,'_','H','I','D',0x0c,0x41,0xd0,4,0,
    8,'_','C','R','S',0x11,16,10,13, 0x47,1,0x78,3,0x78,3,1,3, 0x22,128,0, 0x79,0
};
/* Reopen _SB.PCI0.ISA0 only when the optional drive is installed.
 * PNP0700, 3F0-3F5 and 3F7, IRQ6 and DMA2. _FDE lists one drive. */
static const lib_u8 app_runos_firmware_floppy[] = {
    0x10,0x40,6, 0x2f,3,'_','S','B','_','P','C','I','0','I','S','A','0',
    0x5b,0x82,0x4e,4,'F','D','C','0', 8,'_','H','I','D',0x0c,0x41,0xd0,7,0,
    8,'_','C','R','S',0x11,27,10,24,
    0x47,1,0xf0,3,0xf0,3,1,6, 0x47,1,0xf7,3,0xf7,3,1,1,
    0x22,64,0, 0x2a,4,0, 0x79,0,
    8,'_','F','D','E',0x11,23,10,20, 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0
};
static lib_u8 app_runos_firmware_tables[APP_RUNOS_FIRMWARE_DSDT + 36 + sizeof(app_runos_firmware_aml) +
    APP_RUNOS_FIRMWARE_PCI_FIELDS + sizeof(app_runos_firmware_isa_aml) +
    sizeof(app_runos_firmware_com1) + sizeof(app_runos_firmware_lpt1) + sizeof(app_runos_firmware_floppy)];

static lib_u8 *app_runos_firmware_command(lib_u8 op, const char *file)
{
    lib_u8 *entry = app_runos_firmware_commands[app_runos_firmware_count++];
    entry[0] = op;
    lib_memory_copy(entry + 4, file, lib_text_length(file));
    return entry;
}

static void app_runos_firmware_allocate(const char *file, lib_u8 alignment, lib_u8 zone)
{
    lib_u8 *entry = app_runos_firmware_command(1, file);
    entry[60] = alignment;
    entry[64] = zone;
}

static void app_runos_firmware_relocate(lib_u8 *data, const char *file, lib_u32 offset, lib_u32 target)
{
    app_runos_firmware_put(data + offset, target);
    lib_u8 *entry = app_runos_firmware_command(2, file);
    lib_memory_copy(entry + 60, APP_RUNOS_FIRMWARE_TABLES, sizeof(APP_RUNOS_FIRMWARE_TABLES));
    app_runos_firmware_put(entry + 116, offset);
    entry[120] = 4u;
}

static void app_runos_firmware_checksum(const char *file, lib_u32 offset, lib_u32 start, lib_u32 size)
{
    lib_u8 *entry = app_runos_firmware_command(3, file);
    app_runos_firmware_put(entry + 60, offset);
    app_runos_firmware_put(entry + 64, start);
    app_runos_firmware_put(entry + 68, size);
}

static void app_runos_firmware_fixed_description(void)
{
    lib_u8 *f = app_runos_firmware_tables + APP_RUNOS_FIRMWARE_FADT;
    app_runos_firmware_header(f, "FACP", 116, 1);
    app_runos_firmware_relocate(app_runos_firmware_tables, APP_RUNOS_FIRMWARE_TABLES, APP_RUNOS_FIRMWARE_FADT + 36, APP_RUNOS_FIRMWARE_FACS);
    app_runos_firmware_relocate(app_runos_firmware_tables, APP_RUNOS_FIRMWARE_TABLES, APP_RUNOS_FIRMWARE_FADT + 40, APP_RUNOS_FIRMWARE_DSDT);
    f[46] = APP_RUNOS_BOARD_SCI_IRQ;
    app_runos_firmware_put(f + 56, APP_RUNOS_BOARD_PM_BASE);
    app_runos_firmware_put(f + 64, APP_RUNOS_BOARD_PM_BASE + 4u);
    app_runos_firmware_put(f + 76, APP_RUNOS_BOARD_PM_BASE + 8u);
    f[88] = 4u;
    f[89] = 2u;
    f[91] = 4u;
    /* No C2/C3. RTC century and WBINVD. */
    app_runos_firmware_put(f + 96, 0xffffffffu);
    f[108] = 0x32u;
    app_runos_firmware_put(f + 112, 1u);
}

static void app_runos_firmware_interrupts(void)
{
    static const lib_u8 entries[] = {
        0,8,0,0,1,0,0,0,                 /* enabled local APIC */
        1,12,1,0,0,0,0xc0,0xfe,0,0,0,0,  /* I/O APIC, GSI base zero */
        2,10,0,0,2,0,0,0,0,0,             /* timer on INTIN2 */
        2,10,0,APP_RUNOS_BOARD_SCI_IRQ,APP_RUNOS_BOARD_SCI_IRQ,0,0,0,15,0 /* active low, level */
    };
    app_runos_firmware_header(app_runos_firmware_tables + APP_RUNOS_FIRMWARE_MADT, "APIC", 44u + sizeof(entries), 1);
    app_runos_firmware_put(app_runos_firmware_tables + APP_RUNOS_FIRMWARE_MADT + 36, 0xfee00000u);
    app_runos_firmware_put(app_runos_firmware_tables + APP_RUNOS_FIRMWARE_MADT + 40, 1u);
    lib_memory_copy(app_runos_firmware_tables + APP_RUNOS_FIRMWARE_MADT + 44, entries, sizeof(entries));
}

lib_u32 app_runos_firmware_acpi_dsdt(lib_u8 *data, lib_size capacity,
    const app_runos_firmware_acpi_config *config)
{
    const lib_u32 length = 36u + sizeof(app_runos_firmware_aml) +
        APP_RUNOS_FIRMWARE_PCI_FIELDS + sizeof(app_runos_firmware_isa_aml) +
        (config->com1 ? sizeof(app_runos_firmware_com1) : 0u) +
        (config->lpt1 ? sizeof(app_runos_firmware_lpt1) : 0u) +
        (config->kit ? sizeof(app_runos_firmware_floppy) : 0u);
    if (length > capacity) return 0u;
    app_runos_firmware_header(data, "DSDT", length, 1);
    data[9] = 0u; /* SeaBIOS computes the checksum after relocation. */
    data += 36;
    lib_memory_copy(data, app_runos_firmware_aml, sizeof(app_runos_firmware_aml));
    data += sizeof(app_runos_firmware_aml);
    app_runos_firmware_put(data, config->pci_first);
    app_runos_firmware_put(data + 4, APP_RUNOS_BOARD_PCI_LAST);
    app_runos_firmware_put(data + 8, 0u);
    app_runos_firmware_put(data + 12, APP_RUNOS_BOARD_PCI_LAST - config->pci_first + 1u);
    data += APP_RUNOS_FIRMWARE_PCI_FIELDS;
    lib_memory_copy(data, app_runos_firmware_isa_aml, sizeof(app_runos_firmware_isa_aml));
    data += sizeof(app_runos_firmware_isa_aml);
    if (config->com1) {
        lib_memory_copy(data, app_runos_firmware_com1, sizeof(app_runos_firmware_com1));
        data += sizeof(app_runos_firmware_com1);
    }
    if (config->lpt1) {
        lib_memory_copy(data, app_runos_firmware_lpt1, sizeof(app_runos_firmware_lpt1));
        data += sizeof(app_runos_firmware_lpt1);
    }
    if (config->kit) lib_memory_copy(data, app_runos_firmware_floppy, sizeof(app_runos_firmware_floppy));
    return length;
}

lib_status app_runos_firmware_acpi_install(const app_runos_firmware_acpi_config *config)
{
    app_runos_firmware_count = 0u;
    app_runos_firmware_allocate(app_runos_firmware_root_name, 16, 2);
    app_runos_firmware_allocate(APP_RUNOS_FIRMWARE_TABLES, 64, 1);
    lib_memory_copy(app_runos_firmware_root + 9, "RUNOS ", 6u);
    app_runos_firmware_relocate(app_runos_firmware_root, app_runos_firmware_root_name, 16, APP_RUNOS_FIRMWARE_RSDT);
    lib_memory_copy(app_runos_firmware_tables + APP_RUNOS_FIRMWARE_FACS, "FACS", 4u);
    app_runos_firmware_put(app_runos_firmware_tables + APP_RUNOS_FIRMWARE_FACS + 4, 64u);
    app_runos_firmware_tables[APP_RUNOS_FIRMWARE_FACS + 32] = 1u;
    app_runos_firmware_header(app_runos_firmware_tables + APP_RUNOS_FIRMWARE_RSDT, "RSDT", 44, 1);
    app_runos_firmware_relocate(app_runos_firmware_tables, APP_RUNOS_FIRMWARE_TABLES, APP_RUNOS_FIRMWARE_RSDT + 36, APP_RUNOS_FIRMWARE_FADT);
    app_runos_firmware_relocate(app_runos_firmware_tables, APP_RUNOS_FIRMWARE_TABLES, APP_RUNOS_FIRMWARE_RSDT + 40, APP_RUNOS_FIRMWARE_MADT);
    app_runos_firmware_fixed_description();
    app_runos_firmware_interrupts();
    const lib_u32 length = app_runos_firmware_acpi_dsdt(app_runos_firmware_tables + APP_RUNOS_FIRMWARE_DSDT,
        sizeof(app_runos_firmware_tables) - APP_RUNOS_FIRMWARE_DSDT, config);
    if (!length) return LIB_STATUS_LIMIT_EXCEEDED;
    app_runos_firmware_checksum(app_runos_firmware_root_name, 8, 0, 20);
    app_runos_firmware_checksum(APP_RUNOS_FIRMWARE_TABLES, APP_RUNOS_FIRMWARE_RSDT + 9, APP_RUNOS_FIRMWARE_RSDT, 44);
    app_runos_firmware_checksum(APP_RUNOS_FIRMWARE_TABLES, APP_RUNOS_FIRMWARE_FADT + 9, APP_RUNOS_FIRMWARE_FADT, 116);
    app_runos_firmware_checksum(APP_RUNOS_FIRMWARE_TABLES, APP_RUNOS_FIRMWARE_MADT + 9, APP_RUNOS_FIRMWARE_MADT, 84);
    app_runos_firmware_checksum(APP_RUNOS_FIRMWARE_TABLES, APP_RUNOS_FIRMWARE_DSDT + 9, APP_RUNOS_FIRMWARE_DSDT, length);
    lib_status status = app_runos_firmware_fwcfg_add_file(app_runos_firmware_root_name, app_runos_firmware_root, sizeof(app_runos_firmware_root));
    if (status == LIB_STATUS_OK) status = app_runos_firmware_fwcfg_add_file(APP_RUNOS_FIRMWARE_TABLES, app_runos_firmware_tables, APP_RUNOS_FIRMWARE_DSDT + length);
    if (status != LIB_STATUS_OK) return status;
    return app_runos_firmware_fwcfg_add_file("etc/table-loader", app_runos_firmware_commands[0], sizeof(app_runos_firmware_commands));
}
