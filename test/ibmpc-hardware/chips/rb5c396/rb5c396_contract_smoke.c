#include "lib/types/test_interface.h"
#include "ibmpc-hardware/chips/rb5c396/rb5c396_interface.h"

static lib_status ibmpc_hardware_test_chips_rb5c396_select_register(ibmpc_hardware_chips_rb5c396_device *chip, lib_u8 index)
{
    return ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_INDEX_PORT, index);
}

static lib_bool ibmpc_hardware_test_chips_rb5c396_write_register(ibmpc_hardware_chips_rb5c396_device *chip, lib_u8 index, lib_u8 value)
{
    return ibmpc_hardware_test_chips_rb5c396_select_register(chip, index) == LIB_STATUS_OK &&
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, value) == LIB_STATUS_OK;
}

static lib_bool ibmpc_hardware_test_chips_rb5c396_memory_windows(void)
{
    ibmpc_hardware_chips_rb5c396_device *chip = LIB_NULL;
    ibmpc_hardware_chips_rb5c396_memory_mapping mapping;
    lib_bool failed = ibmpc_hardware_chips_rb5c396_create(&chip) != LIB_STATUS_OK;
    if (failed) return LIB_FALSE;
    for (lib_u8 slot = 0u; slot < IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT; ++slot) {
        for (lib_u8 window = 0u; window < IBMPC_HARDWARE_CHIPS_RB5C396_MEMORY_WINDOW_COUNT; ++window) {
            const lib_u8 bank = (lib_u8)(slot << 6u);
            const lib_u8 base = (lib_u8)(bank + 0x10u + window * 8u);
            failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x06u), 0u) ||
                ibmpc_hardware_chips_rb5c396_decode_memory(chip, slot, window, 0xd0000u, &mapping) !=
                    LIB_STATUS_UNSUPPORTED ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, base, 0xd0u) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 1u), 0xc0u) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 2u), 0xdfu) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 3u), 0xc0u) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 4u), 0x30u) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 5u), 0xffu) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x06u), (lib_u8)(1u << window));
            failed |= ibmpc_hardware_chips_rb5c396_decode_memory(chip, slot, window, 0xd0000u, &mapping) !=
                    LIB_STATUS_OK || mapping.card_address != 0u ||
                mapping.contiguous_bytes != 0x10000u || !mapping.attribute ||
                !mapping.write_protected || !mapping.data_16bit || !mapping.zero_wait ||
                mapping.wait_states != 3u ||
                ibmpc_hardware_chips_rb5c396_decode_memory(chip, slot, window, 0xdffffu, &mapping) !=
                    LIB_STATUS_OK || mapping.card_address != 0xffffu ||
                mapping.contiguous_bytes != 1u ||
                ibmpc_hardware_chips_rb5c396_decode_memory(chip, slot, window, 0xe0000u, &mapping) !=
                    LIB_STATUS_UNSUPPORTED ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 4u), 0x2fu) ||
                ibmpc_hardware_chips_rb5c396_decode_memory(chip, slot, window, 0xd0000u, &mapping) !=
                    LIB_STATUS_OK || mapping.card_address != 0x03fff000u ||
                mapping.contiguous_bytes != 0x1000u;
        }
    }
    failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 0x06u, 1u) ||
        !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 0x10u, 0xd0u) || !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 0x12u, 0xcfu) ||
        ibmpc_hardware_chips_rb5c396_decode_memory(chip, 0u, 0u, 0xd0000u, &mapping) !=
            LIB_STATUS_UNSUPPORTED ||
        !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 0x10u, 0u) || !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 0x12u, 0x0fu) ||
        ibmpc_hardware_chips_rb5c396_decode_memory(chip, 0u, 0u, 0u, &mapping) !=
            LIB_STATUS_UNSUPPORTED;
    ibmpc_hardware_chips_rb5c396_reset(chip);
    failed |= ibmpc_hardware_chips_rb5c396_decode_memory(chip, 0u, 0u, 0xd0000u, &mapping) !=
            LIB_STATUS_UNSUPPORTED ||
        ibmpc_hardware_chips_rb5c396_decode_memory(chip, 2u, 0u, 0xd0000u, &mapping) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_chips_rb5c396_decode_memory(chip, 0u, 5u, 0xd0000u, &mapping) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_chips_rb5c396_decode_memory(chip, 0u, 0u, 0xd0000u, LIB_NULL) !=
            LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_chips_rb5c396_destroy(chip);
    return !failed;
}

