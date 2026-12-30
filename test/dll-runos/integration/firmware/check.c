#include "lib/types/memory_interface.h"
#include "board/pc_interface.h"
#include "board/resources_interface.h"
#include "firmware/firmware_interface.h"
#include "firmware/fwcfg_interface.h"
#include "lib/types/test_interface.h"
#include "serial.h"
#include "memory_rom.h"

static void dll_runos_test_integration_firmware_boot(x86_core_base_machine_context *core, lib_bool acpi, lib_bool high)
{
    dll_runos_test_integration_firmware_serial_reset(acpi, high);
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    const x86_core_base_machine_run_budget budget = {.ticks = 1000000u};
    for (lib_u32 i = 0; i < 200000u; ++i) {
        x86_core_base_machine_run_result result;
        lib_test_assert(x86_core_base_machine_run(core, budget, &result) == LIB_STATUS_OK);
        /* Native APIC holds HLT inside the VP. The UART has already drained. */
        if (dll_runos_test_integration_firmware_serial_complete()) {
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

static lib_u32 dll_runos_test_integration_firmware_word32(const lib_u8 *source)
{
    lib_u32 value;
    lib_memory_copy(&value, source, sizeof(value));
    return value;
}

static void dll_runos_test_integration_firmware_verify_sum(const lib_u8 *data, lib_u32 bytes)
{
    lib_u8 sum = 0;
    for (lib_u32 i = 0; i < bytes; ++i) sum += data[i];
    lib_test_assert(sum == 0u);
}

static void dll_runos_test_integration_firmware_table(x86_core_base_machine_context *core, lib_u32 address, const char *name, lib_u8 *data)
{
    lib_test_assert(x86_core_base_machine_memory_read(core, address, data, 36u) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(name, data, 4u));
    const lib_u32 length = dll_runos_test_integration_firmware_word32(data + 4);
    lib_test_assert(length >= 36u && length <= 1024u);
    lib_test_assert(x86_core_base_machine_memory_read(core, address, data, length) == LIB_STATUS_OK);
    dll_runos_test_integration_firmware_verify_sum(data, length);
}

static void dll_runos_test_integration_firmware_verify_pci_resources(const lib_u8 *dsdt, lib_u32 first)
{
    const lib_u32 bytes = dll_runos_test_integration_firmware_word32(dsdt + 4);
    /* First _CRS is the PCI root. Check its six descriptors in AML order. */
    lib_u32 i = 36u;
    while (i + 4u <= bytes && lib_memory_compare(dsdt + i, "_CRS", 4u)) ++i;
    lib_test_assert(i + 9u + 110u <= bytes && dsdt[i + 8] == 110u);
    const lib_u8 *bus = dsdt + i + 9u;
    const lib_u8 *legacy = bus + 16 + 8;
    const lib_u8 *io = legacy + 16 + 26;
    const lib_u8 *memory = io + 16;
    lib_test_assert(bus[3] == 2u && bus[14] == 1u && bus[16] == 0x47u);
    lib_test_assert(dll_runos_test_integration_firmware_word32(legacy + 8) == 0x0cf70000u);
    lib_test_assert(dll_runos_test_integration_firmware_word32(legacy + 26) == 0xa0000u && dll_runos_test_integration_firmware_word32(legacy + 30) == 0xbffffu);
    lib_test_assert(dll_runos_test_integration_firmware_word32(io + 8) == (DLL_RUNOS_BOARD_PCI_IO_FIRST | (DLL_RUNOS_BOARD_PCI_IO_LAST << 16)));
    lib_test_assert(dll_runos_test_integration_firmware_word32(memory + 10) == first &&
        dll_runos_test_integration_firmware_word32(memory + 22) == DLL_RUNOS_BOARD_PCI_LAST - first + 1u &&
        dll_runos_test_integration_firmware_word32(memory + 14) == DLL_RUNOS_BOARD_PCI_LAST && memory[26] == 0x79u);
}

static void dll_runos_test_integration_firmware_verify_isa(const lib_u8 *data,
    const dll_runos_firmware_acpi_config *config)
{
    const lib_u32 length = dll_runos_test_integration_firmware_word32(data + 4);
    /* Optional devices reopen ISA0 after the original _SB scope. */
    lib_u32 pos = 36u;
    while (pos + 7u <= length && lib_memory_compare(data + pos + 3, "_SB_", 4u)) ++pos;
    lib_test_assert(pos + 7u <= length && data[pos] == 0x10u && (data[pos + 1] & 0xc0u) == 0x40u);
    pos += 1u + (data[pos + 1] & 15u) + 16u * data[pos + 2];
    const lib_u8 path[] = {0x2f,3,'_','S','B','_','P','C','I','0','I','S','A','0'};
    const lib_u8 serial[] = {0x47,1,0xf8,3,0xf8,3,1,8,0x22,16,0,0x79,0};
    const lib_u8 parallel[] = {0x47,1,0x78,3,0x78,3,1,3,0x22,128,0,0x79,0};
    for (lib_u32 i = 0; i < 2u; ++i) {
        if (!(i ? config->lpt1 : config->com1)) continue;
        lib_test_assert(pos + 55u <= length && data[pos] == 0x10u && data[pos + 1] == 54u);
        lib_test_assert(!lib_memory_compare(data + pos + 2, path, sizeof(path)));
        const lib_u8 *device = data + pos + 16;
        lib_test_assert(device[0] == 0x5bu && device[1] == 0x82u && device[2] == 37u);
        lib_test_assert(!lib_memory_compare(device + 3, i ? "LPT1" : "COM1", 4u));
        lib_test_assert(!lib_memory_compare(device + 26, i ? parallel : serial, sizeof(serial)));
        pos += 55u;
    }
    if (config->kit) {
        lib_test_assert(pos + 97u <= length && data[pos] == 0x10u && data[pos + 1] == 0x40u && data[pos + 2] == 6u);
        lib_test_assert(!lib_memory_compare(data + pos + 3, path, sizeof(path)));
        lib_test_assert(!lib_memory_compare(data + pos + 21, "FDC0", 4u));
        pos += 97u;
    }
    lib_test_assert(pos == length);
}

static void dll_runos_test_integration_firmware_verify_acpi(x86_core_base_machine_context *core, lib_u32 ram,
    const dll_runos_firmware_acpi_config *config)
{
    static lib_u8 area[131072];
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xe0000u, area, sizeof(area)) == LIB_STATUS_OK);
    lib_u32 i = 0;
    while (i + 20u <= sizeof(area) && lib_memory_compare(area + i, "RSD PTR ", 8u)) i += 16u;
    lib_test_assert(i + 20u <= sizeof(area));
    dll_runos_test_integration_firmware_verify_sum(area + i, 20);
    lib_u8 data[1024];
    const lib_u32 root = dll_runos_test_integration_firmware_word32(area + i + 16);
    dll_runos_test_integration_firmware_table(core, root, "RSDT", data);
    const lib_u32 fixed = dll_runos_test_integration_firmware_word32(data + 36), apic = dll_runos_test_integration_firmware_word32(data + 40);
    dll_runos_test_integration_firmware_table(core, fixed, "FACP", data);
    lib_test_assert(dll_runos_test_integration_firmware_word32(data + 56) == DLL_RUNOS_BOARD_PM_BASE && data[46] == DLL_RUNOS_BOARD_SCI_IRQ);
    lib_test_assert(dll_runos_test_integration_firmware_word32(data + 4) == 116u && data[8] == 1u && dll_runos_test_integration_firmware_word32(data + 112) == 1u);
    const lib_u32 facs = dll_runos_test_integration_firmware_word32(data + 36), dsdt = dll_runos_test_integration_firmware_word32(data + 40);
    lib_test_assert(facs >= ram - 4096u && !(facs & 63u));
    lib_test_assert(x86_core_base_machine_memory_read(core, facs, data, 64u) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(data, "FACS", 4u) && dll_runos_test_integration_firmware_word32(data + 4) == 64u);
    dll_runos_test_integration_firmware_table(core, dsdt, "DSDT", data);
    lib_test_assert(!lib_memory_compare(data + 37, "_S5_", 4u) && data[45] == DLL_RUNOS_BOARD_S5_TYPE);
    dll_runos_test_integration_firmware_verify_pci_resources(data, config->pci_first);
    dll_runos_test_integration_firmware_verify_isa(data, config);
    const lib_u8 routing[] = {'_','P','R','T',0x12,62,5,0x12,11,4,
        0x0c,255,255,3,0,0,0,0x0a,DLL_RUNOS_BOARD_DISPLAY_IRQ,
        0x12,11,4,0x0c,255,255,5,0,0,0,0x0a,DLL_RUNOS_BOARD_USB_IRQ,
        0x12,11,4,0x0c,255,255,6,0,0,0,0x0a,DLL_RUNOS_BOARD_SCSI_IRQ,
        0x12,11,4,0x0c,255,255,8,0,0,0,0x0a,DLL_RUNOS_BOARD_NET_IRQ,
        0x12,11,4,0x0c,255,255,9,0,0,0,0x0a,DLL_RUNOS_BOARD_NET_IRQ};
    lib_u32 at = 36;
    while (at + sizeof(routing) <= dll_runos_test_integration_firmware_word32(data + 4) &&
        lib_memory_compare(data + at, routing, sizeof(routing))) ++at;
    lib_test_assert(at + sizeof(routing) <= dll_runos_test_integration_firmware_word32(data + 4));
    dll_runos_test_integration_firmware_table(core, apic, "APIC", data);
    lib_test_assert(dll_runos_test_integration_firmware_word32(data + 36) == 0xfee00000u && dll_runos_test_integration_firmware_word32(data + 40) == 1u &&
        dll_runos_test_integration_firmware_word32(data + 48) == 1u && dll_runos_test_integration_firmware_word32(data + 56) == 0xfec00000u);
    lib_test_assert(dll_runos_test_integration_firmware_word32(data + 68) == 2u && dll_runos_test_integration_firmware_word32(data + 78) == DLL_RUNOS_BOARD_SCI_IRQ &&
        data[82] == 15u);
}

int main(int argc, char **argv)
{
    (void)argv;
    dll_runos_board_power power = {0};
    const lib_bool acpi = argc >= 2, high = argc == 3;
    x86_core_base_machine_context *core;
    ibmpc_hardware_board_base_state *board;
    const dll_runos_board_calendar leap_day = {2024u, 2u, 29u, 5u, 17u, 36u, 48u};
    ibmpc_hardware_board_base_pic_irq_source *optical_irq = LIB_NULL;
    const lib_u32 ram = high ? 0xe0000000u : acpi ? 0x40000000u : 0x80000000u;
    const lib_u8 *font;
    lib_test_assert(dll_runos_firmware_prepare(&font) == LIB_STATUS_OK && font);
    lib_test_assert(dll_runos_board_pc_create(&core, &board, LIB_NULL, 0u, ram, &leap_day, font,
        acpi ? &power : LIB_NULL, &optical_irq) == LIB_STATUS_OK);
    lib_test_assert(optical_irq && !ibmpc_hardware_board_base_pic_irq_source_is_asserted(optical_irq));
    lib_u8 rtc[14], cmos[114];
    lib_test_assert(ibmpc_hardware_board_base_capture_rtc(board, rtc, sizeof(rtc)) == LIB_STATUS_OK);
    lib_test_assert(rtc[0] == 0x48u && rtc[2] == 0x36u && rtc[4] == 0x17u);
    lib_test_assert(rtc[6] == 5u && rtc[7] == 0x29u && rtc[8] == 2u && rtc[9] == 0x24u);
    lib_test_assert(ibmpc_hardware_board_base_capture_cmos(board, cmos, sizeof(cmos)) == LIB_STATUS_OK);
    lib_size actual;
    lib_test_assert(x86_core_base_machine_get_memory_bytes(core, &actual) == LIB_STATUS_OK && actual == ram);
    lib_test_assert(cmos[0x34u - 0x0eu] == 0u && cmos[0x35u - 0x0eu] == (high ? 0xdfu : acpi ? 0x3fu : 0x7fu));
    lib_test_assert(cmos[0x32u - 0x0eu] == 0x20u);
    lib_test_assert(dll_runos_test_integration_firmware_serial_install(core) == LIB_STATUS_OK);
    const dll_runos_firmware_acpi_config config = {
        .pci_first = high ? 0xe0000000u : 0x80000000u, .com1 = LIB_TRUE
    };
    if (acpi) {
        lib_u8 data[1024];
        for (lib_u32 mask = 0; mask < 8u; ++mask) {
            const dll_runos_firmware_acpi_config devices = {
                .pci_first = config.pci_first, .com1 = (mask & 1u) != 0, .lpt1 = (mask & 2u) != 0, .kit = (mask & 4u) != 0
            };
            const lib_u32 length = dll_runos_firmware_acpi_dsdt(data, sizeof(data), &devices);
            lib_test_assert(length >= 36u && dll_runos_test_integration_firmware_word32(data + 4) == length);
            dll_runos_test_integration_firmware_verify_isa(data, &devices);
        }
    }
    lib_test_assert(dll_runos_firmware_install(core, LIB_TRUE, acpi ? &config : LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(dll_runos_firmware_fwcfg_add_file("genroms/memory.bin", memory_rom, sizeof(memory_rom))
        == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(core) == LIB_STATUS_OK);
    for (lib_u32 i = 0; i < 2u; ++i) {
        dll_runos_test_integration_firmware_boot(core, acpi, high);
        if (acpi) dll_runos_test_integration_firmware_verify_acpi(core, ram, &config);
    }
    lib_test_assert(x86_core_base_machine_destroy(core) == LIB_STATUS_OK);
    dll_runos_test_integration_firmware_serial_destroy();
    return 0;
}
