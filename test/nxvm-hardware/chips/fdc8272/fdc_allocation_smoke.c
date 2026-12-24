#include "lib/types/memory_interface.h"
#include "fixture.h"
#include "../support/allocation_interface.h"

/* Owner-local failure injection, no allocator seam in the product contract. */
#define lib_allocate_zero nxvm_hardware_test_chips_support_chip_test_allocate
#define lib_release nxvm_hardware_test_chips_support_chip_test_release
#include "nxvm-hardware/chips/fdc8272/fdc.c"
#undef lib_allocate_zero
#undef lib_release

int main(void)
{
    nxvm_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
    nxvm_hardware_chips_fdc8272_timing timing = {.reset_ticks = 0u, .step_numerator = 1u, .step_denominator = 1u, .fm_byte_ticks = 1u, .mfm_byte_ticks = 1u};

    for (lib_u8 retry = 0u; retry < 3u; ++retry) {
        nxvm_hardware_test_chips_support_fail_allocation = LIB_TRUE;
        attempts = 0u;
        state.chip = (nxvm_hardware_chips_fdc8272_device *)&state;
        lib_test_assert(nxvm_hardware_test_chips_fdc8272_fixture_create(&state, &timing) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(state.chip == LIB_NULL && attempts == 1u && nxvm_hardware_test_chips_support_live_allocations == 0u);
        lib_test_assert(!state.irq && !state.drq);

        nxvm_hardware_test_chips_support_fail_allocation = LIB_FALSE;
        timing.step_denominator = 0u;
        lib_test_assert(nxvm_hardware_test_chips_fdc8272_fixture_create(&state, &timing) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(state.chip == LIB_NULL && nxvm_hardware_test_chips_support_live_allocations == 0u);
        timing.step_denominator = 1u;
        lib_test_assert(nxvm_hardware_test_chips_fdc8272_fixture_create(&state, &timing) == LIB_STATUS_OK);
        lib_test_assert(state.chip != LIB_NULL && nxvm_hardware_test_chips_support_live_allocations == 1u);
        nxvm_hardware_chips_fdc8272_set_reset(state.chip, LIB_TRUE);
        nxvm_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){0x03u, 0xf0u, 0u}, 3u);
        nxvm_hardware_test_chips_fdc8272_fixture_command(&state, (const lib_u8[]){0x46u, 0u, 0u, 0u, 1u, 2u, 1u, 0u, 0u}, 9u);
        lib_test_assert(state.drq);
        nxvm_hardware_chips_fdc8272_destroy(state.chip);
        state.chip = LIB_NULL;
        lib_test_assert(nxvm_hardware_test_chips_support_live_allocations == 0u && !state.irq && !state.drq);
    }
    nxvm_hardware_chips_fdc8272_destroy(LIB_NULL);
    return 0;
}