static lib_bool ibmpc_hardware_test_chips_rb5c396_socket_status_changes(void)
{
    ibmpc_hardware_chips_rb5c396_device *chip = LIB_NULL;
    ibmpc_hardware_chips_rb5c396_slot_inputs input = {.card_present = LIB_TRUE,
        .battery_detect_1 = LIB_TRUE, .battery_detect_2 = LIB_TRUE};
    lib_u8 value, irq;
    lib_bool failed = ibmpc_hardware_chips_rb5c396_create(&chip) != LIB_STATUS_OK;
    if (failed) return LIB_FALSE;
    for (lib_u8 slot = 0u; slot < IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT; ++slot) {
        const lib_u8 bank = (lib_u8)(slot << 6u);
        input = (ibmpc_hardware_chips_rb5c396_slot_inputs){.card_present = LIB_TRUE,
            .battery_detect_1 = LIB_TRUE, .battery_detect_2 = LIB_TRUE};
        failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 5u), 0x57u) ||
            ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_test_chips_rb5c396_select_register(chip, (lib_u8)(bank + 4u)) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 8u;
        input.ready = LIB_TRUE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 5u ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 4u ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 0u;
        input.battery_detect_2 = LIB_FALSE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 5u ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 2u ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 0u;
        input.battery_detect_1 = LIB_FALSE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 5u ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 1u ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 0u;
        input.battery_detect_1 = LIB_TRUE;
        input.battery_detect_2 = LIB_TRUE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK;
        input.battery_detect_1 = LIB_FALSE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 5u;
        failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 3u), 0x20u);
        failed |= ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 0u;
        input.ready = LIB_FALSE;
        input.battery_detect_1 = LIB_TRUE;
        input.battery_detect_2 = LIB_TRUE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK;
        input.ready = LIB_TRUE;
        input.battery_detect_2 = LIB_FALSE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_test_chips_rb5c396_select_register(chip, (lib_u8)(bank + 4u)) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 0u ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &irq) != LIB_STATUS_OK || irq != 0u;
    }
    ibmpc_hardware_chips_rb5c396_reset(chip);
    input = (ibmpc_hardware_chips_rb5c396_slot_inputs){.card_present = LIB_TRUE,
        .battery_detect_1 = LIB_TRUE, .battery_detect_2 = LIB_TRUE};
    failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &input) != LIB_STATUS_OK ||
        !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 0x1eu, 4u);
    input.ready = LIB_TRUE;
    failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &input) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 4u ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 4u ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 0u;
    ibmpc_hardware_chips_rb5c396_reset(chip);
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 0u;
    ibmpc_hardware_chips_rb5c396_destroy(chip);
    return !failed;
}

