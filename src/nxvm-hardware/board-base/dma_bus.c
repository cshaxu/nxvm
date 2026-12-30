/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "lib/types/atomic_interface.h"
#include "nxvm-hardware/board-base/dma_bus.h"
#include "x86-core-base/machine/memory_interface.h"

/* This only issues opaque binding nonces. It never selects a DMA instance. */
static lib_atomic_uptr nxvm_hardware_board_base_dma_next_request_token = 1u;

static lib_uptr nxvm_hardware_board_base_dma_request_token_allocate(void)
{
    lib_uptr expected = lib_atomic_uptr_load_explicit(&nxvm_hardware_board_base_dma_next_request_token, LIB_MEMORY_ORDER_ACQUIRE);

    while (expected != LIB_UPTR_MAX) {
        if (lib_atomic_uptr_compare_exchange_strong_explicit(
                &nxvm_hardware_board_base_dma_next_request_token, &expected, expected + 1u, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE)) {
            return (lib_uptr)expected;
        }
    }
    return 0u;
}


static void nxvm_hardware_board_base_dma_controller_reset(nxvm_hardware_board_base_dma *dma)
{
    lib_memory_set(&dma->data, 0u, sizeof(dma->data));
    if (dma->device != LIB_NULL) nxvm_hardware_chips_dma8237_reset(dma->device);
}

static void nxvm_hardware_board_base_dma_update_cascade(nxvm_hardware_board_base_dma *primary)
{
    const nxvm_hardware_chips_dma8237_signals first = nxvm_hardware_chips_dma8237_get_signals(primary->device);
    const lib_bool request = first.enabled &&
        (first.requests || first.active_channel < NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT);
    primary->data.cascade_idle = !request;
    if (primary->connect.peer->device == LIB_NULL) return;
    nxvm_hardware_chips_dma8237_set_request(primary->connect.peer->device, 0u, request);
    if (!request) {
        const nxvm_hardware_chips_dma8237_signals second = nxvm_hardware_chips_dma8237_get_signals(primary->connect.peer->device);
        primary->data.cascade_idle = !second.requests &&
            second.active_channel == NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT;
    }
}

static nxvm_hardware_board_base_dma *nxvm_hardware_board_base_dma_controller(nxvm_hardware_board_base_dma *primary, lib_u16 port_id)
{
    return ((port_id >= 0x0089u && port_id <= 0x008fu) ||
        port_id >= 0x00c0u) ? primary->connect.peer : primary;
}

static lib_u8 nxvm_hardware_board_base_dma_page_channel(lib_u16 port_id)
{
    switch (port_id) {
    case 0x0081: case 0x0089: return 2u;
    case 0x0082: case 0x008a: return 3u;
    case 0x0083: case 0x008b: return 1u;
    default: return 0u;
    }
}

static lib_u8 nxvm_hardware_board_base_dma_page_spare_index(lib_u16 port_id)
{
    switch (port_id) {
    case 0x0084: return 0u;
    case 0x0085: return 1u;
    case 0x0086: return 2u;
    case 0x0088: return 3u;
    case 0x008c: return 4u;
    case 0x008d: return 5u;
    case 0x008e: return 6u;
    default: return 7u;
    }
}


