#include "product/host_ports.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"

static void app_runos_test_product_usb(lib_bool *usb, app_runos_board_port_config *config, unsigned n)
{
    wchar_t name[7];
    char text[7];
    int length = lib_c_snprintf(text, sizeof(text), "COM%u", n);
    for (int i = 0; i <= length; ++i) name[i] = text[i];
    app_runos_product_port_collect(config, usb, L"USB\\port", name, L"usbser");
}

void app_runos_test_product_host_ports(void)
{
    for (unsigned n = 1; n <= LIB_UINT8_MAX; ++n) {
        app_runos_board_port_config one = {0};
        lib_bool single[LIB_UINT8_MAX + 1] = {0};
        app_runos_test_product_usb(single, &one, n);
        app_runos_product_port_resolve(&one, single);
        lib_test_assert(one.count == 1 && one.usb[0] == n && !one.com1);
    }
    lib_bool usb[LIB_UINT8_MAX + 1] = {0};
    app_runos_board_port_config config = {0};
    app_runos_product_port_collect(&config, usb, L"USB\\a", L"COM0", L"usbser");
    app_runos_product_port_collect(&config, usb, L"USB\\b", L"COM2", L"vendor");
    app_runos_test_product_usb(usb, &config, 256);
    app_runos_product_port_resolve(&config, usb);
    lib_test_assert(!config.count);
    app_runos_test_product_usb(usb, &config, 4);
    app_runos_test_product_usb(usb, &config, 1);
    app_runos_test_product_usb(usb, &config, 4);
    app_runos_product_port_resolve(&config, usb);
    lib_test_assert(config.count == 2 && config.usb[0] == 1 && config.usb[1] == 4);
    config = (app_runos_board_port_config){0};
    app_runos_product_port_collect(&config, usb, L"ACPI\\a", L"COM1", L"Serial");
    lib_test_assert(config.com1);
    for (unsigned n = 5; n <= 4 + APP_RUNOS_BOARD_USB_SERIAL_PORTS; ++n)
        app_runos_test_product_usb(usb, &config, n);
    app_runos_product_port_resolve(&config, usb);
    lib_test_assert(!config.com1 && config.count == APP_RUNOS_BOARD_USB_SERIAL_PORTS);
    for (unsigned i = 0; i < config.count; ++i) lib_test_assert(config.usb[i] == i + 4);
}
