#include "lib/types/memory_interface.h"
#include "board/pc_interface.h"
#include "board/resources_interface.h"
#include "firmware/firmware_interface.h"
#include "firmware/fwcfg_interface.h"
#include "lib/types/test_interface.h"
#include "serial.h"
#include "memory_rom.h"

static void boot(x86_core_base_machine_context *core, lib_bool acpi)
{
    runos_serial_reset(acpi);
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    const x86_core_base_machine_run_budget budget = {.ticks = 1000000u};
    for (lib_u32 i = 0; i < 200000u; ++i) {
        x86_core_base_machine_run_result result;
        lib_test_assert(x86_core_base_machine_run(core, budget, &result) == LIB_STATUS_OK);
        /* Native APIC holds HLT inside the VP. The UART has already drained. */
        if (runos_serial_complete()) {
            lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET);
            return;
        }
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_u8 advanced;
            lib_test_assert(x86_core_base_machine_advance_to_next_deadline(core, &advanced) == LIB_STATUS_OK);
        } else {
            lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET);
        }
    }
    lib_test_assert(0 && "firmware did not reach idle");
}

static lib_u32 word32(const lib_u8 *source)
{
    lib_u32 value;
    lib_memory_copy(&value, source, sizeof(value));
    return value;
}

static void verify_sum(const lib_u8 *data, lib_u32 bytes)
{
    lib_u8 sum = 0;
    for (lib_u32 i = 0; i < bytes; ++i) sum += data[i];
    lib_test_assert(sum == 0u);
}

static void table(x86_core_base_machine_context *core, lib_u32 address, const char *name, lib_u8 *data)
{
    lib_test_assert(x86_core_base_machine_memory_read(core, address, data, 36u) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(name, data, 4u));
    const lib_u32 length = word32(data + 4);
    lib_test_assert(length >= 36u && length <= 1024u);
    lib_test_assert(x86_core_base_machine_memory_read(core, address, data, length) == LIB_STATUS_OK);
    verify_sum(data, length);
}

static void verify_pci_resources(const lib_u8 *dsdt)
{
    const lib_u32 bytes = word32(dsdt + 4);
    /* First _CRS is the PCI root. Check its six descriptors in AML order. */
    lib_u32 i = 36u;
    while (i + 4u <= bytes && lib_memory_compare(dsdt + i, "_CRS", 4u)) ++i;
    lib_test_assert(i + 9u + 110u <= bytes && dsdt[i + 8] == 110u);
    const lib_u8 *bus = dsdt + i + 9u;
    const lib_u8 *legacy = bus + 16 + 8;
    const lib_u8 *io = legacy + 16 + 26;
    const lib_u8 *memory = io + 16;
    lib_test_assert(bus[3] == 2u && bus[14] == 1u && bus[16] == 0x47u);
    lib_test_assert(word32(legacy + 8) == 0x0cf70000u);
    lib_test_assert(word32(legacy + 26) == 0xa0000u && word32(legacy + 30) == 0xbffffu);
    lib_test_assert(word32(io + 8) == (RUNOS_PCI_IO_FIRST | (RUNOS_PCI_IO_LAST << 16)));
    lib_test_assert(word32(memory + 10) == RUNOS_PCI_FIRST &&
        word32(memory + 14) == RUNOS_PCI_LAST && memory[26] == 0x79u);
}

