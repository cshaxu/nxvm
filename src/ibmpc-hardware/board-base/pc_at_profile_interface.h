#ifndef IBMPC_HARDWARE_BOARD_BASE_PC_AT_PROFILE_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_PC_AT_PROFILE_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-at/wiring_interface.h"
#include "ibmpc-hardware/board-base/at_contract_interface.h"
#include "ibmpc-hardware/board-base/plan_topology_interface.h"
#include "ibmpc-hardware/board-base/vadp_interface.h"
#include "ibmpc-hardware/board-base/profile_contract_interface.h"

typedef struct ibmpc_hardware_board_base_pc_at_rom_mapping {
    lib_u32 linear_start;
    lib_u32 physical_start;
    lib_size bytes;
    lib_u16 reset_segment;
    lib_u16 reset_offset;
} ibmpc_hardware_board_base_pc_at_rom_mapping;

typedef enum ibmpc_hardware_board_base_pc_at_firmware_slot {
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_SLOT_GENERIC,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_SLOT_IBM_5170_REV3_ABSTRACT
} ibmpc_hardware_board_base_pc_at_firmware_slot;

typedef struct ibmpc_hardware_board_base_pc_at_cmos_defaults {
    lib_u8 equipment;
    lib_u16 base_memory_kib;
    lib_u8 floppy_type;
    lib_u8 fixed_disk_type;
    lib_u8 fixed_disk_type_extended_0;
    lib_u8 boot_floppy_drive;
    lib_u8 boot_hard_disk_drive;
} ibmpc_hardware_board_base_pc_at_cmos_defaults;

typedef enum ibmpc_hardware_board_base_pc_at_firmware_hook {
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_CMOS_POST,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_TIMER_IRQ0,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_TIMER_INT1A,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_KEYBOARD_IRQ1,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_KEYBOARD_INT16,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_DMA_POST,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_FDC_POST,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_FDC_IRQ6,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_FDC_INT13,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_FDC_INT40,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_HDC_INT13,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_PIT_POST,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_PIC_POST
} ibmpc_hardware_board_base_pc_at_firmware_hook;

typedef struct ibmpc_hardware_board_base_pc_at_firmware_service {
    ibmpc_hardware_board_base_pc_at_firmware_hook hook;
    lib_u8 vector;
} ibmpc_hardware_board_base_pc_at_firmware_service;

typedef struct ibmpc_hardware_board_base_pc_at_cpu_contract {
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
    lib_u32 ticks_per_instruction;
    x86_core_base_cpu_instruction_timing instruction_timing;
    x86_core_base_machine_transaction_contract transaction_contract;
    ibmpc_hardware_board_base_clock_plan clock_plan;
    x86_core_base_machine_time_axis time_axis;
    ibmpc_hardware_board_base_controller_timing_rules controller_timing_rules;
    ibmpc_hardware_board_base_pic_irq_timing pic_irq_timing;
    lib_u32 kbc_typematic_initial_ticks;
    lib_u32 kbc_typematic_repeat_ticks;
    lib_u32 kbc_command_response_ticks;
    lib_u8 kbc_command_response_status_polls;
} ibmpc_hardware_board_base_pc_at_cpu_contract;

