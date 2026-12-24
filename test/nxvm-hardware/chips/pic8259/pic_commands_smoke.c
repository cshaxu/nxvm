/* Moved from NXVM's command/priority corpus; private checks stay chip-local. */
#include "nxvm-hardware/chips/pic8259/pic.h"

static nxvm_hardware_chips_pic8259_device *nxvm_hardware_test_chips_pic8259_initialize(lib_u8 mode)
{
    nxvm_hardware_chips_pic8259_device *pic = LIB_NULL;
    if (nxvm_hardware_chips_pic8259_create(LIB_TRUE, &pic) != LIB_STATUS_OK) return LIB_NULL;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x11u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0x08u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, 0x04u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, mode);
    return pic;
}
static void nxvm_hardware_test_chips_pic8259_raise(nxvm_hardware_chips_pic8259_device *pic, lib_u8 line)
{
    nxvm_hardware_chips_pic8259_set_inputs(pic, 0u, (lib_u8)(1u << line), 0u);
}
static lib_bool nxvm_hardware_test_chips_pic8259_pending(nxvm_hardware_chips_pic8259_device *pic)
{
    nxvm_hardware_chips_pic8259_request request;
    return nxvm_hardware_chips_pic8259_select(pic, &request) == LIB_STATUS_OK;
}
static lib_u8 nxvm_hardware_test_chips_pic8259_peek(nxvm_hardware_chips_pic8259_device *pic)
{
    nxvm_hardware_chips_pic8259_request request;
    return nxvm_hardware_chips_pic8259_select(pic, &request) == LIB_STATUS_OK ? request.vector : 0u;
}
static lib_u8 nxvm_hardware_test_chips_pic8259_read_command(nxvm_hardware_chips_pic8259_device *pic)
{
    lib_u8 value = 0u;
    nxvm_hardware_chips_pic8259_read_register(pic, 0u, &value);
    return value;
}

