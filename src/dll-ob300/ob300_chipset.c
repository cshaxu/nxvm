#include "lib/types/memory_interface.h"
#include "dll-ob300/ob300_chipset.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_interface.h"

#define DLL_OB300_CHIPSET_SUPPLY_SAMPLE_PORT 0xb4u
#define DLL_OB300_CHIPSET_REFERENCE_SAMPLE_PORT 0xb6u
#define DLL_OB300_CHIPSET_INDEX_PORT 0xecu
#define DLL_OB300_CHIPSET_DATA_PORT 0xedu
#define DLL_OB300_CHIPSET_FAST_A20_PORT 0xeeu
#define DLL_OB300_CHIPSET_FAST_RESET_PORT 0xefu
#define DLL_OB300_CHIPSET_LOCK_PORT 0xf9u
#define DLL_OB300_CHIPSET_UNLOCK_PORT 0xfbu
#define DLL_OB300_CHIPSET_VERSION 0x00u
#define DLL_OB300_CHIPSET_SLOT_POINTER 0x02u
#define DLL_OB300_CHIPSET_POWER_KEY_SENSE 0x10u
#define DLL_OB300_CHIPSET_SLEEP_CONTROL 0x13u
#define DLL_OB300_CHIPSET_SLEEP_CONTROL_WRITABLE 0xf9u
#define DLL_OB300_CHIPSET_SLEEP_REQUESTED 0x80u
#define DLL_OB300_CHIPSET_SLEEP_PIN_HIGH 0x04u
#define DLL_OB300_CHIPSET_SYSTEM_CLOCK_ENABLED 0x01u
#define DLL_OB300_CHIPSET_MISCELLANEOUS 0x14u
#define DLL_OB300_CHIPSET_AB_ACCESS 0x0eu
#define DLL_OB300_CHIPSET_AB_BASE 0xa0000u
#define DLL_OB300_CHIPSET_AB_BLOCK_BYTES 0x8000u
#define DLL_OB300_CHIPSET_MANAGEMENT 0x18u
#define DLL_OB300_CHIPSET_SYSTEM_SOCKET_STATUS 0x33u
#define DLL_OB300_CHIPSET_SYSTEM_SOCKET_READY 0x08u
#define DLL_OB300_CHIPSET_FIXED_DISK_SOCKET_STATUS 0x35u
#define DLL_OB300_CHIPSET_FIXED_DISK_SOCKET_SENSE 0x18u
#define DLL_OB300_KEYBOARD_ROW_SELECT 0x3au
#define DLL_OB300_KEYBOARD_COLUMN_LOW 0x3bu
#define DLL_OB300_KEYBOARD_COLUMN_HIGH 0x3cu
#define DLL_OB300_CHIPSET_PROBE_REGISTER 0x3eu
#define DLL_OB300_CHIPSET_VSF_DISABLED 0x80u
#define DLL_OB300_CHIPSET_MANAGEMENT_ACTIVE 0x08u
#define DLL_OB300_CHIPSET_MANAGEMENT_LOCK 0x10u
#define DLL_OB300_CHIPSET_MANAGEMENT_WRITABLE 0xb7u
#define DLL_OB300_CHIPSET_NOMINAL_SUPPLY_SAMPLE 128u
#define DLL_OB300_CHIPSET_NOMINAL_REFERENCE_SAMPLE 180u

/* Table 65 gives SCAMP defaults, with the 2 MiB strap modeled as map 3.
 * The HP extension entries are observed startup latches. Their
 * electrical effects and unexercised SCAMP modes are not modeled here. */
