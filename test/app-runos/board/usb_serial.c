#include "usb_serial_interface.h"
#include "board/usb_serial.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"

void app_runos_test_board_check_usb_serial(void)
{
    app_runos_board_usb_serial serial;
    ibmpc_hardware_chips_optical_usb_function *fn = &serial.function;
    lib_u8 serial_id[] = {0x80,6,3,3,9,4,255,0};
    lib_u8 address[] = {0,5,9,0,0,0,0,0};
    lib_u8 config[] = {0x80,6,0,2,0,0,67,0};
    lib_u8 select[] = {0,9,1,0,0,0,0,0};
    lib_u8 line[] = {0x21,0x20,0,0,0,0,7,0};
    lib_u8 get[] = {0xa1,0x21,0,0,0,0,7,0};
    lib_u8 coding[] = {0,0xc2,1,0,0,0,8};
    lib_u8 data[64];
    for (unsigned n = 1; n <= LIB_UINT8_MAX; ++n) {
        char name[7];
        int length = lib_c_snprintf(name, sizeof(name), "COM%u", n);
        app_runos_board_usb_serial_init(&serial, (lib_u8)n);
        lib_test_assert(fn->packet(&serial, 0, 0, serial_id, 8) == 8);
        lib_test_assert(fn->packet(&serial, 0, 2, data, 64) == 2 + 2 * length);
        lib_test_assert(data[0] == 2 + 2 * length && data[1] == 3);
        for (int i = 0; i < length; ++i)
            lib_test_assert(data[2 + 2 * i] == name[i] && !data[3 + 2 * i]);
    }
    app_runos_board_usb_serial_init(&serial, 3);
    lib_test_assert(fn->packet(&serial, 0, 0, address, 8) == 8 && !*fn->address);
    lib_test_assert(fn->packet(&serial, 0, 2, data, 0) == 0 && *fn->address == 9);
    lib_test_assert(fn->packet(&serial, 0, 0, serial_id, 8) == 8);
    lib_test_assert(fn->packet(&serial, 0, 2, data, 64) == 10 && data[8] == '3');
    lib_test_assert(fn->packet(&serial, 0, 0, config, 8) == 8);
    lib_test_assert(fn->packet(&serial, 0, 2, data, 64) == 64 && data[4] == 2);
    lib_test_assert(fn->packet(&serial, 0, 2, data, 3) == 3 && data[0] == 64);
    lib_test_assert(fn->packet(&serial, 0, 0, select, 8) == 8);
    lib_test_assert(fn->packet(&serial, 0, 2, data, 0) == 0);
    lib_test_assert(fn->packet(&serial, 0, 0, line, 8) == 8);
    lib_test_assert(fn->packet(&serial, 0, 1, coding, 7) == 7);
    lib_test_assert(fn->packet(&serial, 0, 0, get, 8) == 8);
    lib_test_assert(fn->packet(&serial, 0, 2, data, 7) == 7 && data[1] == 0xc2);
    lib_test_assert(fn->packet(&serial, 3, 2, data, 16) == 10 && data[1] == 0x20);
    lib_test_assert(fn->packet(&serial, 3, 2, data, 16) == IBMPC_HARDWARE_CHIPS_OPTICAL_USB_NAK);
    lib_test_assert(fn->packet(&serial, 2, 1, data, 64) == 64);
    lib_test_assert(fn->packet(&serial, 1, 2, data, 64) == IBMPC_HARDWARE_CHIPS_OPTICAL_USB_NAK);
    get[4] = 1;
    lib_test_assert(fn->packet(&serial, 0, 0, address, 8) == 8);
    lib_test_assert(fn->packet(&serial, 0, 0, get, 8) == -1);
    lib_test_assert(fn->packet(&serial, 0, 2, data, 0) == -1);
    fn->reset(&serial);
    lib_test_assert(!*fn->address && !serial.configuration && serial.number == 3);
}
