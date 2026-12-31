#include "resources_interface.h"
#include "product/config.h"
#include "lib/types/test_interface.h"

void app_runos_test_product_config(void)
{
    static const struct {
        const char *key, *value;
    } invalid[] = {
        {"vram_kib", "15360"}, {"vram_kib", "263168"}, {"vram_kib", "16384.5"},
        {"vram_kib", "16385"}, {"vram_kib", "-16384"}, {"vram_kib", "262144x"},
        {"memory_kib", "4195328"}, {"memory_kib", "2097153"}, {"memory_kib", "2097152x"},
        {"boot_sequence", "usb,cdrom,usb,hdd"}, {"boot_sequence", "cdrom,hdd"},
        {"boot_sequence", "usb,cdrom,fdd,hd"}, {"boot_sequence", "usb,cdrom,fdd,hddx"},
        {"boot_sequence", "usb,cdrom,fdd,hdd,"},
        {"fixed_disk0_mode", "readonly"}, {"fixed_disk0_mode", "overaly"},
        {"acpi", "on"}, {"memory_mib", "2048"}, {"vram_mib", "16"},
        {"display", "console"}, {"console_control", "1"}
    };
    nxvm_backend_pair pairs[] = {
        {"runos", "scsi_controller", "lsi"}, {"runos", "fixed_disk0", "disk.vhd"},
        {"runos", "vram_kib", "16384"}
    };
    nxvm_backend_request request = {.directory = "C:/vm/", .pairs = pairs, .count = 3};
    app_runos_product_config config;
    char path[64];
    lib_test_assert(app_runos_product_config_disk(&request, path, sizeof(path), &config) == LIB_STATUS_OK);
    lib_test_assert(config.vram_mib == 16u);
    for (lib_size i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        pairs[2].key = invalid[i].key;
        pairs[2].value = invalid[i].value;
        lib_test_assert(app_runos_product_config_disk(&request, path, sizeof(path), &config) == LIB_STATUS_INVALID_ARGUMENT);
    }
    request.count = 2;
    static const char *const rooted[] = {"C:relative", "/root", "\\root"};
    for (lib_size i = 0; i < sizeof(rooted) / sizeof(rooted[0]); ++i) {
        pairs[1].value = rooted[i];
        lib_test_assert(app_runos_product_config_disk(&request, path, sizeof(path), &config) == LIB_STATUS_INVALID_ARGUMENT);
    }
}