static lib_bool dll_ob300_chipset_is_latch(lib_u8 index)
{
    static const lib_u8 mapped[DLL_OB300_CHIPSET_REGISTER_SPAN] = {
        [DLL_OB300_CHIPSET_SLOT_POINTER] = 1, [0x03] = 1, [0x05] = 1, [0x07] = 1,
        [0x0a] = 1, [0x0f] = 1, [0x10] = 1, [0x11] = 1, [0x15] = 1,
        [0x1e] = 1, [0x1f] = 1, [0x20] = 1, [0x21] = 1, [0x22] = 1, [0x23] = 1,
        [0x24] = 1, [0x25] = 1, [0x32] = 1, [DLL_OB300_CHIPSET_SYSTEM_SOCKET_STATUS] = 1,
        [0x34] = 1, [DLL_OB300_CHIPSET_FIXED_DISK_SOCKET_STATUS] = 1,
        [0x36] = 1, [0x37] = 1, [0x38] = 1, [0x39] = 1, [0x3d] = 1, [0x3f] = 1,
        [0x40] = 1, [0x41] = 1, [0x42] = 1, [0x43] = 1, [0x44] = 1,
        [0x45] = 1, [0x46] = 1, [0x47] = 1, [0x48] = 1
    };

    return index < sizeof(mapped) && mapped[index];
}

static lib_u16 dll_ob300_chipset_keyboard_columns(const dll_ob300_chipset *chipset)
{
    lib_u16 columns = LIB_UINT16_MAX;

    for (lib_size row = 0u; row < DLL_OB300_KEYBOARD_ROWS; ++row)
        if ((chipset->keyboard_row_select & (1u << row)) == 0u)
            columns &= chipset->keyboard_columns[row];
    return columns;
}

static lib_status dll_ob300_chipset_ab_query(void *owner, lib_u32 address,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    const dll_ob300_chipset *chipset = owner;
    const lib_u32 offset = address - DLL_OB300_CHIPSET_AB_BASE;
    const lib_u8 mask = access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ? 1u : 2u;
    lib_uptr last_block;

    if (offset >= sizeof(chipset->ab_shadow) || bytes == 0u ||
        bytes > sizeof(chipset->ab_shadow) - offset) return LIB_STATUS_UNSUPPORTED;
    last_block = (offset + bytes - 1u) / DLL_OB300_CHIPSET_AB_BLOCK_BYTES;
    for (lib_uptr block = offset / DLL_OB300_CHIPSET_AB_BLOCK_BYTES; block <= last_block; ++block)
        if (((chipset->ab_access >> (2u * block)) & mask) == 0u)
            return LIB_STATUS_UNSUPPORTED;
    return LIB_STATUS_OK;
}

static lib_status dll_ob300_chipset_ab_read(void *owner, lib_u32 address,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    const dll_ob300_chipset *chipset = owner;
    (void)observe_only;
    lib_memory_copy((void *)destination, chipset->ab_shadow + (address - DLL_OB300_CHIPSET_AB_BASE),
        bytes);
    return LIB_STATUS_OK;
}

static lib_status dll_ob300_chipset_ab_write(void *owner, lib_u32 address,
    lib_uptr source, lib_uptr bytes)
{
    dll_ob300_chipset *chipset = owner;
    lib_memory_copy(chipset->ab_shadow + (address - DLL_OB300_CHIPSET_AB_BASE), (const void *)source,
        bytes);
    return LIB_STATUS_OK;
}

void dll_ob300_chipset_reset(dll_ob300_chipset *chipset)
{
    chipset->configuration_index = 0u;
    /* SCAMP II Table 51 defaults, with the unverified MA9 strap low. */
    chipset->miscellaneous = 0x11u;
    chipset->sleep_control = DLL_OB300_CHIPSET_SYSTEM_CLOCK_ENABLED;
    chipset->management_control = 0x20u;
    chipset->configuration_enabled = LIB_FALSE;
    chipset->management_active = LIB_FALSE;
    chipset->power_key_pressed = LIB_FALSE;
    chipset->ab_access = 0u;
    lib_memory_set(chipset->ab_shadow, 0, sizeof(chipset->ab_shadow));
    chipset->keyboard_row_select = 0u;
    for (lib_size row = 0u; row < DLL_OB300_KEYBOARD_ROWS; ++row)
        chipset->keyboard_columns[row] = LIB_UINT16_MAX;
    /* The ROM's FIFO shadows at 45h and 46h reset disabled. */
    lib_memory_set(chipset->startup_registers, 0, sizeof(chipset->startup_registers));
    chipset->startup_registers[0x03u] = 0x03u;
    chipset->startup_registers[0x07u] = 0x10u;
    dll_ob300_card_reset(&chipset->card);
}