static lib_bool ibmpc_hardware_test_chips_rb5c396_io_signals(void)
{
    ibmpc_hardware_chips_rb5c396_device *chip = LIB_NULL;
    ibmpc_hardware_chips_rb5c396_slot_inputs input;
    lib_u8 status_irq, io_irq, value;
    lib_bool failed = ibmpc_hardware_chips_rb5c396_create(&chip) != LIB_STATUS_OK;
    if (failed) return LIB_FALSE;
    for (lib_u8 slot = 0u; slot < IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT; ++slot) {
        const lib_u8 bank = (lib_u8)(slot << 6u);
        input = (ibmpc_hardware_chips_rb5c396_slot_inputs){.card_present = LIB_TRUE,
            .io_irq_asserted = LIB_TRUE, .io_status_asserted = LIB_TRUE};
        failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 3u), 0x65u) ||
            !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 5u), 0xa1u) ||
            ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &status_irq) != LIB_STATUS_OK || status_irq != 10u ||
            ibmpc_hardware_chips_rb5c396_io_irq(chip, slot, &io_irq) != LIB_STATUS_OK || io_irq != 5u ||
            ibmpc_hardware_test_chips_rb5c396_select_register(chip, (lib_u8)(bank + 1u)) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 0x0cu ||
            ibmpc_hardware_test_chips_rb5c396_select_register(chip, (lib_u8)(bank + 4u)) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 9u ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &status_irq) != LIB_STATUS_OK || status_irq != 0u ||
            ibmpc_hardware_chips_rb5c396_io_irq(chip, slot, &io_irq) != LIB_STATUS_OK || io_irq != 5u;
        input.io_irq_asserted = LIB_FALSE;
        input.io_status_asserted = LIB_FALSE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_io_irq(chip, slot, &io_irq) != LIB_STATUS_OK || io_irq != 0u ||
            ibmpc_hardware_test_chips_rb5c396_select_register(chip, (lib_u8)(bank + 1u)) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 0x2du ||
            !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 3u), 0xe5u);
        input.io_status_asserted = LIB_TRUE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_status_irq(chip, slot, &status_irq) != LIB_STATUS_OK || status_irq != 0u ||
            ibmpc_hardware_test_chips_rb5c396_select_register(chip, (lib_u8)(bank + 4u)) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 0u;
    }
    ibmpc_hardware_chips_rb5c396_reset(chip);
    failed |= ibmpc_hardware_chips_rb5c396_io_irq(chip, 0u, &io_irq) != LIB_STATUS_OK || io_irq != 0u ||
        ibmpc_hardware_chips_rb5c396_io_irq(chip, 2u, &io_irq) != LIB_STATUS_INVALID_ARGUMENT;
    input = (ibmpc_hardware_chips_rb5c396_slot_inputs){.io_status_asserted = LIB_TRUE};
    failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 3u, 0x65u) || !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 5u, 0xa1u) ||
        ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &input) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 0x21u ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK;
    input.card_present = LIB_TRUE;
    failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &input) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &status_irq) != LIB_STATUS_OK || status_irq != 10u ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 9u;
    ibmpc_hardware_chips_rb5c396_destroy(chip);
    return !failed;
}

static lib_bool ibmpc_hardware_test_chips_rb5c396_io_windows(void)
{
    ibmpc_hardware_chips_rb5c396_device *chip = LIB_NULL;
    ibmpc_hardware_chips_rb5c396_io_mapping mapping;
    lib_u8 value;
    lib_bool failed = ibmpc_hardware_chips_rb5c396_create(&chip) != LIB_STATUS_OK;
    if (failed) return LIB_FALSE;
    for (lib_u8 slot = 0u; slot < IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT; ++slot) {
        for (lib_u8 window = 0u; window < IBMPC_HARDWARE_CHIPS_RB5C396_IO_WINDOW_COUNT; ++window) {
            const lib_u8 bank = (lib_u8)(slot << 6u);
            const lib_u8 base = (lib_u8)(bank + 0x08u + window * 4u);
            const lib_u8 offset = (lib_u8)(bank + 0x36u + window * 2u);
            failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x06u), 0u) ||
                ibmpc_hardware_chips_rb5c396_decode_io(chip, slot, window, 0x0200u, &mapping) !=
                    LIB_STATUS_UNSUPPORTED ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, base, 0u) || !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 1u), 2u) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 2u), 0x0fu) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(base + 3u), 2u) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, offset, 0xffu) ||
                ibmpc_hardware_test_chips_rb5c396_select_register(chip, offset) != LIB_STATUS_OK ||
                ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK || value != 0xfeu ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(offset + 1u), 0xfdu) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x07u), 0xffu) ||
                !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x06u), (lib_u8)(0x40u << window));
            failed |= ibmpc_hardware_chips_rb5c396_decode_io(chip, slot, window, 0x0200u, &mapping) != LIB_STATUS_OK ||
                mapping.card_port != 0xfffeu || mapping.contiguous_bytes != 2u ||
                !mapping.data_16bit || !mapping.card_io16 || !mapping.zero_wait || !mapping.wait_state ||
                ibmpc_hardware_chips_rb5c396_decode_io(chip, slot, window, 0x0202u, &mapping) != LIB_STATUS_OK ||
                mapping.card_port != 0u || mapping.contiguous_bytes != 14u ||
                ibmpc_hardware_chips_rb5c396_decode_io(chip, slot, window, 0x0210u, &mapping) != LIB_STATUS_UNSUPPORTED;
        }
    }
    failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 0x4eu, 0xffu) || !ibmpc_hardware_test_chips_rb5c396_write_register(chip, 0x4fu, 1u) ||
        ibmpc_hardware_chips_rb5c396_decode_io(chip, 1u, 1u, 0x0200u, &mapping) != LIB_STATUS_UNSUPPORTED ||
        ibmpc_hardware_chips_rb5c396_decode_io(chip, 2u, 0u, 0u, &mapping) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_chips_rb5c396_decode_io(chip, 0u, 2u, 0u, &mapping) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_chips_rb5c396_decode_io(chip, 0u, 0u, 0u, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_chips_rb5c396_reset(chip);
    failed |= ibmpc_hardware_chips_rb5c396_decode_io(chip, 1u, 1u, 0x0200u, &mapping) != LIB_STATUS_UNSUPPORTED;
    ibmpc_hardware_chips_rb5c396_destroy(chip);
    return !failed;
}

