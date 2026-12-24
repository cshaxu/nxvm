#ifndef NXVM_PRODUCT_COMPOSITION_MACHINE_INTERFACE_H
#define NXVM_PRODUCT_COMPOSITION_MACHINE_INTERFACE_H

#include "emulator/product/machine_interface.h"
#include "ibmpc-product/floppy_interface.h"
#include "nxvm-machine/runtime/speed_interface.h"

/* Product formats copied Machine facts and uses Machine's speed contract. */
typedef struct nxvm_product_composition_information {
    const char *machine_name;
    const char *cpu_name;
    lib_bool host_service;
    lib_bool strict_data_reload;
    lib_u32 service_poll_ticks;
    lib_u64 memory_bytes;
    lib_u64 floppy_image_bytes;
    lib_bool floppy_media_inserted;
    lib_bool fixed_disk_present;
    lib_u32 fixed_disk_cylinders;
    lib_u64 fixed_disk_image_bytes;
    lib_bool fixed_disk_media_connected;
    lib_bool external_firmware;
} nxvm_product_composition_information;

typedef struct nxvm_product_composition_machine {
    emulator_product_machine composition;
    emulator_product_help_row help[2u + IBMPC_PRODUCT_FLOPPY_HELP_COUNT];
    const void *context;
    /* Only a successfully published machine may persist its configuration. */
    lib_bool configuration_save_ready;
    lib_status (*information)(const void *context, const void *machine,
        nxvm_product_composition_information *out_info);
    lib_status (*get_speed)(const void *machine, nxvm_machine_runtime_speed *out_speed);
    lib_status (*set_speed)(void *machine, nxvm_machine_runtime_speed speed);
} nxvm_product_composition_machine;

#endif