static lib_status dll_ob300_chipset_read_data(dll_ob300_chipset *chipset, lib_u32 *out_value)
{
    const lib_u8 index = chipset->configuration_index;

    switch (index) {
    case DLL_OB300_CHIPSET_VERSION: *out_value = 0x6au; break;
    case DLL_OB300_CHIPSET_AB_ACCESS: *out_value = chipset->ab_access; break;
    case DLL_OB300_CHIPSET_SLEEP_CONTROL:
        /* SCAMP II wakes on IRQ. Observe the asserted PIC output before
         * the BIOS acknowledges it, including when the CPU masks IRQ. */
        if ((chipset->sleep_control & DLL_OB300_CHIPSET_SLEEP_REQUESTED) != 0u &&
            ibmpc_hardware_board_base_pic_scan_interrupt(chipset->pic_master, chipset->pic_slave))
            chipset->sleep_control &= (lib_u8)~DLL_OB300_CHIPSET_SLEEP_REQUESTED;
        *out_value = chipset->sleep_control | DLL_OB300_CHIPSET_SLEEP_PIN_HIGH;
        break;
    case DLL_OB300_CHIPSET_MISCELLANEOUS: *out_value = chipset->miscellaneous; break;
    case DLL_OB300_CHIPSET_MANAGEMENT:
        *out_value = chipset->management_control |
            (chipset->management_active ? DLL_OB300_CHIPSET_MANAGEMENT_ACTIVE : 0u);
        break;
    case DLL_OB300_CHIPSET_PROBE_REGISTER:
        /* L1: the observed OBMGM startup probe discards this read value. */
        *out_value = 0u;
        break;
    case DLL_OB300_KEYBOARD_ROW_SELECT:
        *out_value = chipset->keyboard_row_select;
        break;
    case DLL_OB300_KEYBOARD_COLUMN_LOW:
        *out_value = dll_ob300_chipset_keyboard_columns(chipset) & 0xffu;
        break;
    case DLL_OB300_KEYBOARD_COLUMN_HIGH:
        *out_value = dll_ob300_chipset_keyboard_columns(chipset) >> 8u;
        break;
    case DLL_OB300_CHIPSET_SLOT_POINTER:
        /* System 1.0 waits for release on wake. */
        *out_value = chipset->startup_registers[index] |
            (chipset->power_key_pressed ? DLL_OB300_CHIPSET_POWER_KEY_SENSE : 0u);
        break;
    case DLL_OB300_CHIPSET_SYSTEM_SOCKET_STATUS:
        *out_value = (chipset->startup_registers[index] & ~DLL_OB300_CHIPSET_SYSTEM_SOCKET_READY) |
            (chipset->card.common.data != LIB_NULL ? DLL_OB300_CHIPSET_SYSTEM_SOCKET_READY : 0u);
        break;
    case DLL_OB300_CHIPSET_FIXED_DISK_SOCKET_STATUS:
        *out_value = (chipset->startup_registers[index] & ~DLL_OB300_CHIPSET_FIXED_DISK_SOCKET_SENSE) |
            (chipset->fixed_disk_card_installed ? DLL_OB300_CHIPSET_FIXED_DISK_SOCKET_SENSE : 0u);
        break;
    default:
        if (!dll_ob300_chipset_is_latch(index))
            return dll_ob300_card_register_read(&chipset->card, index, out_value);
        *out_value = chipset->startup_registers[index];
    }
    return LIB_STATUS_OK;
}

