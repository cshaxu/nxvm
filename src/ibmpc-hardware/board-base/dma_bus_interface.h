/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_BOARD_BASE_DMA_BUS_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_DMA_BUS_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "ibmpc-hardware/chips/dma8237/dma8237_interface.h"
typedef struct ibmpc_hardware_board_base_dma_bus ibmpc_hardware_board_base_dma_bus;
/* A copied bus-issued nonce, not a controller or guest-memory pointer. */
typedef struct ibmpc_hardware_board_base_dma_request_binding {
    lib_uptr core_token;
    lib_u8 channel;
} ibmpc_hardware_board_base_dma_request_binding;
/* Scoped transfer scratch value. A provider may update it during this call,
 * but must not retain its address or recursively advance/reset/destroy DMA.
 * Request/EOP changes through the supplied binding are allowed. */
typedef struct ibmpc_hardware_board_base_latch {
    union { lib_u8 byte; lib_u16 word; } data;
} ibmpc_hardware_board_base_latch;
typedef void (*ibmpc_hardware_board_base_dma_device_provider)(void *owner, ibmpc_hardware_board_base_latch *value);
typedef struct ibmpc_hardware_board_base_dma_channel_provider {
    ibmpc_hardware_board_base_dma_device_provider read_device;
    ibmpc_hardware_board_base_dma_device_provider write_device;
    ibmpc_hardware_board_base_dma_device_provider terminal_count;
} ibmpc_hardware_board_base_dma_channel_provider;
/* Serialized construction/runtime access. The bus owns its controllers,
 * pages and latch; provider contexts are borrowed until finalization.
 * Core copies port routes atomically. Stop providers and dispatch before
 * finalize, including Core attachment teardown before routes are discarded.
 * Failure publishes no bus. Reset preserves provider bindings and nonce.
 * page_ports_plain_scratch selects one frozen board personality for 80h--8Fh:
 * false keeps standard DMA page registers; true selects sixteen independent
 * zero-reset read/write bytes, with the normal channel offsets also supplying
 * their respective DMA page addresses. */
lib_status ibmpc_hardware_board_base_dma_initialize(ibmpc_hardware_board_base_dma_bus **out_bus,
    x86_core_base_machine_context *machine, lib_u8 controller_count,
    lib_bool page_ports_plain_scratch);
void ibmpc_hardware_board_base_dma_finalize(ibmpc_hardware_board_base_dma_bus *bus);
void ibmpc_hardware_board_base_dma_reset(ibmpc_hardware_board_base_dma_bus *bus);
void ibmpc_hardware_board_base_dma_advance_transaction(ibmpc_hardware_board_base_dma_bus *bus,
    x86_core_base_machine_context *machine, lib_u64 elapsed_ticks);
lib_bool ibmpc_hardware_board_base_dma_channel_exclusive(const ibmpc_hardware_board_base_dma_bus *bus, lib_u8 channel);
lib_bool ibmpc_hardware_board_base_dma_has_pending_request(const ibmpc_hardware_board_base_dma_bus *bus);
lib_status ibmpc_hardware_board_base_dma_bind_channel(ibmpc_hardware_board_base_dma_bus *bus,
    lib_u8 channel, const ibmpc_hardware_board_base_dma_channel_provider *provider,
    void *owner, ibmpc_hardware_board_base_dma_request_binding *out_binding);
void ibmpc_hardware_board_base_dma_request_assert(ibmpc_hardware_board_base_dma_bus *bus,
    const ibmpc_hardware_board_base_dma_request_binding *binding);
void ibmpc_hardware_board_base_dma_request_deassert(ibmpc_hardware_board_base_dma_bus *bus,
    const ibmpc_hardware_board_base_dma_request_binding *binding);
void ibmpc_hardware_board_base_dma_request_terminate(ibmpc_hardware_board_base_dma_bus *bus,
    const ibmpc_hardware_board_base_dma_request_binding *binding);
/* Copied live signals; controller 0/1 selects primary/secondary. An absent
 * controller reports disabled/no requests/no active grant (channel 4). */
ibmpc_hardware_chips_dma8237_signals ibmpc_hardware_board_base_dma_get_signals(const ibmpc_hardware_board_base_dma_bus *bus,
    lib_u8 controller);
#endif
