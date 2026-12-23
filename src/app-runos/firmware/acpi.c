#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "firmware_interface.h"
#include "fwcfg_interface.h"
#include "../board/power_interface.h"

/* ACPI 1.0 throughout. The Windows 2000 HAL copies the entire FADT
 * into its fixed legacy layout. CF9 remains a hardware reset port.
 * SeaBIOS owns allocation and pointer relocation. FACS is 64-byte aligned. */
enum { FACS = 0, RSDT = 64, FADT = RSDT + 44, MADT = FADT + 116, DSDT = MADT + 84 };
static const char root_name[] = "etc/acpi/rsdp";
#define TABLES "etc/acpi/tables"

static lib_u8 root[20] = "RSD PTR ";
static lib_u8 commands[12][128];
static lib_size count;

static void put(lib_u8 *at, lib_u32 value)
{
    lib_memory_copy(at, &value, 4u);
}

static void header(lib_u8 *at, const char *name, lib_u32 length, lib_u8 revision)
{
    lib_memory_copy(at, name, 4u);
    put(at + 4, length);
    at[8] = revision;
    lib_memory_copy(at + 10, "RUNOS RUNOSPC ", 14u);
    put(at + 24, 1u);
    lib_memory_copy(at + 28, "RNOS", 4u);
    put(at + 32, 1u);
}

/* AML: S5, IMCR handoff, one processor and the PCI root. IDE uses
 * compatibility IRQ14. Display INTA routes to a fixed GSI. */
static const lib_u8 aml[] = {
    /* Name (_S5, Package (4) { 5, 0, 0, 0 }) */
    0x08,'_','S','5','_', 0x12,7,4, 0x0a,RUNOS_S5_TYPE,0,0,0,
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
    0x10,0x4f,0x14,'_','S','B','_', 0x5b,0x82,0x47,0x14,'P','C','I','0',
    8,'_','H','I','D',0x0c,0x41,0xd0,0x0a,3,
    8,'_','U','I','D',0, 8,'_','B','B','N',0,
    /* _PRT: slots 3, 5 and 6, all functions, INTA, hardwired GSI. */
    8,'_','P','R','T', 0x12,38,3, 0x12,11,4,0x0c,255,255,3,0,0,0,0x0a,RUNOS_DISPLAY_IRQ,
    0x12,11,4,0x0c,255,255,5,0,0,0,0x0a,RUNOS_USB_IRQ,
    0x12,11,4,0x0c,255,255,6,0,0,0,0x0a,RUNOS_SCSI_IRQ,
    /* _CRS: bus zero, CF8 configuration, legacy I/O (including IDE)
     * and VGA, PCI I/O C000-CFFF and memory 80000000-FEBFFFFF. */
    8,'_','C','R','S',0x11,0x42,7,0x0a,110,
    0x88,13,0,2,12,0, 0,0, 0,0, 0,0, 0,0, 1,0,
    0x47,1,0xf8,12,0xf8,12,1,8,
    0x88,13,0,1,12,3, 0,0, 0,0, 0xf7,12, 0,0, 0xf8,12,
    0x87,23,0,0,12,1, 0,0,0,0, 0,0,10,0, 255,255,11,0, 0,0,0,0, 0,0,2,0,
    0x88,13,0,1,12,3, 0,0, 0,0xc0, 255,0xcf, 0,0, 0,16,
    0x87,23,0,0,12,1, 0,0,0,0, 0,0,0,0x80, 255,255,0xbf,0xfe, 0,0,0,0, 0,0,0xc0,0x7e,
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
    /* Scope (_SB.PCI0.ISA0): 16550A COM1 and unidirectional SPP LPT1. */
    0x10,0x4e,5, 0x2f,3,'_','S','B','_','P','C','I','0','I','S','A','0',
    0x5b,0x82,37,'C','O','M','1', 8,'_','H','I','D',0x0c,0x41,0xd0,5,1,
    8,'_','C','R','S',0x11,16,10,13, 0x47,1,0xf8,3,0xf8,3,1,8, 0x22,16,0, 0x79,0,
    0x5b,0x82,37,'L','P','T','1', 8,'_','H','I','D',0x0c,0x41,0xd0,4,0,
    8,'_','C','R','S',0x11,16,10,13, 0x47,1,0x78,3,0x78,3,1,3, 0x22,128,0, 0x79,0
};
/* Reopen _SB.PCI0.ISA0 only when the optional drive is installed.
 * PNP0700, 3F0-3F5 and 3F7, IRQ6 and DMA2. _FDE lists one drive. */