static lib_status dll_ob300_chipset_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    dll_ob300_chipset *chipset = owner;

    (void)tick;
    switch (port) {
    /* L1 fixed healthy supply. The ROM converts these samples and
     * owns its battery-level decisions. */
    case DLL_OB300_CHIPSET_SUPPLY_SAMPLE_PORT:
        *out_value = DLL_OB300_CHIPSET_NOMINAL_SUPPLY_SAMPLE;
        return LIB_STATUS_OK;
    case DLL_OB300_CHIPSET_REFERENCE_SAMPLE_PORT:
        *out_value = DLL_OB300_CHIPSET_NOMINAL_REFERENCE_SAMPLE;
        return LIB_STATUS_OK;
    case DLL_OB300_CHIPSET_INDEX_PORT:
        *out_value = chipset->configuration_index;
        return LIB_STATUS_OK;
    case DLL_OB300_CHIPSET_FAST_A20_PORT:
        if ((chipset->miscellaneous & DLL_OB300_CHIPSET_VSF_DISABLED) != 0u)
            return LIB_STATUS_UNSUPPORTED;
        *out_value = 0xffu;
        return chipset->set_fast_a20(chipset->fast_a20_context, LIB_TRUE);
    case DLL_OB300_CHIPSET_FAST_RESET_PORT:
        if ((chipset->miscellaneous & DLL_OB300_CHIPSET_VSF_DISABLED) != 0u)
            return LIB_STATUS_UNSUPPORTED;
        x86_core_base_machine_signal_processor_reset(chipset->core);
        *out_value = 0xffu;
        return LIB_STATUS_OK;
    case DLL_OB300_CHIPSET_DATA_PORT:
        return dll_ob300_chipset_read_data(chipset, out_value);
    default:
        return LIB_STATUS_UNSUPPORTED;
    }
}

