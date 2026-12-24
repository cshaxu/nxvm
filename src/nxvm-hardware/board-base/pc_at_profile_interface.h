#ifndef NXVM_HARDWARE_BOARD_BASE_PC_AT_PROFILE_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_PC_AT_PROFILE_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/board-at/wiring_interface.h"
#include "nxvm-hardware/board-base/at_contract_interface.h"
#include "nxvm-hardware/board-base/plan_topology_interface.h"
#include "nxvm-hardware/board-base/vadp_interface.h"
#include "nxvm-hardware/board-base/profile_contract_interface.h"

typedef struct nxvm_hardware_board_base_pc_at_rom_mapping {
    lib_u32 linear_start;
    lib_u32 physical_start;
    lib_size bytes;
    lib_u16 reset_segment;
    lib_u16 reset_offset;
} nxvm_hardware_board_base_pc_at_rom_mapping;

typedef enum nxvm_hardware_board_base_pc_at_firmware_slot {
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_SLOT_GENERIC,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_SLOT_IBM_5170_REV3_ABSTRACT
} nxvm_hardware_board_base_pc_at_firmware_slot;

typedef struct nxvm_hardware_board_base_pc_at_cmos_defaults {
    lib_u8 equipment;
    lib_u16 base_memory_kib;
    lib_u8 floppy_type;
    lib_u8 fixed_disk_type;
    lib_u8 fixed_disk_type_extended_0;
    lib_u8 boot_floppy_drive;
    lib_u8 boot_hard_disk_drive;
} nxvm_hardware_board_base_pc_at_cmos_defaults;

typedef enum nxvm_hardware_board_base_pc_at_firmware_hook {
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_CMOS_POST,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_TIMER_IRQ0,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_TIMER_INT1A,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_KEYBOARD_IRQ1,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_KEYBOARD_INT16,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_DMA_POST,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_FDC_POST,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_FDC_IRQ6,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_FDC_INT13,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_FDC_INT40,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_HDC_INT13,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_PIT_POST,
    NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_PIC_POST
} nxvm_hardware_board_base_pc_at_firmware_hook;

typedef struct nxvm_hardware_board_base_pc_at_firmware_service {
    nxvm_hardware_board_base_pc_at_firmware_hook hook;
    lib_u8 vector;
} nxvm_hardware_board_base_pc_at_firmware_service;

typedef struct nxvm_hardware_board_base_pc_at_cpu_contract {
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
    lib_u32 ticks_per_instruction;
    x86_core_base_cpu_instruction_timing instruction_timing;
    x86_core_base_machine_transaction_contract transaction_contract;
    nxvm_hardware_board_base_clock_plan clock_plan;
    x86_core_base_machine_time_axis time_axis;
    nxvm_hardware_board_base_controller_timing_rules controller_timing_rules;
    nxvm_hardware_board_base_pic_irq_timing pic_irq_timing;
    lib_u32 kbc_typematic_initial_ticks;
    lib_u32 kbc_typematic_repeat_ticks;
    lib_u32 kbc_command_response_ticks;
    lib_u8 kbc_command_response_status_polls;
} nxvm_hardware_board_base_pc_at_cpu_contract;

