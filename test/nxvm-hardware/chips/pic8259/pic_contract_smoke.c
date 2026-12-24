#include "nxvm-hardware/chips/pic8259/pic8259_interface.h"

static void program(x86_pic *pic, lib_u8 vector, lib_u8 cascade, lib_u8 mode)
{
    x86_pic_write_register(pic, 0u, 0x11u);
    x86_pic_write_register(pic, 1u, vector);
    x86_pic_write_register(pic, 1u, cascade);
    x86_pic_write_register(pic, 1u, mode);
}

static lib_u8 read(x86_pic *pic, lib_u8 command)
{
    lib_u8 value = 0xffu;
    x86_pic_write_register(pic, 0u, command);
    x86_pic_read_register(pic, 0u, &value);
    return value;
}

static lib_bool single_chip(void)
{
    x86_pic *pic = LIB_NULL;
    x86_pic_request request;
    lib_u32 timing[8] = { 0u, 3u };
    lib_u64 ticks = 99u;
    lib_bool failed = LIB_FALSE;
    if (x86_pic_create(LIB_TRUE, &pic) != LIB_STATUS_OK) return LIB_TRUE;
    program(pic, 0x20u, 0u, 1u);
    x86_pic_set_inputs(pic, 0u, 0x22u, 0u);
    x86_pic_register_state registers = {0u, 0xa5u, 0u};
    failed |= x86_pic_capture_registers(LIB_NULL, &registers) != LIB_STATUS_INVALID_ARGUMENT || registers.imr != 0xa5u;
    failed |= x86_pic_capture_registers(pic, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= x86_pic_capture_registers(pic, &registers) != LIB_STATUS_OK ||
        registers.irr != 0x22u || registers.imr != 0u || registers.isr != 0u;
    registers.irr = 0u; /* Mutating the copied snapshot cannot mask chip requests. */
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_OK;
    failed |= request.vector != 0x21u || request.cascade;
    request = x86_pic_acknowledge(pic);
    failed |= request.vector != 0x21u || read(pic, 0x0bu) != 2u;
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    x86_pic_write_register(pic, 0u, 0x20u);
    failed |= read(pic, 0x0cu) != 0x85u;
    failed |= read(pic, 0x0bu) != 0x20u;
    x86_pic_write_register(pic, 0u, 0x20u);
    failed |= x86_pic_acknowledge(pic).vector != 0x27u;

    x86_pic_set_irq_timing(pic, timing);
    x86_pic_write_register(pic, 1u, 2u);
    x86_pic_set_inputs(pic, 0u, 2u, 0u);
    x86_pic_write_register(pic, 1u, 0u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    failed |= x86_pic_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != 3u;
    x86_pic_advance(pic, 2u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    x86_pic_advance(pic, 1u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_OK;
    failed |= request.vector != 0x21u;

    timing[1] = LIB_UINT32_MAX;
    x86_pic_set_irq_timing(pic, timing);
    x86_pic_write_register(pic, 1u, 2u);
    x86_pic_write_register(pic, 1u, 0u);
    failed |= x86_pic_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != LIB_UINT32_MAX;
    x86_pic_advance(pic, LIB_UINT32_MAX - 1u);
    failed |= x86_pic_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != 1u;
    x86_pic_advance(pic, (lib_u64)LIB_UINT32_MAX + 1u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_OK || request.vector != 0x21u;
    x86_pic_reset(pic);
    failed |= x86_pic_acknowledge(pic).vector != 0u;
    failed |= x86_pic_ticks_until_event(pic, &ticks) != LIB_STATUS_INVALID_STATE;
    x86_pic_destroy(pic);
    return failed;
}

static lib_bool cascade(void)
{
    x86_pic *master = LIB_NULL;
    x86_pic *slave = LIB_NULL;
    x86_pic_request request;
    lib_u8 address = 0xffu;
    lib_bool failed = LIB_FALSE;
    if (x86_pic_create(LIB_TRUE, &master) != LIB_STATUS_OK) return LIB_TRUE;
    if (x86_pic_create(LIB_FALSE, &slave) != LIB_STATUS_OK) {
        x86_pic_destroy(master);
        return LIB_TRUE;
    }
    program(master, 8u, 4u, 0x11u);
    program(slave, 0x70u, 2u, 1u);
    failed |= !x86_pic_cascade_address(slave, &address) || address != 2u;
    /* Slave ICW3 is an identity, not the master's bitmask of attached chips. */
    x86_pic_set_inputs(slave, 0u, 2u, 0u);
    failed |= x86_pic_select(slave, &request) != LIB_STATUS_OK;
    failed |= request.vector != 0x71u || request.cascade;
    x86_pic_set_inputs(master, 0u, 0u, 4u);
    request = x86_pic_acknowledge(master);
    failed |= !request.cascade || request.line != 2u;
    failed |= x86_pic_acknowledge(slave).vector != 0x71u;
    x86_pic_set_inputs(slave, 0u, 1u, 0u);
    x86_pic_set_inputs(master, 0u, 0u, 4u);
    /* SFNM permits a higher-priority slave request through its in-service line. */
    failed |= x86_pic_select(master, &request) != LIB_STATUS_OK || !request.cascade;
    /* Poll acknowledges the same eligible SFNM line as the INT path. */
    failed |= read(master, 0x0cu) != 0x82u;
    failed |= read(slave, 0x0cu) != 0x80u;
    x86_pic_set_inputs(master, 0u, 0u, 0u);
    failed |= x86_pic_select(master, &request) != LIB_STATUS_INVALID_STATE;
    x86_pic_destroy(slave);
    x86_pic_destroy(master);
    return failed;
}

static lib_bool initialization_and_level(void)
{
    x86_pic *pic = LIB_NULL;
    x86_pic_request request = {0u, 0xa5u, LIB_FALSE};
    lib_u32 timing[8] = {0u, 3u};
    lib_u64 ticks = 0u;
    lib_bool failed = LIB_FALSE;
    if (x86_pic_create(LIB_FALSE, &pic) != LIB_STATUS_OK) return LIB_TRUE;
    program(pic, 0x20u, 0u, 1u);
    x86_pic_set_irq_timing(pic, timing);
    x86_pic_write_register(pic, 1u, 2u);
    x86_pic_set_inputs(pic, 0u, 2u, 0u);
    x86_pic_write_register(pic, 1u, 0u);
    failed |= x86_pic_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != 3u;
    x86_pic_write_register(pic, 0u, 0x11u);
    x86_pic_set_inputs(pic, 0u, 2u, 0u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    failed |= request.vector != 0xa5u;
    x86_pic_write_register(pic, 1u, 0x20u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    x86_pic_write_register(pic, 1u, 0u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    x86_pic_write_register(pic, 1u, 1u);
    x86_pic_set_inputs(pic, 0u, 2u, 0u);
    failed |= x86_pic_ticks_until_event(pic, &ticks) != LIB_STATUS_INVALID_STATE;
    failed |= x86_pic_acknowledge(pic).vector != 0x21u;
    x86_pic_write_register(pic, 0u, 0x20u);
    x86_pic_write_register(pic, 1u, 2u);
    x86_pic_set_inputs(pic, 0u, 2u, 0u);
    x86_pic_write_register(pic, 1u, 0u);
    failed |= x86_pic_ticks_until_event(pic, &ticks) != LIB_STATUS_OK || ticks != 3u;

    for (lib_u8 mode = 1u; mode <= 3u; mode += 2u) {
        x86_pic_write_register(pic, 0u, 0x1bu);
        x86_pic_write_register(pic, 1u, 0x20u);
        x86_pic_write_register(pic, 1u, mode);
        x86_pic_set_inputs(pic, 8u, 8u, 0u);
        failed |= x86_pic_acknowledge(pic).vector != 0x23u;
        if (mode == 1u) {
            failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
            x86_pic_write_register(pic, 0u, 0x20u);
        }
        /* A held level needs no second input update after EOI/AEOI. */
        failed |= x86_pic_select(pic, &request) != LIB_STATUS_OK;
        failed |= x86_pic_acknowledge(pic).vector != 0x23u;
        x86_pic_set_inputs(pic, 0u, 0u, 0u);
        if (mode == 1u) x86_pic_write_register(pic, 0u, 0x20u);
        failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    }
    x86_pic_destroy(pic);
    return failed;
}

static lib_bool edge_input_lifetime(void)
{
    x86_pic *pic = LIB_NULL;
    x86_pic_request request = {0};
    x86_pic_register_state registers = {0};
    lib_bool failed = LIB_FALSE;
    if (x86_pic_create(LIB_TRUE, &pic) != LIB_STATUS_OK) return LIB_TRUE;
    program(pic, 0x20u, 0u, 1u);

    /* A masked request is observable while the line is high, but a falling
     * line before acknowledgement cannot become a later IRQ0. */
    x86_pic_write_register(pic, 1u, 1u);
    x86_pic_set_inputs(pic, 1u, 1u, 0u);
    failed |= x86_pic_capture_registers(pic, &registers) != LIB_STATUS_OK || registers.irr != 1u;
    x86_pic_set_inputs(pic, 0u, 0u, 0u);
    failed |= x86_pic_capture_registers(pic, &registers) != LIB_STATUS_OK || registers.irr != 0u;
    x86_pic_write_register(pic, 1u, 0u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    failed |= x86_pic_acknowledge(pic).vector != 0x27u;

    /* If the CPU has seen an eligible request but the line drops before
     * acknowledgement, its subsequent acknowledge receives default IRQ7. */
    x86_pic_set_inputs(pic, 1u, 1u, 0u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_OK || request.vector != 0x20u;
    x86_pic_set_inputs(pic, 0u, 0u, 0u);
    failed |= x86_pic_acknowledge(pic).vector != 0x27u;

    /* A held request remains eligible after unmask; after acknowledgement
     * and EOI, a new low-to-high transition is a new request. */
    x86_pic_write_register(pic, 1u, 1u);
    x86_pic_set_inputs(pic, 1u, 1u, 0u);
    x86_pic_write_register(pic, 1u, 0u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_OK || request.vector != 0x20u;
    failed |= x86_pic_acknowledge(pic).vector != 0x20u;
    x86_pic_write_register(pic, 0u, 0x20u);
    failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
    x86_pic_set_inputs(pic, 0u, 0u, 0u);
    x86_pic_set_inputs(pic, 1u, 1u, 0u);
    failed |= x86_pic_acknowledge(pic).vector != 0x20u;
    x86_pic_destroy(pic);
    return failed;
}

/* Every IRQ can start a delay after an idle advance. */
static lib_bool idle_then_delayed_unmask(void)
{
    lib_bool failed = LIB_FALSE;

    for (lib_u8 id = 0u; id < 8u; ++id) {
        x86_pic *pic = LIB_NULL;
        x86_pic_request request;
        lib_u32 timing[8] = {0u};
        const lib_u8 bit = (lib_u8)(1u << id);

        if (x86_pic_create(LIB_TRUE, &pic) != LIB_STATUS_OK) return LIB_TRUE;
        program(pic, 0x20u, 0u, 1u);
        x86_pic_advance(pic, 100u);
        timing[id] = 3u;
        x86_pic_set_irq_timing(pic, timing);
        x86_pic_write_register(pic, 1u, bit);
        x86_pic_set_inputs(pic, 0u, bit, 0u);
        x86_pic_write_register(pic, 1u, 0u);
        failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
        x86_pic_advance(pic, 2u);
        failed |= x86_pic_select(pic, &request) != LIB_STATUS_INVALID_STATE;
        x86_pic_advance(pic, 1u);
        failed |= x86_pic_select(pic, &request) != LIB_STATUS_OK ||
            request.vector != (lib_u8)(0x20u + id);
        x86_pic_destroy(pic);
    }
    return failed;
}

int main(void)
{
    return single_chip() | cascade() | initialization_and_level() |
        edge_input_lifetime() | idle_then_delayed_unmask();
}
