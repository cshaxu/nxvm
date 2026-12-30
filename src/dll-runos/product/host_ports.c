#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif

#include "host_ports.h"
#include "lib/types/memory_interface.h"
#include "lib/types/win32/file_interface.h"
#include <cfgmgr32.h>

static lib_bool dll_runos_product_port_name(DEVINST device, WCHAR *name, DWORD bytes)
{
    HKEY key;
    if (CM_Open_DevNode_Key(device, KEY_QUERY_VALUE, 0, RegDisposition_OpenExisting,
            &key, CM_REGISTRY_HARDWARE) != CR_SUCCESS) return LIB_FALSE;
    LSTATUS status = RegGetValueW(key, LIB_NULL, L"PortName", RRF_RT_REG_SZ, LIB_NULL, name, &bytes);
    RegCloseKey(key);
    return status == ERROR_SUCCESS;
}

static void dll_runos_product_port_device(WCHAR *id, dll_runos_board_port_config *config)
{
    DEVINST device;
    ULONG state, problem, type;
    WCHAR name[32] = {0}, service[256] = {0};
    ULONG bytes = sizeof(service) - sizeof(WCHAR);
    if (CM_Locate_DevNodeW(&device, id, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS ||
        CM_Get_DevNode_Status(&state, &problem, device, 0) != CR_SUCCESS) {
        lib_c_fprintf(lib_c_stderr, "runos: skipping host port with unavailable PnP status\n");
        return;
    }
    if (!(state & DN_STARTED)) return;
    if (!dll_runos_product_port_name(device, name, sizeof(name)) ||
        CM_Get_DevNode_Registry_PropertyW(device, CM_DRP_SERVICE, &type, service, &bytes, 0) != CR_SUCCESS ||
        type != REG_SZ) {
        lib_c_fprintf(lib_c_stderr, "runos: skipping host port with unavailable PnP metadata\n");
        return;
    }
    dll_runos_product_port_collect(config, id, name, service);
}

void dll_runos_product_port_collect(dll_runos_board_port_config *config,
    const wchar_t *id, const wchar_t *name, const wchar_t *service)
{
    /* USB serial stays disconnected until the host data path is available. */
    if (CompareStringOrdinal(id, 4, L"USB\\", 4, TRUE) == CSTR_EQUAL) return;
    if (!lstrcmpiW(name, L"COM1") && !lstrcmpiW(service, L"Serial")) {
        config->com1 = LIB_TRUE;
    } else if (!lstrcmpiW(name, L"LPT1") && !lstrcmpiW(service, L"Parport")) {
        config->lpt1 = LIB_TRUE;
    } else {
        lib_c_fprintf(lib_c_stderr, "runos: skipping unsupported host port %ls (%ls)\n", name, service);
    }
}

lib_status dll_runos_product_host_ports(dll_runos_board_port_config *config)
{
    static const WCHAR ports[] = L"{4d36e978-e325-11ce-bfc1-08002be10318}";
    const ULONG flags = CM_GETIDLIST_FILTER_CLASS | CM_GETIDLIST_FILTER_PRESENT;
    WCHAR *ids;
    CONFIGRET result;
    /* Allow one hot-plug growth between sizing and reading the list. */
    for (lib_u32 attempt = 0; attempt < 2; ++attempt) {
        ULONG length;
        if (CM_Get_Device_ID_List_SizeW(&length, ports, flags) != CR_SUCCESS) return LIB_STATUS_IO_ERROR;
        ids = lib_allocate_zero(length, sizeof(WCHAR));
        if (!ids) return LIB_STATUS_NO_MEMORY;
        result = CM_Get_Device_ID_ListW(ports, ids, length, flags);
        if (result == CR_SUCCESS) break;
        lib_release(ids);
        if (result != CR_BUFFER_SMALL) return LIB_STATUS_IO_ERROR;
    }
    if (result != CR_SUCCESS) return LIB_STATUS_IO_ERROR;

    *config = (dll_runos_board_port_config){0};
    for (WCHAR *id = ids; *id; id += lstrlenW(id) + 1)
        dll_runos_product_port_device(id, config);
    lib_release(ids);

    return LIB_STATUS_OK;
}
