/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_BOARD_BASE_DMA_BUS_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_DMA_BUS_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "nxvm-hardware/chips/dma8237/dma8237_interface.h"
typedef struct nxvm_hardware_board_base_dma_bus nxvm_hardware_board_base_dma_bus;
/* A copied bus-issued nonce, not a controller or guest-memory pointer. */
typedef struct nxvm_hardware_board_base_dma_request_binding {
    lib_uptr core_token;
    lib_u8 channel;
} nxvm_hardware_board_base_dma_request_binding;
/* Scoped transfer scratch value. A provider may update it during this call,
 * but must not retain its address or recursively advance/reset/destroy DMA.
 * Request/EOP changes through the supplied binding are allowed. */
typedef struct nxvm_hardware_board_base_latch {
    union { lib_u8 byte; lib_u16 word; } data;
} nxvm_hardware_board_base_latch;
typedef void (*nxvm_hardware_board_base_dma_device_provider)(void *owner, nxvm_hardware_board_base_latch *value);
typedef struct nxvm_hardware_board_base_dma_channel_provider {
    nxvm_hardware_board_base_dma_device_provider read_device;
    nxvm_hardware_board_base_dma_device_provider write_device;
    nxvm_hardware_board_base_dma_device_provider terminal_count;
} nxvm_hardware_board_base_dma_channel_provider;
/* Serialized construction/runtime access. The bus owns its controllers,
 * pages and latch; provider contexts are borrowed until finalization.
 * Core copies port routes atomically. Stop providers and dispatch before
 * finalize, including Core attachment teardown before routes are discarded.
 * Failure publishes no bus. Reset preserves provider bindings and nonce.
 * page_ports_plain_scratch selects one frozen board personality for 80h--8Fh:
 * false keeps standard DMA page registers; true selects sixteen independent
 * zero-reset read/write bytes, with the normal channel offsets also supplying
 * their respective DMA page addresses. */
lib_status nxvm_hardware_board_base_dma_initialize(nxvm_hardware_board_base_dma_bus **out_bus,
    x86_core_base_machine_context *machine, lib_u8 controller_count,
    lib_bool page_ports_plain_scratch);
void nxvm_hardware_board_base_dma_finalize(nxvm_hardware_board_base_dma_bus *bus);
void nxvm_hardware_board_base_dma_reset(nxvm_hardware_board_base_dma_bus *bus);
void nxvm_hardware_board_base_dma_advance_transaction(nxvm_hardware_board_base_dma_bus *bus,
    x86_core_base_machine_context *machine, lib_u64 elapsed_ticks);
lib_bool nxvm_hardware_board_base_dma_channel_exclusive(const nxvm_hardware_board_base_dma_bus *bus, lib_u8 channel);
lib_bool nxvm_hardware_board_base_dma_has_pending_request(const nxvm_hardware_board_base_dma_bus *bus);
lib_status nxvm_hardware_board_base_dma_bind_channel(nxvm_hardware_board_base_dma_bus *bus,
    lib_u8 channel, const nxvm_hardware_board_base_dma_channel_provider *provider,
    void *owner, nxvm_hardware_board_base_dma_request_binding *out_binding);
void nxvm_hardware_board_base_dma_request_assert(nxvm_hardware_board_base_dma_bus *bus,
    const nxvm_hardware_board_base_dma_request_binding *binding);
void nxvm_hardware_board_base_dma_request_deassert(nxvm_hardware_board_base_dma_bus *bus,
    const nxvm_hardware_board_base_dma_request_binding *binding);
void nxvm_hardware_board_base_dma_request_terminate(nxvm_hardware_board_base_dma_bus *bus,
    const nxvm_hardware_board_base_dma_request_binding *binding);
/* Copied live signals; controller 0/1 selects primary/secondary. An absent
 * controller reports disabled/no requests/no active grant (channel 4). */
nxvm_hardware_chips_dma8237_signals nxvm_hardware_board_base_dma_get_signals(const nxvm_hardware_board_base_dma_bus *bus,
    lib_u8 controller);
#endif
