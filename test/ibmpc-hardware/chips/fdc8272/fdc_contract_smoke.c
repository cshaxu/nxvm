#include "lib/types/memory_interface.h"
#include "fixture.h"
#include "lib/types/file_interface.h"
#include "ibmpc-hardware/chips/fdc8272/fdc.h"

static lib_bool ibmpc_hardware_test_chips_fdc8272_command_grammar(ibmpc_hardware_chips_fdc8272_model model)
{
    static const struct { lib_u8 command, flags, length; } forms[] = {
        {0x03u, 0u, 3u}, {0x04u, 0u, 2u}, {0x07u, 0u, 2u},
        {0x08u, 0u, 1u}, {0x0fu, 0u, 3u}, {0x0au, 0x40u, 2u},
        {0x05u, 0xc0u, 9u}, {0x06u, 0xe0u, 9u},
        {0x09u, 0xc0u, 9u}, {0x0cu, 0xe0u, 9u},
        {0x11u, 0xe0u, 9u}, {0x19u, 0xe0u, 9u},
        {0x1du, 0xe0u, 9u}, {0x0du, 0x40u, 6u}, {0x02u, 0x60u, 9u}
    };
    lib_bool failed = LIB_FALSE;

    for (lib_u16 code = 0u; code < 256u; ++code) {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.model = model};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.step_denominator = 1u};
        lib_u8 length = 1u, result = 0u;
        lib_bool valid = LIB_FALSE;
        for (lib_size row = 0u; row < sizeof(forms) / sizeof(forms[0]); ++row) {
            if ((code & (lib_u8)~forms[row].flags) == forms[row].command) {
                length = forms[row].length;
                valid = LIB_TRUE;
                break;
            }
        }
        if (model == IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR &&
            (code == 0x12u || code == 0x14u || code == 0x94u)) {
            valid = LIB_TRUE;
            length = code == 0x12u ? 2u : 1u;
        }
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return LIB_FALSE;
        ibmpc_hardware_chips_fdc8272_write_data(state.chip, (lib_u8)code);
        failed |= state.chip->data.command_length != length;
        if (!valid) {
            ibmpc_hardware_test_chips_fdc8272_advance(&state);
            failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, &result, 1u) || result != 0x80u ||
                state.irq || state.drq || state.track_queries != 0u || state.read_count != 0u;
        } else if (length > 1u) {
            failed |= state.chip->data.phase != IBMPC_HARDWARE_CHIPS_FDC8272_PHASE_COMMAND ||
                state.chip->data.command_index != 1u ||
                ibmpc_hardware_chips_fdc8272_read_status(state.chip) != 0x90u;
        }
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
        if (failed) {
            lib_c_fprintf(lib_c_stderr, "FDC command grammar failed byte=%02x length=%u valid=%u\n",
                code, length, (lib_u32)valid);
            return LIB_FALSE;
        }
    }
    return !failed;
}

static lib_bool ibmpc_hardware_test_chips_fdc8272_enhanced_configuration(void)
{
    ibmpc_hardware_test_chips_fdc8272_fixture state = {.model = IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR};
    const ibmpc_hardware_chips_fdc8272_timing timing = {.step_denominator = 1u};
    lib_bool failed = LIB_FALSE;
    lib_u8 result;
    if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return LIB_FALSE;
    for (lib_u16 parameter = 0u; parameter < 256u; ++parameter) {
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {0x12u, 0xbfu}, 2u);
        ibmpc_hardware_chips_fdc8272_write_data(state.chip, 0x12u);
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= ibmpc_hardware_chips_fdc8272_read_status(state.chip) != 0x90u ||
            state.chip->data.perpendicular != 0x3fu;
        result = 0xa5u;
        ibmpc_hardware_chips_fdc8272_read_data(state.chip, &result);
        failed |= result != 0xa5u;
        ibmpc_hardware_chips_fdc8272_write_data(state.chip, (lib_u8)parameter);
        ibmpc_hardware_test_chips_fdc8272_advance(&state);
        failed |= ibmpc_hardware_chips_fdc8272_read_status(state.chip) != 0x80u ||
            state.chip->data.perpendicular !=
                ((parameter & 0x80u ? parameter & 0x3cu : 0x3cu) | (parameter & 3u)) ||
            state.irq || state.drq || state.track_queries != 0u;
    }
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {0x94u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, &result, 1u) || result != 0x10u ||
        !state.chip->data.locked;
    ibmpc_hardware_chips_fdc8272_set_reset(state.chip, LIB_FALSE);
    ibmpc_hardware_chips_fdc8272_set_reset(state.chip, LIB_TRUE);
    failed |= state.chip->data.perpendicular != 0x3cu || !state.chip->data.locked;
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {0x14u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, &result, 1u) || result != 0u ||
        state.chip->data.locked;
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {0x94u}, 1u);
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, &result, 1u) || result != 0x10u;
    ibmpc_hardware_chips_fdc8272_reset(state.chip);
    failed |= state.chip->data.perpendicular != 0u || state.chip->data.locked;
    ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    state.model = (ibmpc_hardware_chips_fdc8272_model)2u;
    failed |= ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_INVALID_ARGUMENT ||
        state.chip != LIB_NULL;
    return !failed;
}

