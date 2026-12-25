#include "peer.h"
#include "lib/types/memory_interface.h"

/* Point-to-point test LAN, no forwarding, default route or DNS. */
static const lib_u8 app_runos_board_peer_mac[] = {2,0,0,0,0,1};
static const lib_u8 app_runos_board_peer_ip[] = {10,0,2,2};

static lib_u16 app_runos_board_checksum(const lib_u8 *data, lib_size size)
{
    lib_u32 sum = 0;
    for (lib_size i = 0; i < size; ++i) sum += (lib_u32)data[i] << ((i & 1u) * 8u);
    while (sum >> 16u) sum = (sum & 65535u) + (sum >> 16u);
    return (lib_u16)~sum;
}

static lib_u8 app_runos_board_discover(const lib_u8 *p, lib_size size, lib_bool *disable_netbios)
{
    lib_u8 kind = 0;
    lib_bool microsoft = LIB_FALSE, requested = LIB_FALSE;
    for (lib_size i = 0; i < size;) {
        const lib_u8 type = p[i++];
        if (!type) continue;
        if (type == 255u) break;
        if (i == size) return 0;
        const lib_u8 bytes = p[i++];
        if (bytes > size - i) return 0;
        if (type == 53u && bytes == 1u) kind = p[i];
        if (type == 60u) microsoft = bytes == 8 && !lib_memory_compare(p + i, "MSFT 5.0", 8);
        if (type == 55u) requested = lib_memory_find(p + i, 43, bytes) != LIB_NULL;
        i += bytes;
    }
    *disable_netbios = microsoft && requested;
    return kind;
}

static lib_size app_runos_board_lease(lib_u8 *ip, lib_size bytes)
{
    /* BOOTP fixed block, magic cookie, bounded DHCP option list. */
    lib_u8 *boot = ip + 28;
    static const lib_u8 options[] = {
        53,1,2, 54,4,10,0,2,2, 51,4,0,1,81,128, 1,4,255,255,255,0,
        /* A stable connection suffix scopes discovery to this isolated link. */
        15,10,'r','u','n','o','s','.','t','e','s','t', 255
    };
    static const lib_u8 cookie[] = {99,130,83,99};
    if (bytes < 268 || ip[20] || ip[21] != 68 || ip[22] || ip[23] != 67 ||
        boot[0] != 1 || lib_memory_compare(boot + 236, cookie, 4)) return 0;
    lib_bool disable_netbios;
    const lib_u8 kind = app_runos_board_discover(boot + 240, bytes - 268, &disable_netbios);
    if (kind != 1 && kind != 3) return 0;
    lib_memory_set(ip + 16, 255, 4);
    ip[21] = 67; ip[23] = 68;
    ip[24] = 1; ip[25] = 52;
    ip[26] = ip[27] = 0;
    boot[0] = 2;
    lib_memory_set(boot + 12, 0, 16);
    lib_memory_copy(boot + 16, app_runos_board_peer_ip, 4);
    boot[19] = 15;
    lib_memory_set(boot + 44, 0, 192);
    lib_memory_set(boot + 240, 0, 60);
    lib_memory_copy(boot + 240, options, sizeof(options));
    if (disable_netbios) {
        /* MS-DHCPE 2.2.2.1: no NetBIOS peers on this point-to-point link. */
        static const lib_u8 vendor[] = {43,6,1,4,0,0,0,2,255};
        lib_memory_copy(boot + 240 + sizeof(options) - 1, vendor, sizeof(vendor));
    }
    if (kind == 3) boot[242] = 5;
    return 328;
}

static lib_bool app_runos_board_echo(lib_u8 *ip, lib_size bytes)
{
    if (ip[20] != 8 || ip[21] || lib_memory_compare(ip + 16, app_runos_board_peer_ip, 4) ||
        app_runos_board_checksum(ip + 20, bytes - 20)) return LIB_FALSE;
    ip[20] = ip[22] = ip[23] = 0;
    const lib_u16 sum = app_runos_board_checksum(ip + 20, bytes - 20);
    lib_memory_copy(ip + 22, &sum, 2);
    lib_memory_copy(ip + 16, ip + 12, 4);
    return LIB_TRUE;
}

static lib_size app_runos_board_ipv4(lib_u8 *ip, lib_size size)
{
    lib_size bytes = (lib_size)ip[2] * 256u + ip[3];
    if (ip[0] != 0x45 || bytes < 28 || bytes > size || (ip[6] & 0x3fu) || ip[7] ||
        app_runos_board_checksum(ip, 20)) return 0;
    if (ip[9] == 17) {
        if ((lib_size)ip[24] * 256u + ip[25] != bytes - 20) return 0;
        bytes = app_runos_board_lease(ip, bytes);
        if (!bytes) return 0;
    } else if (ip[9] != 1 || !app_runos_board_echo(ip, bytes)) {
        return 0;
    }
    lib_memory_copy(ip + 12, app_runos_board_peer_ip, 4);
    ip[2] = (lib_u8)(bytes >> 8);
    ip[3] = (lib_u8)bytes;
    ip[8] = 64;
    ip[10] = ip[11] = 0;
    const lib_u16 sum = app_runos_board_checksum(ip, 20);
    lib_memory_copy(ip + 10, &sum, 2);
    return bytes + 14;
}

lib_size app_runos_board_peer(lib_u8 *frame, lib_size bytes)
{
    if (bytes < 42 || frame[12] != 8) return 0;
    lib_u8 *body = frame + 14;
    if (frame[13] == 6) {
        static const lib_u8 request[] = {0,1,8,0,6,4,0,1};
        if (lib_memory_compare(body, request, 8) || lib_memory_compare(body + 24, app_runos_board_peer_ip, 4)) return 0;
        body[7] = 2;
        lib_memory_copy(body + 18, body + 8, 10);
        lib_memory_copy(body + 8, app_runos_board_peer_mac, 6);
        lib_memory_copy(body + 14, app_runos_board_peer_ip, 4);
        bytes = 42;
    } else {
        if (frame[13]) return 0;
        bytes = app_runos_board_ipv4(body, bytes - 14);
        if (!bytes) return 0;
    }
    lib_memory_copy(frame, frame + 6, 6);
    lib_memory_copy(frame + 6, app_runos_board_peer_mac, 6);
    if (bytes >= 60) return bytes;
    lib_memory_set(frame + bytes, 0, 60 - bytes);
    return 60;
}
