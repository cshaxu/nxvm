/* Optional x64 Windows host module, built against libslirp 4.9 or newer. */
#include <slirp/libslirp.h>
#include "link_interface.h"

typedef struct app_runos_network_nat {
    Slirp *stack;
    HANDLE wake;
    SlirpConfig config;
    struct sockaddr_in source;
    app_runos_network_receive receive;
    void *owner;
    WSAPOLLFD sockets[512];
    unsigned count;
    int delivered;
    int overflow;
    int socket_error;
} app_runos_network_nat;

static int64_t app_runos_network_time(void *context)
{
    (void)context;
    LARGE_INTEGER counter, frequency;
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return counter.QuadPart / frequency.QuadPart * 1000000000 +
        counter.QuadPart % frequency.QuadPart * 1000000000 / frequency.QuadPart;
}

static slirp_ssize_t app_runos_network_reply(const void *buffer, size_t size, void *context)
{
    app_runos_network_nat *nat = context;
    if (size >= 14 && size <= 1518) {
        nat->receive(nat->owner, buffer, (uint32_t)size);
        nat->delivered = 1;
    }
    return (slirp_ssize_t)size;
}

static int app_runos_network_add(SOCKET socket, int events, void *context)
{
    app_runos_network_nat *nat = context;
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

static int app_runos_network_events(int index, void *context)
{
    app_runos_network_nat *nat = context;
    if (index < 0) return SLIRP_POLL_ERR;
    const short ready = nat->sockets[index].revents;
    int events = 0;
    if (ready & POLLRDNORM) events |= SLIRP_POLL_IN;
    if (ready & POLLWRNORM) events |= SLIRP_POLL_OUT;
    if (ready & POLLHUP) events |= SLIRP_POLL_HUP;
    if (ready & (POLLNVAL | POLLERR)) events |= SLIRP_POLL_ERR;
    return events;
}

static int app_runos_network_service(void *context)
{
    app_runos_network_nat *nat = context;
    uint32_t timeout = 0;
    nat->count = 0;
    nat->overflow = nat->delivered = 0;
    slirp_pollfds_fill_socket(nat->stack, &timeout, app_runos_network_add, nat);
    const int failed = nat->count && WSAPoll(nat->sockets, nat->count, 0) == SOCKET_ERROR;
    slirp_pollfds_poll(nat->stack, failed, app_runos_network_events, nat);
    return failed || nat->overflow || nat->socket_error ? -1 : nat->delivered;
}

static void app_runos_network_send(void *context, const uint8_t *frame, uint32_t bytes)
{
    app_runos_network_nat *nat = context;
    slirp_input(nat->stack, frame, (int)bytes);
}

static void app_runos_network_close(void *context)
{
    app_runos_network_nat *nat = context;
    if (nat->stack) slirp_cleanup(nat->stack);
    free(nat);
    WSACleanup();
}

/* Wake the existing HLT wait. Only the Machine thread polls and drains
 * sockets. A receive or send rearms the corresponding Winsock event. */
static void app_runos_network_register(SOCKET socket, void *context)
{
    app_runos_network_nat *nat = context;
    if (WSAEventSelect(socket, nat->wake, FD_READ | FD_WRITE | FD_CONNECT | FD_CLOSE))
        nat->socket_error = 1;
}

static void app_runos_network_unregister(SOCKET socket, void *context)
{
    (void)context;
    WSAEventSelect(socket, NULL, 0);
}

static void app_runos_network_notify(void *context)
{
    app_runos_network_nat *nat = context;
    SetEvent(nat->wake);
}

static void app_runos_network_error(const char *message, void *context)
{
    (void)context;
    OutputDebugStringA(message);
}

static int app_runos_network_reset(void *context)
{
    static const SlirpCb callbacks = {
        .send_packet = app_runos_network_reply, .clock_get_ns = app_runos_network_time,
        .register_poll_socket = app_runos_network_register,
        .unregister_poll_socket = app_runos_network_unregister,
        .notify = app_runos_network_notify, .guest_error = app_runos_network_error
    };
    app_runos_network_nat *nat = context;
    if (nat->stack) slirp_cleanup(nat->stack);
    nat->stack = slirp_new(&nat->config, &callbacks, nat);
    return nat->stack != NULL;
}

__declspec(dllexport) int app_runos_network_open_v1(app_runos_network_link *link, unsigned index,
    const char *source, void *wake, app_runos_network_receive receive, void *owner)
{
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data)) return 0;
    app_runos_network_nat *nat = calloc(1, sizeof(*nat));
    if (!nat) {
        WSACleanup();
        return 0;
    }
    nat->owner = owner;
    nat->wake = wake;
    nat->receive = receive;
    const uint32_t base = 0x0a000200u + index * 256u;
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
            app_runos_network_close(nat);
            return 0;
        }
        SOCKET probe = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        const int valid = probe != INVALID_SOCKET &&
            bind(probe, (const struct sockaddr *)&nat->source, sizeof(nat->source)) == 0;
        if (probe != INVALID_SOCKET) closesocket(probe);
        if (!valid) {
            app_runos_network_close(nat);
            return 0;
        }
        nat->config.outbound_addr = &nat->source;
    }
    if (!app_runos_network_reset(nat)) {
        app_runos_network_close(nat);
        return 0;
    }
    *link = (app_runos_network_link){nat, app_runos_network_send, app_runos_network_service,
        app_runos_network_reset, app_runos_network_close};
    return 1;
}
