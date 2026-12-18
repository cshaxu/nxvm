#include "board/pc_interface.h"
#include "firmware/firmware_interface.h"
#include "firmware/fwcfg_interface.h"
#include "lib/types/test_interface.h"
#include "serial.h"
#include "memory_rom.h"

static void boot(x86_core_machine *core)
{
    runos_serial_reset();
    lib_test_assert(x86_core_machine_reset(core) == LIB_STATUS_OK);
    const x86_core_machine_run_budget budget = {.ticks = 1000000u};
    for (lib_u32 i = 0; i < 200000u; ++i) {
        x86_core_machine_run_result result;
        lib_test_assert(x86_core_machine_run(core, budget, &result) == LIB_STATUS_OK);
        if (result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            if (runos_serial_complete()) return;
            lib_u8 advanced;
            lib_test_assert(x86_core_machine_advance_to_next_deadline(core, &advanced) == LIB_STATUS_OK);
        } else {
            lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_BUDGET);
        }
    }
    lib_test_assert(0 && "firmware did not reach idle");
}

int main(void)
{
    x86_core_machine *core;
    x86_nxvm_board_state *board;
    const runos_calendar leap_day = {2024u, 2u, 29u, 5u, 17u, 36u, 48u};
    lib_test_assert(runos_pc_create(&core, &board, LIB_NULL, 0u, &leap_day) == LIB_STATUS_OK);
    lib_u8 rtc[14], cmos[114];
    lib_test_assert(x86_nxvm_board_capture_rtc(board, rtc, sizeof(rtc)) == LIB_STATUS_OK);
    lib_test_assert(rtc[0] == 0x48u && rtc[2] == 0x36u && rtc[4] == 0x17u);
    lib_test_assert(rtc[6] == 5u && rtc[7] == 0x29u && rtc[8] == 2u && rtc[9] == 0x24u);
    lib_test_assert(x86_nxvm_board_capture_cmos(board, cmos, sizeof(cmos)) == LIB_STATUS_OK);
    lib_test_assert(cmos[0x32u - 0x0eu] == 0x20u);
    lib_test_assert(runos_serial_install(core) == LIB_STATUS_OK);
    lib_test_assert(runos_firmware_install(core, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(runos_fwcfg_add_file("genroms/memory.bin", memory_rom, sizeof(memory_rom))
        == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_freeze_execution_providers(core) == LIB_STATUS_OK);
    boot(core);
    boot(core);
    lib_test_assert(x86_core_machine_destroy(core) == LIB_STATUS_OK);
    runos_serial_destroy();
    return 0;
}
