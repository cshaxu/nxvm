#include "nxvm-hardware/chips/pic8259/pic8259_interface.h"

static void nxvm_hardware_test_chips_pic8259_program(nxvm_hardware_chips_pic8259_device *pic, lib_u8 vector, lib_u8 cascade, lib_u8 mode)
{
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x11u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, vector);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, cascade);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, mode);
}

static lib_u8 nxvm_hardware_test_chips_pic8259_read(nxvm_hardware_chips_pic8259_device *pic, lib_u8 command)
{
    lib_u8 value = 0xffu;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, command);
    nxvm_hardware_chips_pic8259_read_register(pic, 0u, &value);
    return value;
}

static lib_bool nxvm_hardware_test_chips_pic8259_single_chip(void)
{
    nxvm_hardware_chips_pic8259_device *pic = LIB_NULL;
    nxvm_hardware_chips_pic8259_request request;
    lib_u32 timing[8] = { 0u, 3u };
    lib_u64 ticks = 99u;
    lib_bool failed = LIB_FALSE;
    if (nxvm_hardware_chips_pic8259_create(LIB_TRUE, &pic) != LIB_STATUS_OK) return LIB_TRUE;
    nxvm_hardware_test_chips_pic8259_program(pic, 0x20u, 0u, 1u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 0x22u, 0u);
    nxvm_hardware_chips_pic8259_register_state registers = {0u, 0xa5u, 0u};
    failed |= nxvm_hardware_chips_pic8259_capture_registers(LIB_NULL, &registers) != LIB_STATUS_INVALID_ARGUMENT || registers.imr != 0xa5u;
    failed |= nxvm_hardware_chips_pic8259_capture_registers(pic, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= nxvm_hardware_chips_pic8259_capture_registers(pic, &registers) != LIB_STATUS_OK ||
        registers.irr != 0x22u || registers.imr != 0u || registers.isr != 0u;
    registers.irr = 0u; /* Mutating the copied snapshot cannot mask chip requests. */
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_OK;
    failed |= request.vector != 0x21u || request.cascade;
    request = nxvm_hardware_chips_pic8259_acknowledge(pic);
    failed |= request.vector != 0x21u || nxvm_hardware_test_chips_pic8259_read(pic, 0x0bu) != 2u;
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    failed |= nxvm_hardware_test_chips_pic8259_read(pic, 0x0cu) != 0x85u;
    failed |= nxvm_hardware_test_chips_pic8259_read(pic, 0x0bu) != 0x20u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x27u;

    nxvm_hardware_chips_pic8259_set_irq_timing(pic, timing);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 2u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 2u, 0u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    failed |= nxvm_hardware_chips_pic8259_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != 3u;
    nxvm_hardware_chips_pic8259_advance(pic, 2u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_pic8259_advance(pic, 1u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_OK;
    failed |= request.vector != 0x21u;

    timing[1] = LIB_UINT32_MAX;
    nxvm_hardware_chips_pic8259_set_irq_timing(pic, timing);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 2u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != LIB_UINT32_MAX;
    nxvm_hardware_chips_pic8259_advance(pic, LIB_UINT32_MAX - 1u);
    failed |= nxvm_hardware_chips_pic8259_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != 1u;
    nxvm_hardware_chips_pic8259_advance(pic, (lib_u64)LIB_UINT32_MAX + 1u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_OK || request.vector != 0x21u;
    nxvm_hardware_chips_pic8259_reset(pic);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0u;
    failed |= nxvm_hardware_chips_pic8259_ticks_until_event(pic, &ticks) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_pic8259_destroy(pic);
    return failed;
}

static lib_bool nxvm_hardware_test_chips_pic8259_cascade(void)
{
    nxvm_hardware_chips_pic8259_device *master = LIB_NULL;
    nxvm_hardware_chips_pic8259_device *slave = LIB_NULL;
    nxvm_hardware_chips_pic8259_request request;
    lib_u8 address = 0xffu;
    lib_bool failed = LIB_FALSE;
    if (nxvm_hardware_chips_pic8259_create(LIB_TRUE, &master) != LIB_STATUS_OK) return LIB_TRUE;
    if (nxvm_hardware_chips_pic8259_create(LIB_FALSE, &slave) != LIB_STATUS_OK) {
        nxvm_hardware_chips_pic8259_destroy(master);
        return LIB_TRUE;
    }
    nxvm_hardware_test_chips_pic8259_program(master, 8u, 4u, 0x11u);
    nxvm_hardware_test_chips_pic8259_program(slave, 0x70u, 2u, 1u);
    failed |= !nxvm_hardware_chips_pic8259_cascade_address(slave, &address) || address != 2u;
    /* Slave ICW3 is an identity, not the master's bitmask of attached chips. */
    nxvm_hardware_chips_pic8259_set_inputs(slave, 0u, 2u, 0u);
    failed |= nxvm_hardware_chips_pic8259_select(slave, &request) != LIB_STATUS_OK;
    failed |= request.vector != 0x71u || request.cascade;
    nxvm_hardware_chips_pic8259_set_inputs(master, 0u, 0u, 4u);
    request = nxvm_hardware_chips_pic8259_acknowledge(master);
    failed |= !request.cascade || request.line != 2u;
    failed |= nxvm_hardware_chips_pic8259_acknowledge(slave).vector != 0x71u;
    nxvm_hardware_chips_pic8259_set_inputs(slave, 0u, 1u, 0u);
    nxvm_hardware_chips_pic8259_set_inputs(master, 0u, 0u, 4u);
    /* SFNM permits a higher-priority slave request through its in-service line. */
    failed |= nxvm_hardware_chips_pic8259_select(master, &request) != LIB_STATUS_OK || !request.cascade;
    /* Poll acknowledges the same eligible SFNM line as the INT path. */
    failed |= nxvm_hardware_test_chips_pic8259_read(master, 0x0cu) != 0x82u;
    failed |= nxvm_hardware_test_chips_pic8259_read(slave, 0x0cu) != 0x80u;
    nxvm_hardware_chips_pic8259_set_inputs(master, 0u, 0u, 0u);
    failed |= nxvm_hardware_chips_pic8259_select(master, &request) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_pic8259_destroy(slave);
    nxvm_hardware_chips_pic8259_destroy(master);
    return failed;
}

static lib_bool nxvm_hardware_test_chips_pic8259_initialization_and_level(void)
{
    nxvm_hardware_chips_pic8259_device *pic = LIB_NULL;
    nxvm_hardware_chips_pic8259_request request = {0u, 0xa5u, LIB_FALSE};
    lib_u32 timing[8] = {0u, 3u};
    lib_u64 ticks = 0u;
    lib_bool failed = LIB_FALSE;
    if (nxvm_hardware_chips_pic8259_create(LIB_FALSE, &pic) != LIB_STATUS_OK) return LIB_TRUE;
    nxvm_hardware_test_chips_pic8259_program(pic, 0x20u, 0u, 1u);
    nxvm_hardware_chips_pic8259_set_irq_timing(pic, timing);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 2u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 2u, 0u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != 3u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x11u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 2u, 0u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    failed |= request.vector != 0xa5u;
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0x20u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 1u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 2u, 0u);
    failed |= nxvm_hardware_chips_pic8259_ticks_until_event(pic, &ticks) != LIB_STATUS_INVALID_STATE;
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x21u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 2u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 2u, 0u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != 3u;

    for (lib_u8 mode = 1u; mode <= 3u; mode += 2u) {
        nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x1bu);
        nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0x20u);
        nxvm_hardware_chips_pic8259_write_register(pic, 1u, mode);
        nxvm_hardware_chips_pic8259_set_inputs(pic, 8u, 8u, 0u);
        failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x23u;
        if (mode == 1u) {
            failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
            nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
        }
        /* A held level needs no second input update after EOI/AEOI. */
        failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_OK;
        failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x23u;
        nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 0u, 0u);
        if (mode == 1u) nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
        failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    }
    nxvm_hardware_chips_pic8259_destroy(pic);
    return failed;
}

