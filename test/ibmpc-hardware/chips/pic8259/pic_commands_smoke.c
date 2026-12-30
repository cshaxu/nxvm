/* Moved from NXVM's command/priority corpus; private checks stay chip-local. */
#include "ibmpc-hardware/chips/pic8259/pic.h"

static ibmpc_hardware_chips_pic8259_device *ibmpc_hardware_test_chips_pic8259_initialize(lib_u8 mode)
{
    ibmpc_hardware_chips_pic8259_device *pic = LIB_NULL;
    if (ibmpc_hardware_chips_pic8259_create(LIB_TRUE, &pic) != LIB_STATUS_OK) return LIB_NULL;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x11u);
    ibmpc_hardware_chips_pic8259_write_register(pic, 1u, 0x08u);
    ibmpc_hardware_chips_pic8259_write_register(pic, 1u, 0x04u);
    ibmpc_hardware_chips_pic8259_write_register(pic, 1u, mode);
    return pic;
}
static void ibmpc_hardware_test_chips_pic8259_raise(ibmpc_hardware_chips_pic8259_device *pic, lib_u8 line)
{
    ibmpc_hardware_chips_pic8259_set_inputs(pic, 0u, (lib_u8)(1u << line), 0u);
}
static lib_bool ibmpc_hardware_test_chips_pic8259_pending(ibmpc_hardware_chips_pic8259_device *pic)
{
    ibmpc_hardware_chips_pic8259_request request;
    return ibmpc_hardware_chips_pic8259_select(pic, &request) == LIB_STATUS_OK;
}
static lib_u8 ibmpc_hardware_test_chips_pic8259_peek(ibmpc_hardware_chips_pic8259_device *pic)
{
    ibmpc_hardware_chips_pic8259_request request;
    return ibmpc_hardware_chips_pic8259_select(pic, &request) == LIB_STATUS_OK ? request.vector : 0u;
}
static lib_u8 ibmpc_hardware_test_chips_pic8259_read_command(ibmpc_hardware_chips_pic8259_device *pic)
{
    lib_u8 value = 0u;
    ibmpc_hardware_chips_pic8259_read_register(pic, 0u, &value);
    return value;
}

