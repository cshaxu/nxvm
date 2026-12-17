#include "lib/types/types_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "app-mydeskpro386/machine_config_interface.h"

#include "x86-nxvm/board-base/at_contract_interface.h"

static const lib_u32 mydeskpro386_contract_ids[] = {1u};

/* D3PE identifies the battery-backed MC146818; the Model-40 standard
 * configuration has two 1.2 MiB drives, one 40 MiB fixed disk, 640 KiB of
 * conventional memory, and 1 MiB of extended memory. The relocated 384 KiB
 * of Compaq built-in memory is intentionally not reported through standard
 * CMOS size bytes.
 * Core owns each session's writable copy and derives its checksum. */
void mydeskpro386_core_config_initialize(x86_nxvm_board_config *out_config)
{
    if (out_config == LIB_NULL) return;
    *out_config = (x86_nxvm_board_config) {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_CPU_PROFILE_80386,
        .fpu_profile = X86_FPU_PROFILE_NONE,
        .cpu_80386_cr_mov_ignores_mod = LIB_TRUE,
        .a20_wrap_policy = X86_NXVM_BOARD_A20_WRAP_FIRST_TO_SECOND_MIB,
        .ticks_per_instruction = 1u,
        .instruction_timing = {1u, 0u, 0u, 0u, 0u, 0u},
        .transaction_contract = {
            .external_cycle_timing = {.page_bytes = 2048u, .page_miss_ticks = 2u,
                .page_hit_ticks = 0u,
                .overlap_policy = X86_CORE_MACHINE_EXTERNAL_CYCLE_OVERLAP_EXPLICIT_SEQUENTIAL,
                .first_eligible_address = 0x00000000u,
                .last_eligible_address = 0x0009ffffu},
            .external_access_wait_windows = {
                {X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_PORT, 0x03b4u, 0x03bau, 1u},
                {X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_PORT, 0x03c0u, 0x03cfu, 1u},
                {X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_PORT, 0x03d4u, 0x03dcu, 1u},
                {X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_PORT, 0x07c6u, 0x07c6u, 1u},
                {X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_PORT, 0x0bc6u, 0x0bc6u, 1u},
                {X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_PORT, 0x0fc6u, 0x0fc6u, 1u},
                {X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY, 0x000a0000u,
                    0x000affffu, 1u}},
            .dma_cycle_wait_quanta = 1u,
            .dma_cycle_bus_ready_gate_enabled = LIB_TRUE,
            .cpu_cycle_bus_ready_gate_enabled = LIB_TRUE,
            .cpu_prefetch_reservation_enabled = LIB_TRUE},
        .retirement_time_contract = X86_CORE_MACHINE_RETIREMENT_TIME_DETERMINISTIC,
        /* Compaq D3PE names a 16 MHz 80386 clock; 86Box selects the same
         * rate for this DeskPro 386.  The Core elapsed axis is not proven to
         * be a processor-cycle axis, so this only enables Other-L2 macro
         * pacing and never a physical-time claim. */
        .time_axis = {X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 16000000u},
        .pic_topology = X86_NXVM_BOARD_PIC_TOPOLOGY_CASCADED,
        .dma_controller_count = X86_NXVM_BOARD_DMA_CONTROLLER_COUNT,
        .l1_compatibility_policy = X86_CORE_MACHINE_L1_COMPATIBILITY_BOUNDED_PROGRESS,
        .kbc_serial_delivery_ticks = 1u,
        /* Compaq's nominal 2 us pulse on the existing 16 MHz L2 macro axis. */
        .kbc_output_pulse_ticks = 32u,
        /* D3PE pp. 4-5 and schematic sheets 5-6 supply the input clocks.
         * Ratios against the 16 MHz macro axis remain L2, not physical L3.
         * DCLK uses the nominal 4 MHz approximation; bus resynchronization
         * makes its real average lower. RTC consumes its 32768 Hz crystal.
         * KBC/video/provider ticks are service units, not oscillator edges. */
        .clock_plan = {
            .dma = {1u, 4u, 0u},
            .pit = {715909u, 9600000u, 0u},
            .auxiliary_pit = {1u, 4u, 0u},
            .rtc = {256u, 125000u, 0u},
            .vadp = {1u, 1u, 0u},
            .kbc = {1u, 1u, 0u},
            .provider = {1u, 1u, 0u}},
        .auxiliary_pit_present = LIB_TRUE,
        .auxiliary_pit_base_port = 0x0048u,
        .kbc_aux_absent = LIB_TRUE,
        .kbc_reset_output_port_configured = LIB_TRUE,
        .kbc_reset_output_port = 0x03u,
        /* 86Box's DeskPro P1 mask is 0xf4. Its Compaq handler resolves the
         * selected colour display to 0xb0 and sets bit 2 without an 80287,
         * so this frozen colour/no-FPU board reads 0xb4. */
        .kbc_input_port_configured = LIB_TRUE,
        .kbc_input_port = 0xb4u
    };
}

lib_status mydeskpro386_values_create(x86_nxvm_board_contract_values *out_values)
{
    x86_nxvm_board_contract_values values = {0};
    const x86_nxvm_board_contract_catalog catalog = { mydeskpro386_contract_ids,
        sizeof(mydeskpro386_contract_ids) /
            sizeof(mydeskpro386_contract_ids[0]) };

    x86_nxvm_board_contract_core_input core = {.id = mydeskpro386_contract_ids[0],
        .controller_timing_rules = {
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_L2_FALLBACK,
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES,
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK}};
    const lib_u32 enabled = ((1u << (X86_NXVM_BOARD_AT_DEVICE_BOARD + 1u)) - 1u) &
        ~((1u << X86_NXVM_BOARD_AT_DEVICE_VADP_ATTRIBUTE) | (1u << X86_NXVM_BOARD_AT_DEVICE_VADP_SEQUENCER) |
            (1u << X86_NXVM_BOARD_AT_DEVICE_VADP_GRAPHICS));

    mydeskpro386_core_config_initialize(&core.configuration);
    if (out_values == LIB_NULL || x86_nxvm_board_at_contract_materialize(&core, x86_nxvm_board_at_port_leaves,
        X86_NXVM_BOARD_AT_PORT_LEAF_COUNT, x86_nxvm_board_at_routes_without_aux, 4u, enabled,
        LIB_TRUE, &values) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    values.firmware_policy = X86_NXVM_BOARD_CONTRACT_FIRMWARE_POLICY_BYOB;
    values.media_policy = X86_NXVM_BOARD_CONTRACT_MEDIA_POLICY_SESSION;
    values.allowed_session_options = 0u;
    if (x86_nxvm_board_contract_validate(&values, &catalog, 0u) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_values = values;
    return LIB_STATUS_OK;
}
