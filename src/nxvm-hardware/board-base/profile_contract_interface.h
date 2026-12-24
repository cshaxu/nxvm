#ifndef NXVM_HARDWARE_BOARD_BASE_CONTRACT_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_CONTRACT_INTERFACE_H

#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "lib/types/scalar_interface.h"

#define NXVM_HARDWARE_BOARD_BASE_CONTRACT_PORT_LEAF_CAPACITY 96u
#define NXVM_HARDWARE_BOARD_BASE_CONTRACT_MEMORY_WINDOW_CAPACITY 8u
#define NXVM_HARDWARE_BOARD_BASE_CONTRACT_ROUTE_CAPACITY 8u

typedef enum nxvm_hardware_board_base_contract_firmware_policy {
    NXVM_HARDWARE_BOARD_BASE_CONTRACT_FIRMWARE_POLICY_BUILTIN = 1u,
    NXVM_HARDWARE_BOARD_BASE_CONTRACT_FIRMWARE_POLICY_BYOB = 2u
} nxvm_hardware_board_base_contract_firmware_policy;

typedef enum nxvm_hardware_board_base_contract_media_policy {
    NXVM_HARDWARE_BOARD_BASE_CONTRACT_MEDIA_POLICY_NONE = 1u,
    NXVM_HARDWARE_BOARD_BASE_CONTRACT_MEDIA_POLICY_SESSION = 2u
} nxvm_hardware_board_base_contract_media_policy;

typedef struct nxvm_hardware_board_base_contract_window {
    lib_u32 first;
    lib_u32 last;
    lib_u32 device;
} nxvm_hardware_board_base_contract_window;

typedef struct nxvm_hardware_board_base_contract_port_leaf {
    lib_u32 device;
    lib_u16 port;
    lib_u8 read;
    lib_u8 write;
} nxvm_hardware_board_base_contract_port_leaf;

typedef struct nxvm_hardware_board_base_contract_route {
    lib_u32 device;
    lib_u8 line;
} nxvm_hardware_board_base_contract_route;

typedef struct nxvm_hardware_board_base_contract_core_input {
    lib_u32 id;
    nxvm_hardware_board_base_config configuration;
    nxvm_hardware_board_base_controller_timing_rules controller_timing_rules;
} nxvm_hardware_board_base_contract_core_input;

/* A direct, frozen board result.  It contains effective values only: no
 * parent graph, per-field owner strings, or runtime provenance mirror. */
typedef struct nxvm_hardware_board_base_contract_values {
    nxvm_hardware_board_base_contract_core_input core;
    lib_u32 enabled_devices;
    nxvm_hardware_board_base_contract_port_leaf port_leaves[NXVM_HARDWARE_BOARD_BASE_CONTRACT_PORT_LEAF_CAPACITY];
    lib_size port_leaf_count;
    nxvm_hardware_board_base_contract_window memory_windows[NXVM_HARDWARE_BOARD_BASE_CONTRACT_MEMORY_WINDOW_CAPACITY];
    lib_size memory_window_count;
    nxvm_hardware_board_base_contract_route irq_routes[NXVM_HARDWARE_BOARD_BASE_CONTRACT_ROUTE_CAPACITY];
    lib_size irq_route_count;
    nxvm_hardware_board_base_contract_route drq_routes[NXVM_HARDWARE_BOARD_BASE_CONTRACT_ROUTE_CAPACITY];
    lib_size drq_route_count;
    lib_u32 firmware_policy;
    lib_u32 media_policy;
    lib_u32 allowed_session_options;
} nxvm_hardware_board_base_contract_values;

typedef struct nxvm_hardware_board_base_contract_catalog {
    const lib_u32 *ids;
    lib_size count;
} nxvm_hardware_board_base_contract_catalog;

lib_status nxvm_hardware_board_base_contract_validate(const nxvm_hardware_board_base_contract_values *values,
    const nxvm_hardware_board_base_contract_catalog *catalog, lib_u32 requested_options);

#endif