static lib_bool nxvm_hardware_test_chips_pic8259_edge_input_lifetime(void)
{
    nxvm_hardware_chips_pic8259_device *pic = LIB_NULL;
    nxvm_hardware_chips_pic8259_request request = {0};
    nxvm_hardware_chips_pic8259_register_state registers = {0};
    lib_bool failed = LIB_FALSE;
    if (nxvm_hardware_chips_pic8259_create(LIB_TRUE, &pic) != LIB_STATUS_OK) return LIB_TRUE;
    nxvm_hardware_test_chips_pic8259_program(pic, 0x20u, 0u, 1u);

    /* A masked request is observable while the line is high, but a falling
     * line before acknowledgement cannot become a later IRQ0. */
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 1u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 1u, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_capture_registers(pic, &registers) != LIB_STATUS_OK || registers.irr != 1u;
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 0u, 0u);
    failed |= nxvm_hardware_chips_pic8259_capture_registers(pic, &registers) != LIB_STATUS_OK || registers.irr != 0u;
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x27u;

    /* If the CPU has seen an eligible request but the line drops before
     * acknowledgement, its subsequent acknowledge receives default IRQ7. */
    nxvm_hardware_chips_pic8259_set_inputs(pic, 1u, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_OK || request.vector != 0x20u;
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 0u, 0u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x27u;

    /* A held request remains eligible after unmask; after acknowledgement
     * and EOI, a new low-to-high transition is a new request. */
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 1u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 1u, 1u, 0u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_OK || request.vector != 0x20u;
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x20u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, 0u, 0u);
    nxvm_hardware_chips_pic8259_set_inputs(pic, 1u, 1u, 0u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x20u;
    nxvm_hardware_chips_pic8259_destroy(pic);
    return failed;
}

