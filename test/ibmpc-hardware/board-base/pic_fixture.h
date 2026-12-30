#include "lib/types/test_interface.h"
#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_PIC_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_PIC_FIXTURE_H
#include "ibmpc-hardware/board-base/pic_bus_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(id) (1u << (id))
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(id) (1u << (id))
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_OCW1_IMR(id) (1u << (id))
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW1_SNGL 0x02u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW1_IC4 0x01u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW3_S(id) (1u << (id))
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_POLL_I 0x80u

static inline lib_bool ibmpc_hardware_test_board_base_pic_bit_is_set(lib_u32 value, lib_u32 mask)
{
    return (value & mask) != 0u;
}

static inline lib_u32 ibmpc_hardware_test_board_base_pic_port_read(x86_core_base_machine_context *machine, lib_u16 port)
{
    lib_u32 value;
    if (x86_core_base_machine_bus_read(machine, port, &value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return value;
}

static inline void ibmpc_hardware_test_board_base_pic_port_write(x86_core_base_machine_context *machine, lib_u16 port,
    lib_u32 value)
{
    if (x86_core_base_machine_bus_write(machine, port, value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

static inline void ibmpc_hardware_test_board_base_pic_bind_source(ibmpc_hardware_board_base_pic_irq_source **out_source,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave, lib_u8 irq)
{
    if (ibmpc_hardware_board_base_pic_irq_source_bind(out_source, master, slave, irq) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

/* CPU fixtures program a single-controller vector instead of altering ICW2
 * behind the chip's back. This is setup, before any request is raised. */
static inline void ibmpc_hardware_test_board_base_pic_program_vector(ibmpc_hardware_board_base_pic_bus *bus, lib_u8 vector)
{
    if (ibmpc_hardware_board_base_pic_write_register(bus, 0u, 0x13u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_pic_write_register(bus, 1u, vector) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_pic_write_register(bus, 1u, 1u) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

/* Copied register observation; guest poll reads still use the Core bus. */
static inline lib_u8 ibmpc_hardware_test_board_base_pic_read(ibmpc_hardware_board_base_pic_bus *bus, lib_u8 selector)
{
    ibmpc_hardware_chips_pic8259_register_state state = {0};
    if (ibmpc_hardware_board_base_pic_capture_registers(bus, &state) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return selector == 1u ? state.imr : (selector == 0x0bu ? state.isr : state.irr);
}

/* Verify the route by its resolved line, not an attachment's private irq field. */
static inline lib_bool ibmpc_hardware_test_board_base_pic_source_route(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave, ibmpc_hardware_board_base_pic_irq_source *source, lib_u8 irq)
{
    ibmpc_hardware_chips_pic8259_register_state state = {0};
    ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    ibmpc_hardware_board_base_pic_reset(master, slave);
    ibmpc_hardware_test_board_base_pic_program_vector(master, 8u);
    ibmpc_hardware_test_board_base_pic_program_vector(slave, 0x70u);
    ibmpc_hardware_board_base_pic_irq_source_assert(source);
    if (ibmpc_hardware_board_base_pic_capture_registers(irq < 8u ? master : slave,
            &state) != LIB_STATUS_OK) lib_test_assert(LIB_FALSE);
    ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    ibmpc_hardware_board_base_pic_reset(master, slave);
    return source != LIB_NULL && state.irr == (lib_u8)(1u << (irq & 7u));
}
#endif