static const lib_u8 floppy[] = {
    0x10,0x40,6, 0x2f,3,'_','S','B','_','P','C','I','0','I','S','A','0',
    0x5b,0x82,0x4e,4,'F','D','C','0', 8,'_','H','I','D',0x0c,0x41,0xd0,7,0,
    8,'_','C','R','S',0x11,27,10,24,
    0x47,1,0xf0,3,0xf0,3,1,6, 0x47,1,0xf7,3,0xf7,3,1,1,
    0x22,64,0, 0x2a,4,0, 0x79,0,
    8,'_','F','D','E',0x11,23,10,20, 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0
};
static lib_u8 tables[DSDT + 36 + sizeof(aml) + sizeof(floppy)];

static lib_u8 *command(lib_u8 op, const char *file)
{
    lib_u8 *entry = commands[count++];
    entry[0] = op;
    lib_memory_copy(entry + 4, file, lib_text_length(file));
    return entry;
}

static void allocate(const char *file, lib_u8 alignment, lib_u8 zone)
{
    lib_u8 *entry = command(1, file);
    entry[60] = alignment;
    entry[64] = zone;
}

static void relocate(lib_u8 *data, const char *file, lib_u32 offset, lib_u32 target)
{
    put(data + offset, target);
    lib_u8 *entry = command(2, file);
    lib_memory_copy(entry + 60, TABLES, sizeof(TABLES));
    put(entry + 116, offset);
    entry[120] = 4u;
}

static void checksum(const char *file, lib_u32 offset, lib_u32 start, lib_u32 size)
{
    lib_u8 *entry = command(3, file);
    put(entry + 60, offset);
    put(entry + 64, start);
    put(entry + 68, size);
}

static void fixed_description(void)
{
    lib_u8 *f = tables + FADT;
    header(f, "FACP", 116, 1);
    relocate(tables, TABLES, FADT + 36, FACS);
    relocate(tables, TABLES, FADT + 40, DSDT);
    f[46] = RUNOS_SCI_IRQ;
    put(f + 56, RUNOS_PM_BASE);
    put(f + 64, RUNOS_PM_BASE + 4u);
    put(f + 76, RUNOS_PM_BASE + 8u);
    f[88] = 4u;
    f[89] = 2u;
    f[91] = 4u;
    /* No C2/C3. RTC century and WBINVD. */
    put(f + 96, 0xffffffffu);
    f[108] = 0x32u;
    put(f + 112, 1u);
}

static void interrupts(void)
{
    static const lib_u8 entries[] = {
        0,8,0,0,1,0,0,0,                 /* enabled local APIC */
        1,12,1,0,0,0,0xc0,0xfe,0,0,0,0,  /* I/O APIC, GSI base zero */
        2,10,0,0,2,0,0,0,0,0,             /* timer on INTIN2 */
        2,10,0,RUNOS_SCI_IRQ,RUNOS_SCI_IRQ,0,0,0,15,0 /* active low, level */
    };
    header(tables + MADT, "APIC", 44u + sizeof(entries), 1);
    put(tables + MADT + 36, 0xfee00000u);
    put(tables + MADT + 40, 1u);
    lib_memory_copy(tables + MADT + 44, entries, sizeof(entries));
}

lib_status runos_acpi_install(lib_bool kit)
{
    count = 0u;
    allocate(root_name, 16, 2);
    allocate(TABLES, 64, 1);
    lib_memory_copy(root + 9, "RUNOS ", 6u);
    relocate(root, root_name, 16, RSDT);
    lib_memory_copy(tables + FACS, "FACS", 4u);
    put(tables + FACS + 4, 64u);
    tables[FACS + 32] = 1u;
    header(tables + RSDT, "RSDT", 44, 1);
    relocate(tables, TABLES, RSDT + 36, FADT);
    relocate(tables, TABLES, RSDT + 40, MADT);
    fixed_description();
    interrupts();
    const lib_u32 length = 36u + sizeof(aml) + (kit ? sizeof(floppy) : 0u);
    header(tables + DSDT, "DSDT", length, 1);
    lib_memory_copy(tables + DSDT + 36, aml, sizeof(aml));
    if (kit) lib_memory_copy(tables + DSDT + 36 + sizeof(aml), floppy, sizeof(floppy));
    checksum(root_name, 8, 0, 20);
    checksum(TABLES, RSDT + 9, RSDT, 44);
    checksum(TABLES, FADT + 9, FADT, 116);
    checksum(TABLES, MADT + 9, MADT, 84);
    checksum(TABLES, DSDT + 9, DSDT, length);
    lib_status status = runos_fwcfg_add_file(root_name, root, sizeof(root));
    if (status == LIB_STATUS_OK) status = runos_fwcfg_add_file(TABLES, tables, DSDT + length);
    if (status != LIB_STATUS_OK) return status;
    return runos_fwcfg_add_file("etc/table-loader", commands[0], sizeof(commands));
}