static lib_bool ibmpc_hardware_test_chips_rb5c396_resume_output(void)
{
    ibmpc_hardware_chips_rb5c396_device *chip = LIB_NULL;
    ibmpc_hardware_chips_rb5c396_slot_inputs input = {0};
    lib_u8 value;
    lib_bool failed = ibmpc_hardware_chips_rb5c396_resume_output(LIB_NULL) ||
        ibmpc_hardware_chips_rb5c396_create(&chip) != LIB_STATUS_OK;
    if (failed) return LIB_FALSE;
    for (lib_u8 slot = 0u; slot < IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT; ++slot) {
        const lib_u8 bank = (lib_u8)(slot << 6u);
        ibmpc_hardware_chips_rb5c396_reset(chip);
        input = (ibmpc_hardware_chips_rb5c396_slot_inputs){0};
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x05u), 0x08u) ||
            !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x16u), 0x10u) ||
            ibmpc_hardware_chips_rb5c396_resume_output(chip);
        input.card_present = LIB_TRUE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            !ibmpc_hardware_chips_rb5c396_resume_output(chip) ||
            ibmpc_hardware_test_chips_rb5c396_select_register(chip, (lib_u8)(bank + 0x04u)) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_resume_output(chip);
        input.io_status_asserted = LIB_TRUE;
        failed |= !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x03u), 0xa0u) ||
            ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            !ibmpc_hardware_chips_rb5c396_resume_output(chip) ||
            !ibmpc_hardware_test_chips_rb5c396_write_register(chip, (lib_u8)(bank + 0x03u), 0x20u) ||
            ibmpc_hardware_chips_rb5c396_resume_output(chip);
        input.card_present = LIB_FALSE;
        failed |= ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, slot, &input) != LIB_STATUS_OK ||
            ibmpc_hardware_test_chips_rb5c396_select_register(chip, (lib_u8)(bank + 0x04u)) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK;
    }
    ibmpc_hardware_chips_rb5c396_destroy(chip);
    return !failed;
}