static void verify_acpi(x86_core_base_machine_context *core)
{
    static lib_u8 area[131072];
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xe0000u, area, sizeof(area)) == LIB_STATUS_OK);
    lib_u32 i = 0;
    while (i + 20u <= sizeof(area) && lib_memory_compare(area + i, "RSD PTR ", 8u)) i += 16u;
    lib_test_assert(i + 20u <= sizeof(area));
    verify_sum(area + i, 20);
    lib_u8 data[1024];
    const lib_u32 root = word32(area + i + 16);
    table(core, root, "RSDT", data);
    const lib_u32 fixed = word32(data + 36), apic = word32(data + 40);
    table(core, fixed, "FACP", data);
    lib_test_assert(word32(data + 56) == RUNOS_PM_BASE && data[46] == RUNOS_SCI_IRQ);
    lib_test_assert(word32(data + 4) == 116u && data[8] == 1u && word32(data + 112) == 1u);
    const lib_u32 facs = word32(data + 36), dsdt = word32(data + 40);
    lib_test_assert(facs >= RUNOS_MEMORY_BYTES - 4096u && !(facs & 63u));
    lib_test_assert(x86_core_base_machine_memory_read(core, facs, data, 64u) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(data, "FACS", 4u) && word32(data + 4) == 64u);
    table(core, dsdt, "DSDT", data);
    lib_test_assert(!lib_memory_compare(data + 37, "_S5_", 4u) && data[45] == RUNOS_S5_TYPE);
    verify_pci_resources(data);
    /* Without a kit the two legacy ports end the DSDT. Check the
     * encoded Scope length against the table, including its length bytes. */
    const lib_u8 scope[] = {0x2f,3,'_','S','B','_','P','C','I','0','I','S','A','0'};
    const lib_u32 length = word32(data + 4);
    lib_u32 pos = 39u;
    while (pos + sizeof(scope) <= length &&
        lib_memory_compare(data + pos, scope, sizeof(scope))) ++pos;
    lib_test_assert(pos + sizeof(scope) <= length && data[pos - 3u] == 0x10u);
    lib_test_assert((data[pos - 2u] & 0xc0u) == 0x40u);
    const lib_u32 bytes = (data[pos - 2u] & 15u) + 16u * data[pos - 1u];
    lib_test_assert(pos - 2u + bytes == length);
    const lib_u8 routing[] = {'_','P','R','T',0x12,38,3,0x12,11,4,
        0x0c,255,255,3,0,0,0,0x0a,RUNOS_DISPLAY_IRQ,
        0x12,11,4,0x0c,255,255,5,0,0,0,0x0a,RUNOS_USB_IRQ,
        0x12,11,4,0x0c,255,255,6,0,0,0,0x0a,RUNOS_SCSI_IRQ};
    lib_u32 at = 36;
    while (at + sizeof(routing) <= word32(data + 4) &&
        lib_memory_compare(data + at, routing, sizeof(routing))) ++at;
    lib_test_assert(at + sizeof(routing) <= word32(data + 4));
    table(core, apic, "APIC", data);
    lib_test_assert(word32(data + 36) == 0xfee00000u && word32(data + 40) == 1u &&
        word32(data + 48) == 1u && word32(data + 56) == 0xfec00000u);
    lib_test_assert(word32(data + 68) == 2u && word32(data + 78) == RUNOS_SCI_IRQ &&
        data[82] == 15u);
}

int main(int argc, char **argv)
{
    (void)argv;
    runos_power power = {0};
    const lib_bool acpi = argc == 2;
    x86_core_base_machine_context *core;
    nxvm_hardware_board_base_state *board;
    const runos_calendar leap_day = {2024u, 2u, 29u, 5u, 17u, 36u, 48u};
    nxvm_hardware_board_base_pic_irq_source *optical_irq = LIB_NULL;
    lib_test_assert(runos_pc_create(&core, &board, LIB_NULL, 0u, &leap_day,
        acpi ? &power : LIB_NULL, &optical_irq) == LIB_STATUS_OK);
    lib_test_assert(optical_irq && !nxvm_hardware_board_base_pic_irq_source_is_asserted(optical_irq));
    lib_u8 rtc[14], cmos[114];
    lib_test_assert(nxvm_hardware_board_base_capture_rtc(board, rtc, sizeof(rtc)) == LIB_STATUS_OK);
    lib_test_assert(rtc[0] == 0x48u && rtc[2] == 0x36u && rtc[4] == 0x17u);
    lib_test_assert(rtc[6] == 5u && rtc[7] == 0x29u && rtc[8] == 2u && rtc[9] == 0x24u);
    lib_test_assert(nxvm_hardware_board_base_capture_cmos(board, cmos, sizeof(cmos)) == LIB_STATUS_OK);
    lib_test_assert(cmos[0x32u - 0x0eu] == 0x20u);
    lib_test_assert(runos_serial_install(core) == LIB_STATUS_OK);
    lib_test_assert(runos_firmware_install(core, LIB_TRUE, acpi, LIB_FALSE, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(runos_fwcfg_add_file("genroms/memory.bin", memory_rom, sizeof(memory_rom))
        == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(core) == LIB_STATUS_OK);
    for (lib_u32 i = 0; i < 2u; ++i) {
        boot(core, acpi);
        if (acpi) verify_acpi(core);
    }
    lib_test_assert(x86_core_base_machine_destroy(core) == LIB_STATUS_OK);
    runos_serial_destroy();
    return 0;
}