typedef struct ibmpc_hardware_board_base_pc_at_descriptor {
    const char *identity;
    lib_u32 compatibility_revision;
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
    lib_u32 ticks_per_instruction;
    x86_core_base_cpu_instruction_timing instruction_timing;
    x86_core_base_machine_transaction_contract transaction_contract;
    ibmpc_hardware_board_base_clock_plan clock_plan;
    x86_core_base_machine_time_axis time_axis;
    ibmpc_hardware_board_base_controller_timing_rules controller_timing_rules;
    ibmpc_hardware_board_base_pic_irq_timing pic_irq_timing;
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
    ibmpc_hardware_chips_video_text_timing cga_text_timing;
    ibmpc_hardware_chips_video_ega_sequencer_config ega_sequencer;
    ibmpc_hardware_chips_video_ega_controller_config ega_controllers;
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
    ibmpc_hardware_board_at_planar_parity_refresh_status_source refresh_status_source;
    lib_u32 refresh_status_toggle_ticks;
    lib_u8 ega_present;
    const ibmpc_hardware_chips_video_cga_memory *cga_memory;
    lib_u8 monochrome_aperture_absent;
    ibmpc_hardware_board_base_pc_at_firmware_slot firmware_slot;
    lib_u8 diskette_drive_a_field_upgrade;
    ibmpc_hardware_board_base_pc_at_rom_mapping rom;
    ibmpc_hardware_board_base_pc_at_cmos_defaults cmos;
    const ibmpc_hardware_board_at_port_leaf *port_leaves;
    lib_size port_leaf_count;
    const ibmpc_hardware_board_at_route *routes;
    lib_size route_count;
    ibmpc_hardware_board_base_hdc_config hdc;
    const ibmpc_hardware_board_base_pc_at_firmware_service *firmware_services;
    lib_size firmware_service_count;
    /* Immutable mechanics and board inputs for the FDC's physical units.
     * Mounted media is deliberately supplied later by the session provider. */
    lib_u8 fdc_installed_mask;
    lib_u8 fdc_double_sided_mask;
    lib_u16 fdc_cylinder_count[IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
    lib_u8 fdc_track_zero_active_low_mask;
    lib_u16 fdc_diagnostic_port;
    lib_u8 fdc_diagnostic_read_value;
    lib_bool kbc_aux_absent;
    /* Model constraints stay with the immutable App definition. */
    lib_i32 (*validate)(const struct ibmpc_hardware_board_base_pc_at_descriptor *descriptor);
    lib_u32 kbc_output_pulse_ticks;
} ibmpc_hardware_board_base_pc_at_descriptor;

#define IBMPC_HARDWARE_BOARD_BASE_PC_AT_PLAN_PORT_LEAF_CAPACITY 96u
#define IBMPC_HARDWARE_BOARD_BASE_PC_AT_PLAN_ROUTE_CAPACITY 8u
#define IBMPC_HARDWARE_BOARD_BASE_PC_AT_PLAN_FIRMWARE_SERVICE_CAPACITY 16u

/* In-place immutable result: its descriptor points only at its own copied
 * arrays, so it can become the later session input without static aliases. */
typedef struct ibmpc_hardware_board_base_pc_at_plan_snapshot {
    ibmpc_hardware_board_base_contract_values values;
    ibmpc_hardware_board_base_pc_at_descriptor descriptor;
    ibmpc_hardware_board_base_plan_topology topology;
    ibmpc_hardware_board_at_port_leaf
        port_leaves[IBMPC_HARDWARE_BOARD_BASE_PC_AT_PLAN_PORT_LEAF_CAPACITY];
    ibmpc_hardware_board_at_route routes[IBMPC_HARDWARE_BOARD_BASE_PC_AT_PLAN_ROUTE_CAPACITY];
    ibmpc_hardware_board_base_pc_at_firmware_service
        firmware_services[IBMPC_HARDWARE_BOARD_BASE_PC_AT_PLAN_FIRMWARE_SERVICE_CAPACITY];
} ibmpc_hardware_board_base_pc_at_plan_snapshot;

lib_i32 ibmpc_hardware_board_base_pc_at_cpu_profile_is_valid(
    x86_core_base_cpu_profile profile);
lib_i32 ibmpc_hardware_board_base_pc_at_fpu_profile_is_valid(
    x86_core_base_fpu_profile profile);
lib_i32 ibmpc_hardware_board_base_pc_at_cpu_contract_select(
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor,
    x86_core_base_cpu_profile requested_cpu,
    x86_core_base_fpu_profile requested_fpu,
    ibmpc_hardware_board_base_pc_at_cpu_contract *out_contract);
lib_i32 ibmpc_hardware_board_base_pc_at_core_config_materialize(
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor,
    const ibmpc_hardware_board_base_pc_at_cpu_contract *contract,
    ibmpc_hardware_board_base_config *out_config,
    ibmpc_hardware_board_base_controller_timing_rules *out_timing_rules);
lib_status ibmpc_hardware_board_base_pc_at_topology_materialize(
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor,
    const ibmpc_hardware_board_base_controller_timing_rules *timing_rules,
    ibmpc_hardware_board_base_plan_topology *out_topology);
lib_status ibmpc_hardware_board_base_pc_at_values_create(
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor,
    x86_core_base_cpu_profile cpu_profile, x86_core_base_fpu_profile fpu_profile,
    ibmpc_hardware_board_base_contract_values *out_values);
lib_status ibmpc_hardware_board_base_pc_at_snapshot_copy(
    ibmpc_hardware_board_base_pc_at_plan_snapshot *out_profile,
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor, const char *identity,
    lib_u8 floppy_cmos_type);
lib_u32 ibmpc_hardware_board_base_pc_at_enabled_devices(
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor);
lib_i32 ibmpc_hardware_board_base_pc_at_descriptor_is_valid(
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor);
extern const ibmpc_hardware_board_base_pc_at_firmware_service ibmpc_hardware_board_base_pc_at_firmware_services[13u];

#endif