int main(void)
{
    ibmpc_hardware_chips_rb5c396_device *chip = LIB_NULL;
    const ibmpc_hardware_chips_rb5c396_slot_inputs present = {
        .card_present = LIB_TRUE, .ready = LIB_TRUE};
    const ibmpc_hardware_chips_rb5c396_slot_inputs absent = {0};
    lib_u8 value = 0u;
    lib_u8 irq = 0u;
    lib_bool failed = LIB_FALSE;

    failed |= ibmpc_hardware_chips_rb5c396_create(LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_chips_rb5c396_create(&chip) != LIB_STATUS_OK || chip == LIB_NULL ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_INDEX_PORT, &value) != LIB_STATUS_OK ||
        value != 0u || ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != IBMPC_HARDWARE_CHIPS_RB5C396_IDENTIFICATION_VALUE ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x3au) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != IBMPC_HARDWARE_CHIPS_RB5C396_CHIP_IDENTIFICATION_VALUE ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x40u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != IBMPC_HARDWARE_CHIPS_RB5C396_IDENTIFICATION_VALUE ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x7au) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != IBMPC_HARDWARE_CHIPS_RB5C396_CHIP_IDENTIFICATION_VALUE ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x80u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0xffu;
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x3fu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0xffu || ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x55u) !=
            LIB_STATUS_OK || ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x7cu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0xffu || ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x55u) !=
            LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, IBMPC_HARDWARE_CHIPS_RB5C396_INTERFACE_STATUS_REGISTER) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0u || ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &present) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0x2cu || ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 2u, &present) !=
            LIB_STATUS_INVALID_ARGUMENT;
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, 2u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x10u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, IBMPC_HARDWARE_CHIPS_RB5C396_INTERFACE_STATUS_REGISTER) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0x6cu;
    /* Insertion latches independently per slot; the default read acknowledges. */
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x04u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0x0cu || ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) !=
            LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x44u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0u;
    /* A pending detect change is delivered only through an enabled valid IRQ. */
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x05u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x58u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &absent) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &irq) != LIB_STATUS_OK || irq != 5u ||
        ibmpc_hardware_chips_rb5c396_status_irq(chip, 1u, &irq) != LIB_STATUS_OK || irq != 0u ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x68u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &irq) != LIB_STATUS_OK || irq != 0u ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0xa8u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &irq) != LIB_STATUS_OK || irq != 10u ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x16u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x10u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &irq) != LIB_STATUS_OK || irq != 0u ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &irq) != LIB_STATUS_OK || irq != 10u ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x03u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x10u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &irq) != LIB_STATUS_OK || irq != 0u ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x04u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0x08u || ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &irq) != LIB_STATUS_OK ||
        irq != 0u || ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x16u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x20u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0u || ibmpc_hardware_chips_rb5c396_status_irq(chip, 0u, &irq) != LIB_STATUS_OK ||
        irq != 10u || ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x04u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0x08u || ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &present) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK;
    /* Global control aliases across sockets; explicit acknowledge writes one. */
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x5eu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x04u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x1eu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0x04u || ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &absent) !=
            LIB_STATUS_OK || ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x04u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0x08u || ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) !=
            LIB_STATUS_OK || value != 0x08u ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x08u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0u || ibmpc_hardware_chips_rb5c396_set_slot_inputs(chip, 0u, &present) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x18u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0x5au) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0x5au || ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x58u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0u || ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0xa5u) !=
            LIB_STATUS_OK || ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) !=
            LIB_STATUS_OK || value != 0xa5u;
    failed |= ibmpc_hardware_test_chips_rb5c396_select_register(chip, IBMPC_HARDWARE_CHIPS_RB5C396_IDENTIFICATION_REGISTER) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_write(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != IBMPC_HARDWARE_CHIPS_RB5C396_IDENTIFICATION_VALUE ||
        ibmpc_hardware_chips_rb5c396_read(chip, 0x03e2u, &value) != LIB_STATUS_UNSUPPORTED ||
        ibmpc_hardware_chips_rb5c396_write(chip, 0x03e2u, 0u) != LIB_STATUS_UNSUPPORTED;
    ibmpc_hardware_chips_rb5c396_reset(chip);
    failed |= ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_INDEX_PORT, &value) != LIB_STATUS_OK ||
        value != 0u || ibmpc_hardware_test_chips_rb5c396_select_register(chip, 0x18u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != 0u || ibmpc_hardware_test_chips_rb5c396_select_register(chip, IBMPC_HARDWARE_CHIPS_RB5C396_INTERFACE_STATUS_REGISTER) !=
            LIB_STATUS_OK || ibmpc_hardware_chips_rb5c396_read(chip, IBMPC_HARDWARE_CHIPS_RB5C396_DATA_PORT, &value) !=
            LIB_STATUS_OK || value != 0x2cu;
    ibmpc_hardware_chips_rb5c396_destroy(chip);
    return failed || !ibmpc_hardware_test_chips_rb5c396_memory_windows() || !ibmpc_hardware_test_chips_rb5c396_io_windows() || !ibmpc_hardware_test_chips_rb5c396_socket_status_changes() ||
        !ibmpc_hardware_test_chips_rb5c396_io_signals() || !ibmpc_hardware_test_chips_rb5c396_resume_output() ? 1 : 0;
}