static lib_bool ibmpc_hardware_test_chips_fdc8272_recording_boundary(void)
{
    static const lib_u8 commands[] = {0x42u, 0x45u, 0x46u, 0x49u, 0x4cu,
        0x51u, 0x59u, 0x5du};
    lib_bool failed = LIB_FALSE;
    for (lib_size row = 0u; row < sizeof(commands); ++row) {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 2u, .step_numerator = 1u, .step_denominator = 1u, .fm_byte_ticks = 1u, .mfm_byte_ticks = 1u};
        lib_u8 command[] = {commands[row], 0u, 0u, 0u, 1u, 2u,
            commands[row] == 0x42u ? 3u : 1u, 0x1bu, 1u};
        lib_u8 result[7] = {0};
        const lib_u16 count = commands[row] == 0x42u ? 1536u : 512u;
        const lib_bool read = commands[row] == 0x42u || commands[row] == 0x46u ||
            commands[row] == 0x4cu;
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return LIB_FALSE;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {3u, 0xf0u, 0u}, 3u);
        lib_memory_set(state.bytes, 0xa5u, sizeof(state.bytes));
        state.deleted[0] = commands[row] == 0x4cu;
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, command, sizeof(command));
        state.channel_unreadable = LIB_TRUE;
        for (lib_u16 index = 0u; index < count; ++index) {
            lib_u8 byte = 0xa5u;
            failed |= !state.drq;
            if (read) ibmpc_hardware_chips_fdc8272_dma_read(state.chip, &byte);
            else ibmpc_hardware_chips_fdc8272_dma_write(state.chip, byte);
            failed |= byte != 0xa5u;
            if (index + 1u != count) ibmpc_hardware_test_chips_fdc8272_advance(&state);
        }
        ibmpc_hardware_chips_fdc8272_terminal_count(state.chip);
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) || result[1] != 0u;
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, command, sizeof(command));
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) || result[1] != 4u;
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    }
    {
        ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
        const ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 2u, .step_numerator = 1u, .step_denominator = 1u, .fm_byte_ticks = 1u, .mfm_byte_ticks = 1u};
        const lib_u8 command[] = {0x4du, 0u, 2u, 1u, 0x1bu, 0xa5u};
        const lib_u8 header[] = {0u, 0u, 1u, 2u};
        lib_u8 result[7] = {0};
        if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return LIB_FALSE;
        ibmpc_hardware_test_chips_fdc8272_fixture_arm(&state);
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, command, sizeof(command));
        failed |= state.track_queries != 1u;
        state.channel_unreadable = LIB_TRUE;
        for (lib_size index = 0u; index < sizeof(header); ++index) {
            failed |= !state.drq;
            ibmpc_hardware_chips_fdc8272_dma_write(state.chip, header[index]);
            if (index + 1u != sizeof(header)) ibmpc_hardware_test_chips_fdc8272_advance(&state);
        }
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) || result[1] != 0u;
        for (lib_size index = 0u; index < 512u; ++index) failed |= state.bytes[index] != 0xa5u;
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, command, sizeof(command));
        failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) || result[1] != 4u;
        ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    }
    return !failed;
}

