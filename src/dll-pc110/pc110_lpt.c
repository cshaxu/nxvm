#include "dll-pc110/pc110_lpt_interface.h"

#define DLL_PC110_LPT_DATA_PORT 0x03bcu
#define DLL_PC110_LPT_STATUS_PORT 0x03bdu
#define DLL_PC110_LPT_CONTROL_PORT 0x03beu
#define DLL_PC110_LPT_BIOS_PROBE_CONTROL 0x21u
#define DLL_PC110_LPT_DEFAULT_STATUS 0x90u
#define DLL_PC110_LPT_PROBE_STATUS 0xd0u

static lib_status dll_pc110_lpt_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    dll_pc110_lpt *lpt = owner;

    (void)tick;
    if (lpt == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    switch (port) {
    case DLL_PC110_LPT_DATA_PORT:
        *out_value = 0xffu;
        return LIB_STATUS_OK;
    case DLL_PC110_LPT_STATUS_PORT:
        /* L2: the admitted BIOS writes 21h while probing this legacy range.
         * PC110-EMU observes the corresponding status-bit transition; do not
         * represent this as a sourced physical printer implementation. */
        *out_value = lpt->control == DLL_PC110_LPT_BIOS_PROBE_CONTROL ?
            DLL_PC110_LPT_PROBE_STATUS : DLL_PC110_LPT_DEFAULT_STATUS;
        return LIB_STATUS_OK;
    case DLL_PC110_LPT_CONTROL_PORT:
        *out_value = lpt->control;
        return LIB_STATUS_OK;
    default: return LIB_STATUS_UNSUPPORTED;
    }
}

static lib_status dll_pc110_lpt_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    dll_pc110_lpt *lpt = owner;

    (void)access_bytes;
    if (lpt == LIB_NULL || value > 0xffu) return LIB_STATUS_INVALID_ARGUMENT;
    if (port != DLL_PC110_LPT_CONTROL_PORT) return LIB_STATUS_UNSUPPORTED;
    lpt->control = (lib_u8)value;
    return LIB_STATUS_OK;
}

lib_status dll_pc110_lpt_install_routes(x86_core_base_machine_context *machine,
    dll_pc110_lpt *lpt)
{
    const x86_core_base_machine_port_route routes[] = {
        {DLL_PC110_LPT_DATA_PORT, dll_pc110_lpt_read, LIB_NULL, lpt, LIB_FALSE, 0u},
        {DLL_PC110_LPT_STATUS_PORT, dll_pc110_lpt_read, LIB_NULL, lpt, LIB_FALSE, 0u},
        {DLL_PC110_LPT_CONTROL_PORT, dll_pc110_lpt_read, dll_pc110_lpt_write,
            lpt, LIB_FALSE, 0u}
    };

    if (machine == LIB_NULL || lpt == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_base_machine_install_port_routes(machine, routes,
        sizeof(routes) / sizeof(routes[0]));
}