static lib_i32 ibmpc_hardware_test_chips_pic8259_command_priority_test_initialization_and_registers(void)
{
    ibmpc_hardware_chips_pic8259_device *pic = LIB_NULL;
    lib_i32 failed = 0;

    pic = ibmpc_hardware_test_chips_pic8259_initialize(0x01u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 5u);
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x0au);
    failed |= ibmpc_hardware_test_chips_pic8259_read_command(pic) != IBMPC_HARDWARE_CHIPS_PIC8259_IRR_IRQ(5u);
    failed |= !ibmpc_hardware_test_chips_pic8259_pending(pic);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0du;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x0bu);
    failed |= ibmpc_hardware_test_chips_pic8259_read_command(pic) != IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(5u);
    ibmpc_hardware_chips_pic8259_write_register(pic, 1u, IBMPC_HARDWARE_CHIPS_PIC8259_OCW1_IMR(1u));
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x11u);
    failed |= pic->data.irr != 0u || pic->data.imr != 0u ||
        pic->data.isr != 0u || pic->data.irx != 0u ||
        pic->data.icw2 != 0u || pic->data.icw3 != 0u ||
        pic->data.icw4 != 0u || pic->data.imr != 0u ||
        pic->data.ocw2 != 0u ||
        pic->data.ocw3 != IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_RR ||
        pic->data.status != IBMPC_HARDWARE_CHIPS_PIC8259_ICW2;
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0u ||
        pic->data.isr != 0u;
    ibmpc_hardware_chips_pic8259_destroy(pic);

    pic = ibmpc_hardware_test_chips_pic8259_initialize(0x01u);
    failed |= ibmpc_hardware_test_chips_pic8259_pending(pic) ||
        ibmpc_hardware_test_chips_pic8259_peek(pic) != 0u ||
        ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0fu ||
        pic->data.irr != 0u || pic->data.isr != 0u;
    ibmpc_hardware_chips_pic8259_destroy(pic);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_pic8259_command_priority_test_eoi_and_rotation(void)
{
    ibmpc_hardware_chips_pic8259_device *pic = LIB_NULL;
    lib_i32 failed = 0;

    pic = ibmpc_hardware_test_chips_pic8259_initialize(0x01u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 3u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 5u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0bu;
    failed |= ibmpc_hardware_test_chips_pic8259_pending(pic);
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x63u);
    failed |= pic->data.isr != 0u;
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0du;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);

    ibmpc_hardware_chips_pic8259_destroy(pic);
    pic = ibmpc_hardware_test_chips_pic8259_initialize(0x01u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 0u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 3u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x08u;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0xa0u);
    failed |= pic->data.irx != 1u || pic->data.isr != 0u;
    ibmpc_hardware_test_chips_pic8259_raise(pic, 0u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0bu;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x08u;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    ibmpc_hardware_chips_pic8259_destroy(pic);

    pic = ibmpc_hardware_test_chips_pic8259_initialize(0x01u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 5u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0du;
    ibmpc_hardware_test_chips_pic8259_raise(pic, 3u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0bu;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0xe5u);
    failed |= !IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.isr, IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(3u)) ||
        IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.isr, IBMPC_HARDWARE_CHIPS_PIC8259_ISR_IRQ(5u)) ||
        pic->data.irx != 6u;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x63u);
    ibmpc_hardware_chips_pic8259_destroy(pic);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_pic8259_command_priority_test_aeoi(void)
{
    ibmpc_hardware_chips_pic8259_device *pic = LIB_NULL;
    lib_i32 failed = 0;

    pic = ibmpc_hardware_test_chips_pic8259_initialize(0x03u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 1u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x09u ||
        pic->data.isr != 0u;
    ibmpc_hardware_test_chips_pic8259_raise(pic, 4u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0cu ||
        pic->data.isr != 0u;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x80u);
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 1u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x09u ||
        pic->data.irx != 2u;
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x00u);
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0xc4u);
    ibmpc_hardware_test_chips_pic8259_raise(pic, 6u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0eu ||
        pic->data.irx != 5u;
    /* Specific rotation changes priority even when no ISR bit is set. */
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0xe2u);
    failed |= pic->data.irx != 3u || pic->data.isr != 0u;
    ibmpc_hardware_test_chips_pic8259_raise(pic, 4u);
    failed |= ibmpc_hardware_chips_pic8259_acknowledge(pic).vector != 0x0cu ||
        pic->data.irx != 3u;
    ibmpc_hardware_chips_pic8259_destroy(pic);
    return failed;
}

static lib_i32 ibmpc_hardware_test_chips_pic8259_ocw3_bits(void)
{
    ibmpc_hardware_chips_pic8259_device *pic = ibmpc_hardware_test_chips_pic8259_initialize(0x01u);
    lib_i32 failed = 0;
    if (pic == LIB_NULL) return 1;
    ibmpc_hardware_test_chips_pic8259_raise(pic, 4u);
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x0cu);
    failed |= ibmpc_hardware_test_chips_pic8259_read_command(pic) != 0x84u ||
        IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_P);
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x68u);
    failed |= !IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_SMM);
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x0bu);
    failed |= !IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_SMM);
    ibmpc_hardware_chips_pic8259_write_register(pic, 0u, 0x48u);
    failed |= IBMPC_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, IBMPC_HARDWARE_CHIPS_PIC8259_OCW3_SMM);
    ibmpc_hardware_chips_pic8259_destroy(pic);
    return failed;
}

int main(void)
{
    return ibmpc_hardware_test_chips_pic8259_command_priority_test_initialization_and_registers() |
        ibmpc_hardware_test_chips_pic8259_command_priority_test_eoi_and_rotation() |
        ibmpc_hardware_test_chips_pic8259_command_priority_test_aeoi() | ibmpc_hardware_test_chips_pic8259_ocw3_bits();
}