/* Every IRQ can start a delay after an idle advance. */
static lib_bool nxvm_hardware_test_chips_pic8259_idle_then_delayed_unmask(void)
{
    lib_bool failed = LIB_FALSE;

    for (lib_u8 id = 0u; id < 8u; ++id) {
        nxvm_hardware_chips_pic8259_device *pic = LIB_NULL;
        nxvm_hardware_chips_pic8259_request request;
        lib_u32 timing[8] = {0u};
        const lib_u8 bit = (lib_u8)(1u << id);

        if (nxvm_hardware_chips_pic8259_create(LIB_TRUE, &pic) != LIB_STATUS_OK) return LIB_TRUE;
        nxvm_hardware_test_chips_pic8259_program(pic, 0x20u, 0u, 1u);
        nxvm_hardware_chips_pic8259_advance(pic, 100u);
        timing[id] = 3u;
        nxvm_hardware_chips_pic8259_set_irq_timing(pic, timing);
        nxvm_hardware_chips_pic8259_write_register(pic, 1u, bit);
        nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, bit, 0u);
        nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0u);
        failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
        nxvm_hardware_chips_pic8259_advance(pic, 2u);
        failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_INVALID_STATE;
        nxvm_hardware_chips_pic8259_advance(pic, 1u);
        failed |= nxvm_hardware_chips_pic8259_select(pic, &request) != LIB_STATUS_OK ||
            request.vector != (lib_u8)(0x20u + id);
        nxvm_hardware_chips_pic8259_destroy(pic);
    }
    return failed;
}

int main(void)
{
    return nxvm_hardware_test_chips_pic8259_single_chip() | nxvm_hardware_test_chips_pic8259_cascade() | nxvm_hardware_test_chips_pic8259_initialization_and_level() |
        nxvm_hardware_test_chips_pic8259_edge_input_lifetime() | nxvm_hardware_test_chips_pic8259_idle_then_delayed_unmask();
}