static lib_status dll_ob300_chipset_write_data(dll_ob300_chipset *chipset, lib_u8 value)
{
    const lib_u8 index = chipset->configuration_index;

    switch (index) {
    case DLL_OB300_CHIPSET_VERSION:
    case DLL_OB300_CHIPSET_PROBE_REGISTER:
        break;
    case DLL_OB300_CHIPSET_SLEEP_CONTROL:
        /* SCAMP II Table 23. The observed divide-by-one path keeps the
         * clock rate. Other power and clock effects are not modeled. */
        chipset->sleep_control = value & DLL_OB300_CHIPSET_SLEEP_CONTROL_WRITABLE;
        break;
    case DLL_OB300_CHIPSET_AB_ACCESS: chipset->ab_access = value; break;
    case DLL_OB300_CHIPSET_MISCELLANEOUS: chipset->miscellaneous = value; break;
    case DLL_OB300_CHIPSET_MANAGEMENT:
        if ((chipset->management_control & DLL_OB300_CHIPSET_MANAGEMENT_LOCK) == 0u ||
            chipset->management_active)
            chipset->management_control = value & DLL_OB300_CHIPSET_MANAGEMENT_WRITABLE;
        break;
    case DLL_OB300_KEYBOARD_ROW_SELECT:
        chipset->keyboard_row_select = value;
        break;
    case DLL_OB300_KEYBOARD_COLUMN_LOW:
    case DLL_OB300_KEYBOARD_COLUMN_HIGH:
        /* The columns are inputs, including during BIOS state restore. */
        break;
    default:
        if (!dll_ob300_chipset_is_latch(index))
            return dll_ob300_card_register_write(&chipset->card, index, value);
        chipset->startup_registers[index] = value;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_ob300_chipset_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    dll_ob300_chipset *chipset = owner;
    const lib_bool vsf_disabled =
        (chipset->miscellaneous & DLL_OB300_CHIPSET_VSF_DISABLED) != 0u;

    if (access_bytes != 1u) return LIB_STATUS_UNSUPPORTED;
    if (port == DLL_OB300_CHIPSET_FAST_A20_PORT)
        return vsf_disabled ? LIB_STATUS_UNSUPPORTED :
            chipset->set_fast_a20(chipset->fast_a20_context, LIB_FALSE);
    if (port == DLL_OB300_CHIPSET_UNLOCK_PORT || port == DLL_OB300_CHIPSET_LOCK_PORT) {
        if (vsf_disabled) return LIB_STATUS_UNSUPPORTED;
        chipset->configuration_enabled = port == DLL_OB300_CHIPSET_UNLOCK_PORT;
        return LIB_STATUS_OK;
    }
    /* MISCSET disables the F9/FB gate itself. Locked writes consume the
     * selected I/O cycle without changing the configuration latches. */
    if (!vsf_disabled && !chipset->configuration_enabled) return LIB_STATUS_OK;
    if (port == DLL_OB300_CHIPSET_INDEX_PORT) {
        chipset->configuration_index = (lib_u8)value;
        return LIB_STATUS_OK;
    }
    if (port != DLL_OB300_CHIPSET_DATA_PORT) return LIB_STATUS_UNSUPPORTED;
    return dll_ob300_chipset_write_data(chipset, (lib_u8)value);
}

lib_status dll_ob300_chipset_install(dll_ob300_chipset *chipset,
    const ibmpc_hardware_board_base_profile_services *services)
{
    x86_core_base_machine_context *core = services->core;
    const x86_core_base_machine_port_route routes[] = {
        {DLL_OB300_CHIPSET_SUPPLY_SAMPLE_PORT, dll_ob300_chipset_read, LIB_NULL,
            chipset, LIB_FALSE, 0u},
        {DLL_OB300_CHIPSET_REFERENCE_SAMPLE_PORT, dll_ob300_chipset_read, LIB_NULL,
            chipset, LIB_FALSE, 0u},
        {DLL_OB300_CHIPSET_INDEX_PORT, dll_ob300_chipset_read, dll_ob300_chipset_write,
            chipset, LIB_FALSE, DLL_OB300_CHIPSET_DATA_PORT + 1u},
        {DLL_OB300_CHIPSET_DATA_PORT, dll_ob300_chipset_read, dll_ob300_chipset_write,
            chipset, LIB_FALSE, DLL_OB300_CHIPSET_DATA_PORT + 1u},
        {DLL_OB300_CHIPSET_FAST_A20_PORT, dll_ob300_chipset_read, dll_ob300_chipset_write,
            chipset, LIB_FALSE, 0u},
        {DLL_OB300_CHIPSET_FAST_RESET_PORT, dll_ob300_chipset_read, LIB_NULL,
            chipset, LIB_FALSE, 0u},
        {DLL_OB300_CHIPSET_LOCK_PORT, LIB_NULL, dll_ob300_chipset_write,
            chipset, LIB_FALSE, 0u},
        {DLL_OB300_CHIPSET_UNLOCK_PORT, LIB_NULL, dll_ob300_chipset_write,
            chipset, LIB_FALSE, 0u}
    };
    const x86_core_base_machine_memory_device_route ab_shadow = {
        DLL_OB300_CHIPSET_AB_BASE, DLL_OB300_CHIPSET_AB_SHADOW_BYTES,
        {dll_ob300_chipset_ab_read, dll_ob300_chipset_ab_write, dll_ob300_chipset_ab_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT_PARTIAL, LIB_NULL
    };
    lib_status status = x86_core_base_machine_install_port_routes(core, routes,
        sizeof(routes) / sizeof(routes[0]));

    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_memory_device_routes(core, &ab_shadow, 1u,
        LIB_NULL, LIB_NULL, chipset);
    if (status != LIB_STATUS_OK) {
        (void)x86_core_base_machine_remove_port_routes(core, chipset);
        return status;
    }
    chipset->core = core;
    chipset->pic_master = services->pic_master;
    chipset->pic_slave = services->pic_slave;
    chipset->set_fast_a20 = services->set_fast_a20;
    chipset->fast_a20_context = services->fast_a20_context;
    dll_ob300_chipset_reset(chipset);
    return LIB_STATUS_OK;
}
