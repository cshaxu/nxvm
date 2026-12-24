#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "x86-core-base/machine/memory.h"

lib_i32 main(void)
{
    x86_core_base_machine_memory_map first_memory = {0};
    x86_core_base_machine_memory_map second_memory = {0};
    lib_u8 value = 0x5au;
    lib_u8 observed = 0xffu;
    lib_i32 result = 0;

    result |= x86_core_base_machine_memory_allocate_for(&first_memory, 16u * 1024u * 1024u) != LIB_STATUS_OK;
    result |= x86_core_base_machine_memory_allocate_for(&second_memory, 16u * 1024u * 1024u) != LIB_STATUS_OK;
    result |= first_memory.connect.installed_bytes != 16u * 1024u * 1024u;
    first_memory.connect.address_decode = (x86_core_base_machine_address_decode){
        0u, LIB_UINT32_MAX, 0x00100000u};
    first_memory.data.address_clear_mask = 0x00100000u;

    result |= x86_core_base_machine_memory_allocate_for(&first_memory, 2u * 1024u * 1024u) !=
        LIB_STATUS_OK;
    result |= x86_core_base_machine_memory_write_physical(&first_memory, 0u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= x86_core_base_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != value;
    result |= x86_core_base_machine_memory_read_physical(&second_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != 0u;
    result |= first_memory.connect.installed_bytes != 2u * 1024u * 1024u;
    result |= x86_core_base_machine_memory_write_physical(&first_memory,
        2u * 1024u * 1024u, (lib_uptr)&value, 1u, LIB_TRUE) !=
        LIB_STATUS_INTERNAL_ERROR;
    result |= x86_core_base_machine_memory_write_physical(&first_memory, 0x00100000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK;
    observed = 0u;
    result |= x86_core_base_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != value;
    first_memory.data.address_clear_mask = 0u;
    value = 0xa5u;
    result |= x86_core_base_machine_memory_write_physical(&first_memory, 0x00100000u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK;
    observed = 0u;
    result |= x86_core_base_machine_memory_read_physical(&first_memory, 0x00100000u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != value;
    result |= x86_core_base_machine_memory_map_install_aliases(&first_memory,
        &(const x86_core_base_machine_memory_alias_config){0xfffffff0u, 0x000ffff0u, 16u},
        1u, LIB_FALSE) != LIB_STATUS_OK;
    {
        const lib_uptr mapping_count = first_memory.connect.mapping_count;

        result |= x86_core_base_machine_memory_map_install_aliases(&first_memory,
            &(const x86_core_base_machine_memory_alias_config){0xfffffff0u, 0x000ffff0u, 17u},
            1u, LIB_FALSE) != LIB_STATUS_INVALID_ARGUMENT;
        result |= first_memory.connect.mapping_count != mapping_count;
    }
    value = 0xebu;
    result |= x86_core_base_machine_memory_write_physical(&first_memory, 0x000ffff0u,
        (lib_uptr)&value, 1u, LIB_TRUE) != LIB_STATUS_OK;
    observed = 0u;
    result |= x86_core_base_machine_memory_read_physical(&first_memory, 0xfffffff0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != value;
    x86_core_base_machine_memory_freeze_mappings(&first_memory);
    result |= x86_core_base_machine_memory_map_install_aliases(&first_memory,
        &(const x86_core_base_machine_memory_alias_config){0xfff00000u, 0x000f0000u, 16u},
        1u, LIB_FALSE) != LIB_STATUS_INVALID_ARGUMENT;

    x86_core_base_machine_memory_reset(&first_memory);
    observed = 0xffu;
    result |= x86_core_base_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK;
    result |= observed != 0u;

    observed = 0x5au;
    result |= x86_core_base_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, 2u) != LIB_STATUS_INVALID_ARGUMENT;
    result |= observed != 0x5au;

    x86_core_base_machine_memory_finalize(&second_memory);
    x86_core_base_machine_memory_finalize(&first_memory);
    result |= x86_core_base_machine_memory_read_physical(&first_memory, 0u,
        (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_INVALID_ARGUMENT;
    if (result != 0) return 1;

    lib_c_printf("%s\n", "RAM-CONTEXT:OK");
    lib_c_printf("%s\n", "PHYSICAL-MAPPING-SPAN-BOUNDARY:OK");
    return 0;
}