static lib_i32 nxvm_hardware_test_chips_pic8259_command_priority_test_initialization_and_registers(void)
{
    nxvm_hardware_chips_pic8259_device *pic = LIB_NULL;
    lib_i32 failed = 0;

    pic = nxvm_hardware_test_chips_pic8259_initialize(0x01u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 5u);
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x0au);
    failed |= nxvm_hardware_test_chips_pic8259_read_command(pic) != NXVM_HARDWARE_CHIPS_PIC8259_IRR_IRQ(5u);
    failed |= !nxvm_hardware_test_chips_pic8259_pending(pic);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0du;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x0bu);
    failed |= nxvm_hardware_test_chips_pic8259_read_command(pic) != NXVM_HARDWARE_CHIPS_PIC8259_ISR_IRQ(5u);
    nxvm_hardware_chips_pic8259_write_register(pic, 1u, NXVM_HARDWARE_CHIPS_PIC8259_OCW1_IMR(1u));
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x11u);
    failed |= pic->data.irr != 0u || pic->data.imr != 0u ||
        pic->data.isr != 0u || pic->data.irx != 0u ||
        pic->data.icw2 != 0u || pic->data.icw3 != 0u ||
        pic->data.icw4 != 0u || pic->data.imr != 0u ||
        pic->data.ocw2 != 0u ||
        pic->data.ocw3 != NXVM_HARDWARE_CHIPS_PIC8259_OCW3_RR ||
        pic->data.status != NXVM_HARDWARE_CHIPS_PIC8259_ICW2;
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0u ||
        pic->data.isr != 0u;
    nxvm_hardware_chips_pic8259_destroy(pic);

    pic = nxvm_hardware_test_chips_pic8259_initialize(0x01u);
    failed |= nxvm_hardware_test_chips_pic8259_pending(pic) ||
        nxvm_hardware_test_chips_pic8259_peek(pic) != 0u ||
        nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0fu ||
        pic->data.irr != 0u || pic->data.isr != 0u;
    nxvm_hardware_chips_pic8259_destroy(pic);
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_pic8259_command_priority_test_eoi_and_rotation(void)
{
    nxvm_hardware_chips_pic8259_device *pic = LIB_NULL;
    lib_i32 failed = 0;

    pic = nxvm_hardware_test_chips_pic8259_initialize(0x01u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 3u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 5u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0bu;
    failed |= nxvm_hardware_test_chips_pic8259_pending(pic);
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x63u);
    failed |= pic->data.isr != 0u;
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0du;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);

    nxvm_hardware_chips_pic8259_destroy(pic);
    pic = nxvm_hardware_test_chips_pic8259_initialize(0x01u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 0u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 3u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x08u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0xa0u);
    failed |= pic->data.irx != 1u || pic->data.isr != 0u;
    nxvm_hardware_test_chips_pic8259_raise(pic, 0u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0bu;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x08u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    nxvm_hardware_chips_pic8259_destroy(pic);

    pic = nxvm_hardware_test_chips_pic8259_initialize(0x01u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 5u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0du;
    nxvm_hardware_test_chips_pic8259_raise(pic, 3u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0bu;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0xe5u);
    failed |= !NXVM_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.isr, NXVM_HARDWARE_CHIPS_PIC8259_ISR_IRQ(3u)) ||
        NXVM_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.isr, NXVM_HARDWARE_CHIPS_PIC8259_ISR_IRQ(5u)) ||
        pic->data.irx != 6u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x63u);
    nxvm_hardware_chips_pic8259_destroy(pic);
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_pic8259_command_priority_test_aeoi(void)
{
    nxvm_hardware_chips_pic8259_device *pic = LIB_NULL;
    lib_i32 failed = 0;

    pic = nxvm_hardware_test_chips_pic8259_initialize(0x03u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 1u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x09u ||
        pic->data.isr != 0u;
    nxvm_hardware_test_chips_pic8259_raise(pic, 4u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0cu ||
        pic->data.isr != 0u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x80u);
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x20u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 1u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x09u ||
        pic->data.irx != 2u;
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x00u);
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0xc4u);
    nxvm_hardware_test_chips_pic8259_raise(pic, 6u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0eu ||
        pic->data.irx != 5u;
    /* Specific rotation changes priority even when no ISR bit is set. */
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0xe2u);
    failed |= pic->data.irx != 3u || pic->data.isr != 0u;
    nxvm_hardware_test_chips_pic8259_raise(pic, 4u);
    failed |= nxvm_hardware_chips_pic8259_acknowledge(pic).vector != 0x0cu ||
        pic->data.irx != 3u;
    nxvm_hardware_chips_pic8259_destroy(pic);
    return failed;
}

static lib_i32 nxvm_hardware_test_chips_pic8259_ocw3_bits(void)
{
    nxvm_hardware_chips_pic8259_device *pic = nxvm_hardware_test_chips_pic8259_initialize(0x01u);
    lib_i32 failed = 0;
    if (pic == LIB_NULL) return 1;
    nxvm_hardware_test_chips_pic8259_raise(pic, 4u);
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x0cu);
    failed |= nxvm_hardware_test_chips_pic8259_read_command(pic) != 0x84u ||
        NXVM_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, NXVM_HARDWARE_CHIPS_PIC8259_OCW3_P);
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x68u);
    failed |= !NXVM_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, NXVM_HARDWARE_CHIPS_PIC8259_OCW3_SMM);
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x0bu);
    failed |= !NXVM_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, NXVM_HARDWARE_CHIPS_PIC8259_OCW3_SMM);
    nxvm_hardware_chips_pic8259_write_register(pic, 0u, 0x48u);
    failed |= NXVM_HARDWARE_CHIPS_PIC8259_BIT_IS_SET(pic->data.ocw3, NXVM_HARDWARE_CHIPS_PIC8259_OCW3_SMM);
    nxvm_hardware_chips_pic8259_destroy(pic);
    return failed;
}

int main(void)
{
    return nxvm_hardware_test_chips_pic8259_command_priority_test_initialization_and_registers() |
        nxvm_hardware_test_chips_pic8259_command_priority_test_eoi_and_rotation() |
        nxvm_hardware_test_chips_pic8259_command_priority_test_aeoi() | nxvm_hardware_test_chips_pic8259_ocw3_bits();
}