typedef struct nxvm_hardware_board_base_pc_at_descriptor {
    const char *identity;
    lib_u32 compatibility_revision;
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
    lib_u32 ticks_per_instruction;
    x86_core_base_cpu_instruction_timing instruction_timing;
    x86_core_base_machine_transaction_contract transaction_contract;
    nxvm_hardware_board_base_clock_plan clock_plan;
    x86_core_base_machine_time_axis time_axis;
    nxvm_hardware_board_base_controller_timing_rules controller_timing_rules;
    nxvm_hardware_board_base_pic_irq_timing pic_irq_timing;
    lib_u32 kbc_typematic_initial_ticks;
    lib_u32 kbc_typematic_repeat_ticks;
    lib_u32 kbc_command_response_ticks;
    lib_u8 kbc_command_response_status_polls;
    lib_u8 kbc_reset_output_port_configured;
    lib_u8 kbc_reset_output_port;
    /* 8042 C0h is a frozen system-board jumper input, not keyboard state. */
    lib_u8 kbc_input_port_configured;
    lib_u8 kbc_input_port;
    lib_u32 rtc_ticks_per_second;
    nxvm_hardware_chips_video_text_timing cga_text_timing;
    nxvm_hardware_chips_video_ega_sequencer_config ega_sequencer;
    nxvm_hardware_chips_video_ega_controller_config ega_controllers;
    lib_size default_memory_bytes;
    lib_u8 unpopulated_extended_memory;
    /* 8237A boundary-transfer workspace, expressed as a real-mode segment. */
    lib_u16 fdc_bounce_segment;
    /* Frozen board READY input per unit select, independent of fitted drives. */
    lib_u8 fdc_ready_mask;
    lib_u8 hdc_present;
    lib_u8 planar_parity_present;
    /* Port 61h bit 4 is a frozen board input.  It is independent of PIT1's
     * refresh request wiring, which remains owned by Board. */
    nxvm_hardware_board_at_planar_parity_refresh_status_source refresh_status_source;
    lib_u32 refresh_status_toggle_ticks;
    lib_u8 ega_present;
    const nxvm_hardware_chips_video_cga_memory *cga_memory;
    lib_u8 monochrome_aperture_absent;
    nxvm_hardware_board_base_pc_at_firmware_slot firmware_slot;
    lib_u8 diskette_drive_a_field_upgrade;
    nxvm_hardware_board_base_pc_at_rom_mapping rom;
    nxvm_hardware_board_base_pc_at_cmos_defaults cmos;
    const nxvm_hardware_board_at_port_leaf *port_leaves;
    lib_size port_leaf_count;
    const nxvm_hardware_board_at_route *routes;
    lib_size route_count;
    nxvm_hardware_board_base_hdc_config hdc;
    const nxvm_hardware_board_base_pc_at_firmware_service *firmware_services;
    lib_size firmware_service_count;
    /* Immutable mechanics and board inputs for the FDC's physical units.
     * Mounted media is deliberately supplied later by the session provider. */
    lib_u8 fdc_installed_mask;
    lib_u8 fdc_double_sided_mask;
    lib_u16 fdc_cylinder_count[NXVM_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
    lib_u8 fdc_track_zero_active_low_mask;
    lib_u16 fdc_diagnostic_port;
    lib_u8 fdc_diagnostic_read_value;
    lib_bool kbc_aux_absent;
    /* Model constraints stay with the immutable App definition. */
    lib_i32 (*validate)(const struct nxvm_hardware_board_base_pc_at_descriptor *descriptor);
    lib_u32 kbc_output_pulse_ticks;
} nxvm_hardware_board_base_pc_at_descriptor;

#define NXVM_HARDWARE_BOARD_BASE_PC_AT_PLAN_PORT_LEAF_CAPACITY 96u
#define NXVM_HARDWARE_BOARD_BASE_PC_AT_PLAN_ROUTE_CAPACITY 8u
#define NXVM_HARDWARE_BOARD_BASE_PC_AT_PLAN_FIRMWARE_SERVICE_CAPACITY 16u

/* In-place immutable result: its descriptor points only at its own copied
 * arrays, so it can become the later session input without static aliases. */
typedef struct nxvm_hardware_board_base_pc_at_plan_snapshot {
    nxvm_hardware_board_base_contract_values values;
    nxvm_hardware_board_base_pc_at_descriptor descriptor;
    nxvm_hardware_board_base_plan_topology topology;
    nxvm_hardware_board_at_port_leaf
        port_leaves[NXVM_HARDWARE_BOARD_BASE_PC_AT_PLAN_PORT_LEAF_CAPACITY];
    nxvm_hardware_board_at_route routes[NXVM_HARDWARE_BOARD_BASE_PC_AT_PLAN_ROUTE_CAPACITY];
    nxvm_hardware_board_base_pc_at_firmware_service
        firmware_services[NXVM_HARDWARE_BOARD_BASE_PC_AT_PLAN_FIRMWARE_SERVICE_CAPACITY];
} nxvm_hardware_board_base_pc_at_plan_snapshot;

lib_i32 nxvm_hardware_board_base_pc_at_cpu_profile_is_valid(
    x86_core_base_cpu_profile profile);
lib_i32 nxvm_hardware_board_base_pc_at_fpu_profile_is_valid(
    x86_core_base_fpu_profile profile);
lib_i32 nxvm_hardware_board_base_pc_at_cpu_contract_select(
    const nxvm_hardware_board_base_pc_at_descriptor *descriptor,
    x86_core_base_cpu_profile requested_cpu,
    x86_core_base_fpu_profile requested_fpu,
    nxvm_hardware_board_base_pc_at_cpu_contract *out_contract);
lib_i32 nxvm_hardware_board_base_pc_at_core_config_materialize(
    const nxvm_hardware_board_base_pc_at_descriptor *descriptor,
    const nxvm_hardware_board_base_pc_at_cpu_contract *contract,
    nxvm_hardware_board_base_config *out_config,
    nxvm_hardware_board_base_controller_timing_rules *out_timing_rules);
lib_status nxvm_hardware_board_base_pc_at_topology_materialize(
    const nxvm_hardware_board_base_pc_at_descriptor *descriptor,
    const nxvm_hardware_board_base_controller_timing_rules *timing_rules,
    nxvm_hardware_board_base_plan_topology *out_topology);
lib_status nxvm_hardware_board_base_pc_at_values_create(
    const nxvm_hardware_board_base_pc_at_descriptor *descriptor,
    x86_core_base_cpu_profile cpu_profile, x86_core_base_fpu_profile fpu_profile,
    nxvm_hardware_board_base_contract_values *out_values);
lib_status nxvm_hardware_board_base_pc_at_snapshot_copy(
    nxvm_hardware_board_base_pc_at_plan_snapshot *out_profile,
    const nxvm_hardware_board_base_pc_at_descriptor *descriptor, const char *identity,
    lib_u8 floppy_cmos_type);
lib_u32 nxvm_hardware_board_base_pc_at_enabled_devices(
    const nxvm_hardware_board_base_pc_at_descriptor *descriptor);
lib_i32 nxvm_hardware_board_base_pc_at_descriptor_is_valid(
    const nxvm_hardware_board_base_pc_at_descriptor *descriptor);
extern const nxvm_hardware_board_base_pc_at_firmware_service nxvm_hardware_board_base_pc_at_firmware_services[13u];

#endif
