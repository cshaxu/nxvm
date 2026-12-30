/* Optional x64 Windows host module, built against libslirp 4.9 or newer. */
#include <slirp/libslirp.h>
#include "link_interface.h"

typedef struct dll_runos_network_nat {
    Slirp *stack;
    HANDLE wake;
    SlirpConfig config;
    struct sockaddr_in source;
    dll_runos_network_receive receive;
    void *owner;
    WSAPOLLFD sockets[512];
    unsigned count;
    int delivered;
    int overflow;
    int socket_error;
} dll_runos_network_nat;

static lib_i64 dll_runos_network_time(void *context)
{
    (void)context;
    LARGE_INTEGER counter, frequency;
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return counter.QuadPart / frequency.QuadPart * 1000000000 +
        counter.QuadPart % frequency.QuadPart * 1000000000 / frequency.QuadPart;
}

static slirp_ssize_t dll_runos_network_reply(const void *buffer, lib_size size, void *context)
{
    dll_runos_network_nat *nat = context;
    if (size >= 14 && size <= 1518) {
        nat->receive(nat->owner, buffer, (lib_u32)size);
        nat->delivered = 1;
    }
    return (slirp_ssize_t)size;
}

static int dll_runos_network_add(SOCKET socket, int events, void *context)
{
    dll_runos_network_nat *nat = context;
    if (nat->count == sizeof(nat->sockets) / sizeof(nat->sockets[0])) {
        nat->overflow = 1;
        return -1;
    }
    short mask = 0;
    if (events & SLIRP_POLL_IN) mask |= POLLRDNORM;
    if (events & SLIRP_POLL_OUT) mask |= POLLWRNORM;
    nat->sockets[nat->count] = (WSAPOLLFD){socket, mask, 0};
    return (int)nat->count++;
}

static int dll_runos_network_events(int index, void *context)
{
    dll_runos_network_nat *nat = context;
    if (index < 0) return SLIRP_POLL_ERR;
    const short ready = nat->sockets[index].revents;
    int events = 0;
    if (ready & POLLRDNORM) events |= SLIRP_POLL_IN;
    if (ready & POLLWRNORM) events |= SLIRP_POLL_OUT;
    if (ready & POLLHUP) events |= SLIRP_POLL_HUP;
    if (ready & (POLLNVAL | POLLERR)) events |= SLIRP_POLL_ERR;
    return events;
}

static int dll_runos_network_service(void *context)
{
    dll_runos_network_nat *nat = context;
    lib_u32 timeout = 0;
    nat->count = 0;
    nat->overflow = nat->delivered = 0;
    slirp_pollfds_fill_socket(nat->stack, &timeout, dll_runos_network_add, nat);
    const int failed = nat->count && WSAPoll(nat->sockets, nat->count, 0) == SOCKET_ERROR;
    slirp_pollfds_poll(nat->stack, failed, dll_runos_network_events, nat);
    return failed || nat->overflow || nat->socket_error ? -1 : nat->delivered;
}

static void dll_runos_network_send(void *context, const lib_u8 *frame, lib_u32 bytes)
{
    dll_runos_network_nat *nat = context;
    slirp_input(nat->stack, frame, (int)bytes);
}

static void dll_runos_network_close(void *context)
{
    dll_runos_network_nat *nat = context;
    if (nat->stack) slirp_cleanup(nat->stack);
    free(nat);
    WSACleanup();
}

/* Wake the existing HLT wait. Only the Machine thread polls and drains
 * sockets. A receive or send rearms the corresponding Winsock event. */
static void dll_runos_network_register(SOCKET socket, void *context)
{
    dll_runos_network_nat *nat = context;
    if (WSAEventSelect(socket, nat->wake, FD_READ | FD_WRITE | FD_CONNECT | FD_CLOSE))
        nat->socket_error = 1;
}

static void dll_runos_network_unregister(SOCKET socket, void *context)
{
    (void)context;
    WSAEventSelect(socket, NULL, 0);
}

static void dll_runos_network_notify(void *context)
{
    dll_runos_network_nat *nat = context;
    SetEvent(nat->wake);
}

static void dll_runos_network_error(const char *message, void *context)
{
    (void)context;
    OutputDebugStringA(message);
}

static int dll_runos_network_reset(void *context)
{
    static const SlirpCb callbacks = {
        .send_packet = dll_runos_network_reply, .clock_get_ns = dll_runos_network_time,
        .register_poll_socket = dll_runos_network_register,
        .unregister_poll_socket = dll_runos_network_unregister,
        .notify = dll_runos_network_notify, .guest_error = dll_runos_network_error
    };
    dll_runos_network_nat *nat = context;
    if (nat->stack) slirp_cleanup(nat->stack);
    nat->stack = slirp_new(&nat->config, &callbacks, nat);
    return nat->stack != NULL;
}

__declspec(dllexport) int dll_runos_network_open_v1(dll_runos_network_link *link, unsigned index,
    const char *source, void *wake, dll_runos_network_receive receive, void *owner)
{
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data)) return 0;
    dll_runos_network_nat *nat = calloc(1, sizeof(*nat));
    if (!nat) {
        WSACleanup();
        return 0;
    }
    nat->owner = owner;
    nat->wake = wake;
    nat->receive = receive;
    const lib_u32 base = 0x0a000200u + index * 256u;
    nat->config = (SlirpConfig){
        .version = 6, .in_enabled = true, .disable_host_loopback = true,
        .vnetwork.s_addr = htonl(base), .vnetmask.s_addr = htonl(0xffffff00u),
        .vhost.s_addr = htonl(base + 2), .vdhcp_start.s_addr = htonl(base + 15),
        .vnameserver.s_addr = htonl(base + 3)
    };
    if (*source) {
        nat->source.sin_family = AF_INET;
        if (inet_pton(AF_INET, source, &nat->source.sin_addr) != 1 ||
            nat->source.sin_addr.s_addr == INADDR_ANY) {
            dll_runos_network_close(nat);
            return 0;
        }
        SOCKET probe = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        const int valid = probe != INVALID_SOCKET &&
            bind(probe, (const struct sockaddr *)&nat->source, sizeof(nat->source)) == 0;
        if (probe != INVALID_SOCKET) closesocket(probe);
        if (!valid) {
            dll_runos_network_close(nat);
            return 0;
        }
        nat->config.outbound_addr = &nat->source;
    }
    if (!dll_runos_network_reset(nat)) {
        dll_runos_network_close(nat);
        return 0;
    }
    *link = (dll_runos_network_link){nat, dll_runos_network_send, dll_runos_network_service,
        dll_runos_network_reset, dll_runos_network_close};
    return 1;
}
