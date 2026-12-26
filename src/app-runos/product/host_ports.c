#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif

#include "host_ports.h"
#include "lib/types/memory_interface.h"
#include "lib/types/win32/file_interface.h"
#include <cfgmgr32.h>

/* Only canonical COM names fit the board's one-byte device identity. */
static lib_u8 app_runos_product_com_number(const WCHAR *name)
{
    lib_u32 number = 0;
    if (CompareStringOrdinal(name, 3, L"COM", 3, TRUE) != CSTR_EQUAL || name[3] == L'0') return 0;
    for (const WCHAR *digit = name + 3; *digit; ++digit) {
        if (*digit < L'0' || *digit > L'9') return 0;
        number = number * 10 + (*digit - L'0');
        if (number > LIB_UINT8_MAX) return 0;
    }
    return (lib_u8)number;
}

static lib_bool app_runos_product_port_name(DEVINST device, WCHAR *name, DWORD bytes)
{
    HKEY key;
    if (CM_Open_DevNode_Key(device, KEY_QUERY_VALUE, 0, RegDisposition_OpenExisting,
            &key, CM_REGISTRY_HARDWARE) != CR_SUCCESS) return LIB_FALSE;
    LSTATUS status = RegGetValueW(key, LIB_NULL, L"PortName", RRF_RT_REG_SZ, LIB_NULL, name, &bytes);
    RegCloseKey(key);
    return status == ERROR_SUCCESS;
}

static void app_runos_product_port_device(WCHAR *id, app_runos_board_port_config *config, lib_bool *usb)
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
    if (!app_runos_product_port_name(device, name, sizeof(name)) ||
        CM_Get_DevNode_Registry_PropertyW(device, CM_DRP_SERVICE, &type, service, &bytes, 0) != CR_SUCCESS ||
        type != REG_SZ) {
        lib_c_fprintf(lib_c_stderr, "runos: skipping host port with unavailable PnP metadata\n");
        return;
    }
    app_runos_product_port_collect(config, usb, id, name, service);
}

void app_runos_product_port_collect(app_runos_board_port_config *config, lib_bool *usb,
    const wchar_t *id, const wchar_t *name, const wchar_t *service)
{
    lib_u8 number = app_runos_product_com_number(name);
    if (CompareStringOrdinal(id, 4, L"USB\\", 4, TRUE) == CSTR_EQUAL) {
        if (number && !lstrcmpiW(service, L"usbser") && !usb[number]) {
            usb[number] = LIB_TRUE;
            return;
        }
    } else if (number == 1 && !lstrcmpiW(service, L"Serial")) {
        config->com1 = LIB_TRUE;
        return;
    } else if (!lstrcmpiW(name, L"LPT1") && !lstrcmpiW(service, L"Parport")) {
        config->lpt1 = LIB_TRUE;
        return;
    }
    lib_c_fprintf(lib_c_stderr, "runos: skipping unsupported or duplicate host port %ls (%ls)\n", name, service);
}

void app_runos_product_port_resolve(app_runos_board_port_config *config, const lib_bool *usb)
{
    /* PnP enumeration order is not a stable USB port assignment. */
    for (lib_u32 number = 1; number <= LIB_UINT8_MAX; ++number) {
        if (!usb[number]) continue;
        if (number == 1 && config->com1) {
            config->com1 = LIB_FALSE;
            lib_c_fprintf(lib_c_stderr, "runos: skipping conflicting ISA and USB COM1\n");
        } else if (config->count == sizeof(config->usb)) {
            lib_c_fprintf(lib_c_stderr, "runos: skipping USB COM%u (port limit)\n", number);
        } else config->usb[config->count++] = (lib_u8)number;
    }
}

lib_status app_runos_product_host_ports(app_runos_board_port_config *config)
{
    static const WCHAR ports[] = L"{4d36e978-e325-11ce-bfc1-08002be10318}";
    const ULONG flags = CM_GETIDLIST_FILTER_CLASS | CM_GETIDLIST_FILTER_PRESENT;
    lib_bool usb[LIB_UINT8_MAX + 1] = {0};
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

    *config = (app_runos_board_port_config){0};
    for (WCHAR *id = ids; *id; id += lstrlenW(id) + 1)
        app_runos_product_port_device(id, config, usb);
    lib_release(ids);

    app_runos_product_port_resolve(config, usb);
    return LIB_STATUS_OK;
}