int main(void)
{
    ibmpc_hardware_test_chips_fdc8272_fixture state = {.present = LIB_TRUE, .ready_mask = 0x0fu};
    ibmpc_hardware_chips_fdc8272_timing timing = {.reset_ticks = 2u, .step_numerator = 1u, .step_denominator = 1u, .fm_byte_ticks = 1u, .mfm_byte_ticks = 1u};
    ibmpc_hardware_chips_fdc8272_observation observation;
    lib_u8 result[7] = {0};
    lib_u64 due;
    lib_i32 failed = !ibmpc_hardware_test_chips_fdc8272_recording_boundary();
    failed |= !ibmpc_hardware_test_chips_fdc8272_command_grammar(IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_8272A);
    failed |= !ibmpc_hardware_test_chips_fdc8272_command_grammar(IBMPC_HARDWARE_CHIPS_FDC8272_MODEL_SMC_FDC37C665IR);
    failed |= !ibmpc_hardware_test_chips_fdc8272_enhanced_configuration();
    if (ibmpc_hardware_test_chips_fdc8272_fixture_create(&state, &timing) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_chips_fdc8272_set_reset(state.chip, LIB_TRUE);
    failed |= ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_OK || due != 2u;
    ibmpc_hardware_test_chips_fdc8272_advance(&state);
    failed |= state.irq;
    ibmpc_hardware_test_chips_fdc8272_advance(&state);
    failed |= !state.irq;
    for (lib_u8 unit = 0u; unit < 4u; ++unit) {
        ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {8u}, 1u);
        ibmpc_hardware_chips_fdc8272_read_data(state.chip, &result[0]);
        ibmpc_hardware_chips_fdc8272_read_data(state.chip, &result[1]);
        failed |= result[0] != (0xc0u | unit) || result[1] != 0u;
    }
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {3u, 0xf0u, 0u}, 3u);
    lib_memory_set(state.bytes, 0xa5u, sizeof(state.bytes));
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {0x46u, 0u, 0u, 0u, 1u, 2u, 1u, 0x1bu, 0xffu}, 9u);
    for (lib_u16 index = 0u; index < 512u; ++index) {
        lib_u8 byte = 0u;
        /* Channel qualification belongs to command entry. A changed input
         * must not replace the accepted per-byte record-bounds contract. */
        if (index == 1u) state.channel_unreadable = LIB_TRUE;
        failed |= !state.drq;
        ibmpc_hardware_chips_fdc8272_dma_read(state.chip, &byte);
        failed |= byte != 0xa5u;
        if (index != 511u) ibmpc_hardware_test_chips_fdc8272_advance(&state);
    }
    ibmpc_hardware_chips_fdc8272_terminal_count(state.chip);
    ibmpc_hardware_test_chips_fdc8272_advance(&state);
    for (lib_u8 index = 0u; index < 7u; ++index) ibmpc_hardware_chips_fdc8272_read_data(state.chip, &result[index]);
    failed |= result[0] != 0u || result[1] != 0u || state.drq || state.irq || state.terminals != 1u;
    due = LIB_UINT64_MAX;
    failed |= ibmpc_hardware_chips_fdc8272_next_due_tick(state.chip, &due) != LIB_STATUS_INVALID_STATE ||
        due != LIB_UINT64_MAX;
    /* The next command must still qualify the changed recording channel. */
    state.track_queries = 0u;
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {0x4au, 0u}, 2u);
    failed |= state.track_queries != 1u;
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) || result[1] != 4u;
    state.channel_unreadable = LIB_FALSE;
    state.track_queries = 0u;
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {0x4au, 0u}, 2u);
    failed |= state.track_queries != 1u;
    failed |= !ibmpc_hardware_test_chips_fdc8272_fixture_result(&state, result, 7u) || result[1] != 0u;
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {0x0fu, 2u, 3u}, 3u);
    for (lib_u8 index = 0u; index < 3u; ++index) ibmpc_hardware_test_chips_fdc8272_advance(&state);
    ibmpc_hardware_test_chips_fdc8272_fixture_command(&state, (lib_u8[]) {8u}, 1u);
    ibmpc_hardware_chips_fdc8272_read_data(state.chip, &result[0]);
    ibmpc_hardware_chips_fdc8272_read_data(state.chip, &result[1]);
    failed |= result[0] != 0x22u || result[1] != 3u || state.cylinder[2] != 3u || state.cylinder[0] != 0u;
    failed |= ibmpc_hardware_chips_fdc8272_capture(state.chip, &observation) != LIB_STATUS_OK;
    failed |= observation.pcn[2] != 3u || observation.pcn[0] != 0u;
    /* The copied diagnostic cannot become a second controller-state owner. */
    observation.pcn[2] = 99u;
    failed |= ibmpc_hardware_chips_fdc8272_capture(state.chip, &observation) != LIB_STATUS_OK;
    failed |= observation.pcn[2] != 3u;
    ibmpc_hardware_chips_fdc8272_advance_at(state.chip, 10000u);
    ibmpc_hardware_chips_fdc8272_set_reset(state.chip, LIB_FALSE);
    ibmpc_hardware_chips_fdc8272_set_reset(state.chip, LIB_TRUE);
    failed |= ibmpc_hardware_chips_fdc8272_capture(state.chip, &observation) != LIB_STATUS_OK ||
        observation.elapsed_ticks != 10000u;
    ibmpc_hardware_chips_fdc8272_reset(state.chip);
    failed |= ibmpc_hardware_chips_fdc8272_capture(state.chip, &observation) != LIB_STATUS_OK ||
        observation.elapsed_ticks != 0u;
    ibmpc_hardware_chips_fdc8272_advance_at(state.chip, 1u);
    failed |= ibmpc_hardware_chips_fdc8272_capture(state.chip, &observation) != LIB_STATUS_OK ||
        observation.elapsed_ticks != 1u;
    failed |= state.irq || state.drq || state.cylinder[2] != 3u;
    ibmpc_hardware_chips_fdc8272_destroy(state.chip);
    return failed != 0;
}
