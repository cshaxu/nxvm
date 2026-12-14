#include "lib/types/types_interface.h"
#include "lib/types/file.h"
#include "x86-core-soft/machine/memory.h"

lib_i32 main(void)
{
    t_ram first_memory = {0};
    t_ram second_memory = {0};
    lib_u8 value = 0x5au;
    lib_u8 observed = 0xffu;
    lib_i32 result = 0;

    result |= x86_core_machine_memory_initialize_for(&first_memory,
        16u * 1024u * 1024u, LIB_NULL) != LIB_STATUS_OK;
    result |= x86_core_machine_memory_initialize_for(&second_memory,
        16u * 1024u * 1024u, LIB_NULL) != LIB_STATUS_OK;
    result |= first_memory.connect.installed_bytes != 16u * 1024u * 1024u;
    first_memory.connect.address_decode = (x86_core_machine_address_decode){
        0u, LIB_UINT32_MAX, 0x00100000u};
    first_memory.data.address_clear_mask = 0x00100000u;

    result |= x86_core_machine_memory_allocate_for(&first_memory, 2u * 1024u * 1024u) !=
        LIB_STATUS_OK;
    result |= x86_core_machine_memory_write_physical(&first_memory, 0u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= x86_core_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != value;
    result |= x86_core_machine_memory_read_physical(&second_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != 0u;
    result |= first_memory.connect.installed_bytes != 2u * 1024u * 1024u;
    result |= x86_core_machine_memory_write_physical(&first_memory,
        2u * 1024u * 1024u, (lib_uptr)&value, 1u, LIB_TRUE) !=
        LIB_STATUS_INTERNAL_ERROR;
    result |= x86_core_machine_memory_write_physical(&first_memory, 0x00100000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK;
    observed = 0u;
    result |= x86_core_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != value;
    first_memory.data.address_clear_mask = 0u;
    value = 0xa5u;
    result |= x86_core_machine_memory_write_physical(&first_memory, 0x00100000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK;
    observed = 0u;
    result |= x86_core_machine_memory_read_physical(&first_memory, 0x00100000u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != value;
    result |= x86_core_machine_memory_register_mapping(&first_memory, 0xfffffff0u,
        0x000ffff0u, 16u, LIB_FALSE) != LIB_STATUS_OK;
    {
        const lib_uptr mapping_count = first_memory.connect.mapping_count;

        result |= x86_core_machine_memory_register_mapping(&first_memory, 0xfffffff0u,
            0x000ffff0u, 17u, LIB_FALSE) != LIB_STATUS_INVALID_ARGUMENT;
        result |= first_memory.connect.mapping_count != mapping_count;
    }
    value = 0xebu;
    result |= x86_core_machine_memory_write_physical(&first_memory, 0x000ffff0u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK;
    observed = 0u;
    result |= x86_core_machine_memory_read_physical(&first_memory, 0xfffffff0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != value;
    x86_core_machine_memory_freeze_mappings(&first_memory);
    result |= x86_core_machine_memory_register_mapping(&first_memory, 0xfff00000u,
        0x000f0000u, 16u, LIB_FALSE) != LIB_STATUS_INVALID_ARGUMENT;

    x86_core_machine_memory_reset(&first_memory);
    observed = 0xffu;
    result |= x86_core_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != 0u;

    x86_core_machine_memory_finalize(&second_memory);
    x86_core_machine_memory_finalize(&first_memory);
    result |= x86_core_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_INVALID_ARGUMENT;
    if (result != 0) return 1;

    lib_c_printf("%s\n", "RAM-CONTEXT:OK");
    lib_c_printf("%s\n", "PHYSICAL-MAPPING-SPAN-BOUNDARY:OK");
    return 0;
}
