#include "resources_interface.h"
#include "product/host_ports.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"

void dll_runos_test_product_host_ports(void)
{
    dll_runos_board_port_config config = {0};
    for (unsigned n = 1; n <= LIB_UINT8_MAX; ++n) {
        wchar_t name[7];
        char text[7];
        int length = lib_c_snprintf(text, sizeof(text), "COM%u", n);
        for (int i = 0; i <= length; ++i) name[i] = text[i];
        dll_runos_product_port_collect(&config, L"USB\\port", name, L"usbser");
    }
    dll_runos_product_port_collect(&config, L"usb\\a", L"COM1", L"Serial");
    dll_runos_product_port_collect(&config, L"USB\\b", L"LPT1", L"Parport");
    dll_runos_product_port_collect(&config, L"USB\\c", L"COM4", L"vendor");
    lib_test_assert(!config.count && !config.com1 && !config.lpt1);

    dll_runos_product_port_collect(&config, L"ACPI\\a", L"COM1", L"Serial");
    dll_runos_product_port_collect(&config, L"ACPI\\b", L"LPT1", L"Parport");
    dll_runos_product_port_collect(&config, L"USB\\d", L"COM1", L"usbser");
    lib_test_assert(!config.count && config.com1 && config.lpt1);
}
