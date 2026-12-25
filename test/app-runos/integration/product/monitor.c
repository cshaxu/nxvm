#include "lib/types/file_interface.h"
#include "machine/probe_interface.h"
#include "board/boot_interface.h"
#include "firmware/firmware_interface.h"

lib_status app_runos_firmware_install(x86_core_base_machine_context *core, lib_bool trace, lib_bool acpi, lib_bool kit,
    const app_runos_board_boot_targets *targets)
{
    (void)trace;
    (void)kit;
    (void)targets;
    if (!acpi) return LIB_STATUS_UNSUPPORTED;
    return app_runos_machine_map_probe(core, app_runos_board_boot);
}

lib_status app_runos_firmware_report(x86_core_base_machine_context *core, lib_u64 ticks)
{
    lib_u32 counters[9];
    lib_status status = x86_core_base_machine_memory_read(core, APP_RUNOS_BOARD_BOOT_IRQ0, counters, sizeof(counters));
    if (status != LIB_STATUS_OK) return status;
    lib_c_printf("IRQ0=%u IRQ8=%u CMOS=%04X\n",
        counters[0], counters[2], counters[1] & 0xffffu);
    lib_c_printf("A20=%04X IRQ1=%u IRQ12=%u keys=%08X mouse=%08X\n",
        counters[3] & 0xffffu, counters[4], counters[5], counters[6], counters[7]);
    lib_c_printf("DMA=%04X TC=%u\n", counters[8] & 0xffffu, (counters[8] >> 17) & 1u);
    if (ticks) lib_c_printf("PIT %.1f Hz | RTC %.1f Hz\n",
        counters[0] * 1e9 / ticks, counters[2] * 1e9 / ticks);
    return LIB_STATUS_OK;
}

/* The diskless IRQ probe has no VGA option ROM or display frames. */
const lib_u8 *app_runos_firmware_vga_font16(void)
{
    return LIB_NULL;
}
