#include "lib/types/test_interface.h"
#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_FDC_FIXTURE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_FDC_FIXTURE_H
#include "nxvm-hardware/board-base/fdc.h"
#include "fdc_values.h"

static inline void nxvm_hardware_test_board_base_fdc_port_write(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 value)
{
    if (x86_core_base_machine_bus_write(machine, port, value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

static inline lib_u32 nxvm_hardware_test_board_base_fdc_port_read(x86_core_base_machine_context *machine, lib_u16 port)
{
    lib_u32 value;
    if (x86_core_base_machine_bus_read(machine, port, &value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return value;
}

static inline lib_bool nxvm_hardware_test_board_base_fdc_advance_due(nxvm_hardware_board_base_fdc *fdc)
{
    lib_u64 due;
    if (nxvm_hardware_board_base_fdc_next_due_tick(fdc, &due) != LIB_STATUS_OK) return LIB_FALSE;
    nxvm_hardware_board_base_fdc_advance_at(fdc, due);
    return LIB_TRUE;
}

static inline lib_bool nxvm_hardware_test_board_base_fdc_advance_ticks(nxvm_hardware_board_base_fdc *fdc, lib_u64 ticks)
{
    nxvm_hardware_chips_fdc8272_observation observation;
    if (nxvm_hardware_chips_fdc8272_capture(fdc->chip, &observation) != LIB_STATUS_OK ||
        ticks > LIB_UINT64_MAX - observation.elapsed_ticks) return LIB_FALSE;
    nxvm_hardware_board_base_fdc_advance_at(fdc, observation.elapsed_ticks + ticks);
    return LIB_TRUE;
}

static inline void nxvm_hardware_test_board_base_fdc_advance(nxvm_hardware_board_base_fdc *fdc)
{
    if (!nxvm_hardware_test_board_base_fdc_advance_ticks(fdc, 1u)) lib_test_assert(LIB_FALSE);
}

static inline lib_bool nxvm_hardware_test_board_base_fdc_finish_seeks(nxvm_hardware_board_base_fdc *fdc)
{
    /* Bound the fixture, not the chip: four recalibrations need at most
     * 4*77 step events. Other fixtures may use individual deadlines instead. */
    for (lib_u32 event = 0u; event < 1024u; ++event) {
        if ((nxvm_hardware_chips_fdc8272_read_status(fdc->chip) & 0x0fu) == 0u) return LIB_TRUE;
        if (!nxvm_hardware_test_board_base_fdc_advance_due(fdc)) return LIB_FALSE;
    }
    return LIB_FALSE;
}

static inline lib_bool nxvm_hardware_test_board_base_fdc_finish_command_wait(nxvm_hardware_board_base_fdc *fdc)
{
    /* One active load plus at most four retained unload deadlines. Do not
     * service data bytes: a ready RQM/DRQ ends this command-entry wait. */
    for (lib_u8 event = 0u; event < NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT + 2u; ++event) {
        nxvm_hardware_chips_fdc8272_observation observation;
        lib_u64 due;
        if (nxvm_hardware_chips_fdc8272_capture(fdc->chip, &observation) != LIB_STATUS_OK) return LIB_FALSE;
        if ((observation.msr & 0xf0u) != 0x10u || observation.drq) return LIB_TRUE;
        if (nxvm_hardware_board_base_fdc_next_due_tick(fdc, &due) != LIB_STATUS_OK ||
            due <= observation.elapsed_ticks) return LIB_TRUE;
        if (event == NXVM_HARDWARE_CHIPS_FDC8272_DRIVE_COUNT + 1u) return LIB_FALSE;
        nxvm_hardware_board_base_fdc_advance_at(fdc, due);
    }
    return LIB_FALSE;
}

static inline lib_bool nxvm_hardware_test_board_base_fdc_interrupt_matches(const nxvm_hardware_board_base_fdc *fdc,
    lib_bool asserted)
{
    nxvm_hardware_chips_fdc8272_observation observation;
    return nxvm_hardware_chips_fdc8272_capture(fdc->chip, &observation) == LIB_STATUS_OK &&
        observation.interrupt_pending == asserted &&
        nxvm_hardware_board_base_pic_irq_source_is_asserted(fdc->connect.irq_source) == asserted;
}
#endif