static lib_status nxvm_hardware_board_base_dma_port_read(void *owner, lib_u16 port_id, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    nxvm_hardware_board_base_dma *primary = owner;
    nxvm_hardware_board_base_dma *dma;
    lib_u8 value;

    if (primary == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    value = (lib_u8)*out_value;
    if (primary->connect.page_ports_plain_scratch &&
        port_id >= 0x80u && port_id <= 0x8fu) {
        value = primary->data.page_scratch[port_id & 0x0fu];
    } else if (port_id < 0x10u) {
        nxvm_hardware_chips_dma8237_read_register(primary->device, (lib_u8)port_id, &value);
    } else if (port_id >= 0xc0u && port_id <= 0xdeu && !(port_id & 1u)) {
        nxvm_hardware_chips_dma8237_read_register(primary->connect.peer->device,
            (lib_u8)((port_id - 0xc0u) >> 1), &value);
    } else if (port_id == 0x80u || port_id == 0x84u || port_id == 0x85u ||
        port_id == 0x86u || port_id == 0x88u ||
        (port_id >= 0x8cu && port_id <= 0x8eu)) {
        value = primary->data.page_spare[nxvm_hardware_board_base_dma_page_spare_index(port_id)];
    } else if (port_id >= 0x81u && port_id <= 0x8fu) {
        dma = nxvm_hardware_board_base_dma_controller(primary, port_id);
        value = dma->data.page[nxvm_hardware_board_base_dma_page_channel(port_id)];
    }
    *out_value = (*out_value & ~0xffu) | value;
    return LIB_STATUS_OK;
}

static lib_status nxvm_hardware_board_base_dma_port_write(void *owner, lib_u16 port_id,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    nxvm_hardware_board_base_dma *primary = owner;
    nxvm_hardware_board_base_dma *dma;
    lib_u8 selector;
    if (primary->connect.page_ports_plain_scratch &&
        port_id >= 0x80u && port_id <= 0x8fu) {
        primary->data.page_scratch[port_id & 0x0fu] = (lib_u8)value;
        return LIB_STATUS_OK;
    }
    if (port_id == 0x80u || port_id == 0x84u || port_id == 0x85u ||
        port_id == 0x86u || port_id == 0x88u ||
        (port_id >= 0x8cu && port_id <= 0x8eu)) {
        primary->data.page_spare[nxvm_hardware_board_base_dma_page_spare_index(port_id)] = (lib_u8)value;
        return LIB_STATUS_OK;
    }
    if (port_id >= 0x81u && port_id <= 0x8fu) {
        dma = nxvm_hardware_board_base_dma_controller(primary, port_id);
        dma->data.page[nxvm_hardware_board_base_dma_page_channel(port_id)] = (lib_u8)value;
        return LIB_STATUS_OK;
    }
    dma = port_id >= 0xc0u ? primary->connect.peer : primary;
    selector = (lib_u8)(port_id >= 0xc0u ? (port_id - 0xc0u) >> 1 : port_id);
    nxvm_hardware_chips_dma8237_write_register(dma->device, selector, (lib_u8)value);
    nxvm_hardware_board_base_dma_update_cascade(primary);
    return LIB_STATUS_OK;
}


typedef struct nxvm_hardware_board_base_dma_cycle_context {
    nxvm_hardware_board_base_dma *controller;
    nxvm_hardware_board_base_latch *latch;
    x86_core_base_machine_context *machine;
    lib_bool word;
} nxvm_hardware_board_base_dma_cycle_context;

static void nxvm_hardware_board_base_dma_provider_call(nxvm_hardware_board_base_dma_device_provider provider,
    void *owner, nxvm_hardware_board_base_latch *latch)
{
    if (provider == LIB_NULL) return;
    nxvm_hardware_board_base_latch value = *latch;
    provider(owner, &value);
    *latch = value;
}

static void nxvm_hardware_board_base_dma_device_before_memory(void *owner, lib_u8 channel,
    lib_u16 *value)
{
    nxvm_hardware_board_base_dma_cycle_context *context = owner;
    nxvm_hardware_board_base_dma *dma = context->controller;
    nxvm_hardware_board_base_dma_provider_call(dma->connect.read_provider[channel],
        dma->connect.device_owner[channel], context->latch);
    *value = context->word ? context->latch->data.word :
        context->latch->data.byte;
}

static void nxvm_hardware_board_base_dma_device_after_memory(void *owner, lib_u8 channel,
    lib_u16 *value)
{
    nxvm_hardware_board_base_dma_cycle_context *context = owner;
    nxvm_hardware_board_base_dma *dma = context->controller;
    if (context->word) context->latch->data.word = *value;
    else context->latch->data.byte = (lib_u8)*value;
    nxvm_hardware_board_base_dma_provider_call(dma->connect.write_provider[channel],
        dma->connect.device_owner[channel], context->latch);
}

static lib_status nxvm_hardware_board_base_dma_bus_cycle(void *owner, nxvm_hardware_chips_dma8237_cycle kind,
    lib_u8 channel, lib_u16 address, lib_u8 *byte)
{
    nxvm_hardware_board_base_dma_cycle_context *context = owner;
    nxvm_hardware_board_base_dma *dma = context->controller;
    lib_bool memory_only = kind == NXVM_HARDWARE_CHIPS_DMA8237_MEMORY_READ || kind == NXVM_HARDWARE_CHIPS_DMA8237_MEMORY_WRITE;
    lib_bool word = context->word && !memory_only;
    lib_bool write = kind == NXVM_HARDWARE_CHIPS_DMA8237_DEVICE_TO_MEMORY || kind == NXVM_HARDWARE_CHIPS_DMA8237_MEMORY_WRITE;
    static const lib_u8 page_index[2][4] = {
        {7u, 3u, 1u, 2u}, {15u, 11u, 9u, 10u}};
    nxvm_hardware_board_base_dma *primary = context->word ? dma->connect.peer : dma;
    lib_u8 page = primary->connect.page_ports_plain_scratch ?
        primary->data.page_scratch[page_index[context->word ? 1u : 0u][channel]] :
        dma->data.page[channel];
    lib_u8 bytes = word ? 2u : 1u;
    lib_u16 value = memory_only && write ? *byte : 0u;
    lib_u32 physical;
    lib_status status;
    if (kind == NXVM_HARDWARE_CHIPS_DMA8237_VERIFY) {
        nxvm_hardware_board_base_dma_provider_call(dma->connect.read_provider[channel],
            dma->connect.device_owner[channel], context->latch);
        return LIB_STATUS_OK;
    }
    if (word) page &= 0xfeu;
    physical = ((lib_u32)page << 16) + (word ? (lib_u32)address << 1 : address);
    status = x86_core_base_machine_dma_memory_cycle(context->machine, physical, bytes,
        channel, write ? X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE :
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &value,
        kind == NXVM_HARDWARE_CHIPS_DMA8237_DEVICE_TO_MEMORY ? nxvm_hardware_board_base_dma_device_before_memory : LIB_NULL,
        kind == NXVM_HARDWARE_CHIPS_DMA8237_MEMORY_TO_DEVICE ? nxvm_hardware_board_base_dma_device_after_memory : LIB_NULL,
        context);
    if (status == LIB_STATUS_OK && memory_only && !write) *byte = (lib_u8)value;
    return status;
}

static void nxvm_hardware_board_base_dma_bus_terminal(void *owner, lib_u8 channel)
{
    nxvm_hardware_board_base_dma_cycle_context *context = owner;
    nxvm_hardware_board_base_dma *dma = context->controller;
    nxvm_hardware_board_base_dma_provider_call(dma->connect.close_provider[channel],
        dma->connect.device_owner[channel], context->latch);
}

static void nxvm_hardware_board_base_dma_bus_advance(nxvm_hardware_board_base_dma *dma, nxvm_hardware_board_base_latch *latch,
    x86_core_base_machine_context *machine, lib_bool word)
{
    nxvm_hardware_board_base_dma_cycle_context context = { dma, latch, machine, word };
    nxvm_hardware_chips_dma8237_bus bus = { nxvm_hardware_board_base_dma_bus_cycle, nxvm_hardware_board_base_dma_bus_terminal, &context };
    nxvm_hardware_chips_dma8237_advance(dma->device, &bus);
}

static void nxvm_hardware_board_base_dma_set_drq(nxvm_hardware_board_base_dma *primary, nxvm_hardware_board_base_dma *secondary,
    lib_u8 channel, lib_bool asserted)
{
    nxvm_hardware_board_base_dma *dma = channel < 4u ? primary : secondary;
    if (channel == 4u || channel > 7u || dma->device == LIB_NULL) return;
    nxvm_hardware_chips_dma8237_set_request(dma->device, channel & 3u, asserted);
    nxvm_hardware_board_base_dma_update_cascade(primary);
}

lib_status nxvm_hardware_board_base_dma_bind_channel(nxvm_hardware_board_base_dma_bus *bus, lib_u8 drq_id,
    const nxvm_hardware_board_base_dma_channel_provider *provider, void *owner,
    nxvm_hardware_board_base_dma_request_binding *out_binding)
{
    nxvm_hardware_board_base_dma *dma;
    lib_u8 channel;
    nxvm_hardware_board_base_latch *latch;
    nxvm_hardware_board_base_dma *primary;
    nxvm_hardware_board_base_dma *secondary;

    if (bus == LIB_NULL ||
        provider == LIB_NULL || out_binding == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    latch = &bus->latch;
    primary = &bus->primary;
    secondary = &bus->secondary;
    if (drq_id <= 3u) {
        dma = primary;
        channel = drq_id;
    } else if (drq_id >= 5u && drq_id <= 7u) {
        dma = secondary;
        channel = drq_id - 4u;
    } else {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (dma->device == LIB_NULL || dma->connect.latch != latch || dma->connect.peer == LIB_NULL ||
        dma->connect.device_owner[channel] != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    if (primary->connect.request_token == 0u) {
        primary->connect.request_token = nxvm_hardware_board_base_dma_request_token_allocate();
        if (primary->connect.request_token == 0u) return LIB_STATUS_INTERNAL_ERROR;
    }
    dma->connect.read_provider[channel] = provider->read_device;
    dma->connect.write_provider[channel] = provider->write_device;
    dma->connect.close_provider[channel] = provider->terminal_count;
    dma->connect.device_owner[channel] = owner;
    out_binding->core_token = primary->connect.request_token;
    out_binding->channel = drq_id;
    return LIB_STATUS_OK;
}

static lib_bool nxvm_hardware_board_base_dma_binding_matches(const nxvm_hardware_board_base_dma_bus *bus,
    const nxvm_hardware_board_base_dma_request_binding *binding)
{
    return bus != LIB_NULL && binding != LIB_NULL && binding->core_token != 0u &&
        binding->core_token == bus->primary.connect.request_token &&
        bus->primary.connect.peer == &bus->secondary;
}

void nxvm_hardware_board_base_dma_request_assert(nxvm_hardware_board_base_dma_bus *bus,
    const nxvm_hardware_board_base_dma_request_binding *binding)
{
    if (!nxvm_hardware_board_base_dma_binding_matches(bus, binding)) return;
    nxvm_hardware_board_base_dma_set_drq(&bus->primary, &bus->secondary,
        binding->channel, LIB_TRUE);
}

void nxvm_hardware_board_base_dma_request_deassert(nxvm_hardware_board_base_dma_bus *bus,
    const nxvm_hardware_board_base_dma_request_binding *binding)
{
    if (!nxvm_hardware_board_base_dma_binding_matches(bus, binding)) return;
    nxvm_hardware_board_base_dma_set_drq(&bus->primary, &bus->secondary,
        binding->channel, LIB_FALSE);
}

void nxvm_hardware_board_base_dma_request_terminate(nxvm_hardware_board_base_dma_bus *bus,
    const nxvm_hardware_board_base_dma_request_binding *binding)
{
    nxvm_hardware_board_base_dma *dma;
    lib_u8 channel;
    if (!nxvm_hardware_board_base_dma_binding_matches(bus, binding)) return;
    if (binding->channel <= 3u) {
        dma = &bus->primary;
        channel = binding->channel;
    } else if (binding->channel >= 5u && binding->channel <= 7u) {
        dma = &bus->secondary;
        channel = binding->channel - 4u;
    } else {
        return;
    }
    if (dma->device != LIB_NULL &&
        nxvm_hardware_chips_dma8237_get_signals(dma->device).active_channel == channel) {
        nxvm_hardware_chips_dma8237_terminate(dma->device);
    }
}


lib_status nxvm_hardware_board_base_dma_initialize(nxvm_hardware_board_base_dma_bus **out_bus,
    x86_core_base_machine_context *machine, lib_u8 controller_count,
    lib_bool page_ports_plain_scratch)
{
    static const lib_u16 primary_page_ports[] = {
        0x0081, 0x0082, 0x0083
    };
    static const lib_u16 secondary_page_ports[] = {
        0x0087, 0x0089, 0x008a, 0x008b, 0x008f
    };
    static const lib_u16 spare_page_ports[] = {
        0x0080, 0x0084, 0x0085, 0x0086, 0x0088, 0x008c, 0x008d, 0x008e
    };
    x86_core_base_machine_port_route routes[48];
    lib_size count = 0u;
    lib_uptr index;
    lib_status status;
    nxvm_hardware_board_base_dma_bus *bus;
    nxvm_hardware_board_base_latch *latch;
    nxvm_hardware_board_base_dma *primary;
    nxvm_hardware_board_base_dma *secondary;

    if (out_bus == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_bus = LIB_NULL;
    if (machine == LIB_NULL ||
        (controller_count != 1u && controller_count != 2u) ||
        (page_ports_plain_scratch != LIB_FALSE &&
         page_ports_plain_scratch != LIB_TRUE)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    bus = lib_allocate_zero(1u, sizeof(*bus));
    if (bus == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    latch = &bus->latch;
    primary = &bus->primary;
    secondary = &bus->secondary;
    primary->connect.latch = latch;
    primary->connect.peer = secondary;
    primary->connect.page_ports_plain_scratch = page_ports_plain_scratch;
    secondary->connect.latch = latch;
    secondary->connect.peer = primary;
    status = nxvm_hardware_chips_dma8237_create(&primary->device);
    if (status == LIB_STATUS_OK && controller_count == 2u) {
        status = nxvm_hardware_chips_dma8237_create(&secondary->device);
    }
    if (status != LIB_STATUS_OK) {
        nxvm_hardware_board_base_dma_finalize(bus);
        return status;
    }
    for (index = 0; index < 0x10u; ++index) {
        routes[count++] = (x86_core_base_machine_port_route) {(lib_u16)index,
            index <= 8u || index == 13u ? nxvm_hardware_board_base_dma_port_read : LIB_NULL,
            nxvm_hardware_board_base_dma_port_write, primary, LIB_FALSE, 0u};
    }
    if (page_ports_plain_scratch) {
        for (index = 0u; index < 0x10u; ++index) {
            routes[count++] = (x86_core_base_machine_port_route) {
                (lib_u16)(0x0080u + index), nxvm_hardware_board_base_dma_port_read, nxvm_hardware_board_base_dma_port_write,
                primary, LIB_FALSE, 0x0090u};
        }
    } else {
        for (index = 0; index < sizeof(primary_page_ports) /
                sizeof(primary_page_ports[0]);
             ++index) {
            routes[count++] = (x86_core_base_machine_port_route) {primary_page_ports[index],
                nxvm_hardware_board_base_dma_port_read, nxvm_hardware_board_base_dma_port_write, primary, LIB_FALSE, 0x0090u};
        }
    }
    if (controller_count == 2u && !page_ports_plain_scratch) {
        for (index = 0; index < sizeof(spare_page_ports) /
            sizeof(spare_page_ports[0]); ++index) {
            routes[count++] = (x86_core_base_machine_port_route) {spare_page_ports[index],
                nxvm_hardware_board_base_dma_port_read, nxvm_hardware_board_base_dma_port_write, primary, LIB_FALSE, 0x0090u};
        }
        for (index = 0; index < sizeof(secondary_page_ports) /
                sizeof(secondary_page_ports[0]); ++index) {
            routes[count++] = (x86_core_base_machine_port_route) {secondary_page_ports[index],
                nxvm_hardware_board_base_dma_port_read, nxvm_hardware_board_base_dma_port_write, primary, LIB_FALSE, 0x0090u};
        }
    }
    if (controller_count == 2u) {
        for (index = 0u; index < 0x10u; ++index) {
            routes[count++] = (x86_core_base_machine_port_route) {
                (lib_u16)(0x00c0u + index * 2u),
                index <= 8u || index == 13u ? nxvm_hardware_board_base_dma_port_read : LIB_NULL,
                nxvm_hardware_board_base_dma_port_write, primary, LIB_FALSE, 0u};
        }
    }
    status = x86_core_base_machine_install_port_routes(machine, routes, count);
    if (status != LIB_STATUS_OK) {
        nxvm_hardware_board_base_dma_finalize(bus);
    } else {
        *out_bus = bus;
    }
    return status;
}


void nxvm_hardware_board_base_dma_reset(nxvm_hardware_board_base_dma_bus *bus)
{
    if (bus == LIB_NULL) return;
    nxvm_hardware_board_base_latch *latch = &bus->latch;
    nxvm_hardware_board_base_dma *primary = &bus->primary;
    nxvm_hardware_board_base_dma *secondary = &bus->secondary;
    lib_memory_set(&latch->data, 0u, sizeof(latch->data));
    nxvm_hardware_board_base_dma_controller_reset(primary);
    nxvm_hardware_board_base_dma_controller_reset(secondary);
}

static lib_bool nxvm_hardware_board_base_dma_advance_one(nxvm_hardware_board_base_latch *latch, nxvm_hardware_board_base_dma *primary,
    nxvm_hardware_board_base_dma *secondary, x86_core_base_machine_context *machine)
{
    if (secondary->device == LIB_NULL) {
        const nxvm_hardware_chips_dma8237_signals first = nxvm_hardware_chips_dma8237_get_signals(primary->device);
        if (!first.enabled) return LIB_FALSE;
        if (first.active_channel < 4u) nxvm_hardware_board_base_dma_bus_advance(primary, latch, machine, LIB_FALSE);
        else if (first.requests) nxvm_hardware_chips_dma8237_grant(primary->device,
            nxvm_hardware_chips_dma8237_select(primary->device, first.requests), LIB_FALSE);
        else return LIB_FALSE;
        return LIB_TRUE;
    }
    const nxvm_hardware_chips_dma8237_signals second = nxvm_hardware_chips_dma8237_get_signals(secondary->device);
    if (!second.enabled) return LIB_FALSE;
    if (second.active_channel != 0u && second.active_channel < 4u) {
        nxvm_hardware_board_base_dma_bus_advance(secondary, latch, machine, LIB_TRUE);
        return LIB_TRUE;
    }
    const nxvm_hardware_chips_dma8237_signals first = nxvm_hardware_chips_dma8237_get_signals(primary->device);
    if (first.enabled && first.active_channel < 4u) {
        nxvm_hardware_board_base_dma_bus_advance(primary, latch, machine, LIB_FALSE);
        if (second.active_channel == 0u &&
            nxvm_hardware_chips_dma8237_get_signals(primary->device).active_channel == 4u) {
            nxvm_hardware_chips_dma8237_release(secondary->device);
        }
        return LIB_TRUE;
    }
    if (second.active_channel == 0u) return LIB_FALSE;
    lib_u8 requests = second.requests & 0x0eu;
    if (first.enabled && first.requests) requests |= second.requests & 1u;
    const lib_u8 channel = nxvm_hardware_chips_dma8237_select(secondary->device, requests);
    if (channel == 4u) return LIB_FALSE;
    nxvm_hardware_chips_dma8237_grant(secondary->device, channel, channel == 0u);
    if (channel == 0u) {
        nxvm_hardware_chips_dma8237_grant(primary->device,
            nxvm_hardware_chips_dma8237_select(primary->device, first.requests), LIB_FALSE);
    }
    return LIB_TRUE;
}

static lib_bool nxvm_hardware_board_base_dma_no_competitor(nxvm_hardware_chips_dma8237_signals signals,
    lib_u8 channel)
{
    return !(signals.requests & ~(1u << channel)) &&
        (signals.active_channel == NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT || signals.active_channel == channel);
}

lib_bool nxvm_hardware_board_base_dma_channel_exclusive(const nxvm_hardware_board_base_dma_bus *bus, lib_u8 channel)
{
    if (bus == LIB_NULL || bus->primary.device == LIB_NULL ||
        channel >= NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT) return LIB_FALSE;
    return nxvm_hardware_board_base_dma_no_competitor(
        nxvm_hardware_chips_dma8237_get_signals(bus->primary.device), channel) &&
        (bus->secondary.device == LIB_NULL || nxvm_hardware_board_base_dma_no_competitor(
            nxvm_hardware_chips_dma8237_get_signals(bus->secondary.device), 0u));
}

lib_bool nxvm_hardware_board_base_dma_has_pending_request(const nxvm_hardware_board_base_dma_bus *bus)
{
    lib_bool cascade_request = LIB_TRUE;
    if (bus == LIB_NULL || bus->primary.device == LIB_NULL) return LIB_FALSE;
    /* A write, DRQ change or service step refreshes the idle proof.
     * During active service a callback may observe live channel changes. */
    if (bus->primary.data.cascade_idle) return LIB_FALSE;
    if (bus->secondary.device != LIB_NULL) {
        const nxvm_hardware_chips_dma8237_signals second = nxvm_hardware_chips_dma8237_get_signals(bus->secondary.device);
        if (!second.enabled) return LIB_FALSE;
        if (second.active_channel < 4u || (second.requests & 0x0eu)) return LIB_TRUE;
        cascade_request = (second.requests & 1u) != 0u;
    }
    const nxvm_hardware_chips_dma8237_signals first = nxvm_hardware_chips_dma8237_get_signals(bus->primary.device);
    return first.enabled && (first.active_channel < 4u ||
        (cascade_request && first.requests));
}

void nxvm_hardware_board_base_dma_advance_transaction(nxvm_hardware_board_base_dma_bus *bus,
    x86_core_base_machine_context *machine, lib_u64 elapsed_ticks)
{
    lib_u64 tick;
    if (bus == LIB_NULL || bus->primary.device == LIB_NULL || machine == LIB_NULL) return;
    for (tick = 0u; tick < elapsed_ticks; ++tick) {
        /* Register writes and DRQ changes already maintain the cascade.
         * Only a service step can change it here or make more clocks useful. */
        if (!nxvm_hardware_board_base_dma_advance_one(&bus->latch,
                &bus->primary, &bus->secondary, machine)) return;
        nxvm_hardware_board_base_dma_update_cascade(&bus->primary);
    }
}

void nxvm_hardware_board_base_dma_finalize(nxvm_hardware_board_base_dma_bus *bus)
{
    if (bus == LIB_NULL) return;
    nxvm_hardware_chips_dma8237_destroy(bus->primary.device);
    nxvm_hardware_chips_dma8237_destroy(bus->secondary.device);
    lib_release(bus);
}

nxvm_hardware_chips_dma8237_signals nxvm_hardware_board_base_dma_get_signals(const nxvm_hardware_board_base_dma_bus *bus,
    lib_u8 controller)
{
    const nxvm_hardware_chips_dma8237_device *chip = bus == LIB_NULL || controller > 1u ? LIB_NULL :
        (controller ? bus->secondary.device : bus->primary.device);
    return chip != LIB_NULL ? nxvm_hardware_chips_dma8237_get_signals(chip) :
        (nxvm_hardware_chips_dma8237_signals) {0u, 4u, LIB_FALSE};
}
