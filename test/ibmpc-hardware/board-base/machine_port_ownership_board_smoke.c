#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/media_interface.h"

static lib_i32 ibmpc_hardware_test_board_base_port_probe_prepare_real_mode(x86_core_base_machine_context *machine)
{
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };

    return x86_core_base_machine_debug_patch_registers(machine, &entry) == LIB_STATUS_OK;
}

typedef struct ibmpc_hardware_test_board_base_port_probe_state {
    lib_u32 reads;
    lib_u32 writes;
    lib_u32 last_write;
    lib_status read_status;
    lib_status write_status;
} ibmpc_hardware_test_board_base_port_probe_state;

static lib_status ibmpc_hardware_test_board_base_port_probe_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    ibmpc_hardware_test_board_base_port_probe_state *state =
        (ibmpc_hardware_test_board_base_port_probe_state *)owner;

    if (state == LIB_NULL || out_value == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (state->read_status != LIB_STATUS_OK) return state->read_status;
    ++state->reads;
    *out_value = port == 0x00e0u ? 0xa5u : 0x5au;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_test_board_base_port_probe_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_test_board_base_port_probe_state *state =
        (ibmpc_hardware_test_board_base_port_probe_state *)owner;

    (void)access_bytes;
    if (state == LIB_NULL || (port != 0x00e0u && port != 0x03f2u)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (state->write_status != LIB_STATUS_OK) return state->write_status;
    ++state->writes;
    state->last_write = value;
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_port_probe_prepare(x86_core_base_machine_context **out_machine,
    ibmpc_hardware_test_board_base_port_probe_state *port_state)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const x86_core_base_machine_port_provider provider = {
        ibmpc_hardware_test_board_base_port_probe_read, ibmpc_hardware_test_board_base_port_probe_write
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = out_machine == LIB_NULL || port_state == LIB_NULL;

    failed |= !failed && ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_install_port_provider(machine, 0x00e0u,
        0x00e0u, &provider, port_state) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_install_port_provider(machine, 0x00e0u,
        0x00e0u, &provider, port_state) != LIB_STATUS_INVALID_STATE;
    failed |= !failed && x86_core_base_machine_install_port_provider(machine, 0x0020u,
        0x0020u, &provider, port_state) != LIB_STATUS_INVALID_STATE;
    failed |= !failed && x86_core_base_machine_install_port_provider(machine, 0x0040u,
        0x0043u, &provider, port_state) != LIB_STATUS_INVALID_STATE;
    failed |= !failed && x86_core_base_machine_install_port_provider(machine, 0x0060u,
        0x0064u, &provider, port_state) != LIB_STATUS_INVALID_STATE;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    if (failed) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    *out_machine = machine;
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_port_probe_fdc_read_is_independent(void)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const x86_core_base_machine_port_provider read_provider = {
        ibmpc_hardware_test_board_base_port_probe_read, LIB_NULL
    };
    const ibmpc_hardware_board_base_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL };
    ibmpc_hardware_board_base_media_registry *media = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding dma_request = {0};
    ibmpc_hardware_board_base_fdc_topology topology = {
        .media_registry = media,
        .drives = {{1u, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID,
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}},
        .config = {
            .dor_port = 0x03f2u, .status_port = 0x03f4u,
            .data_port = 0x03f5u, .direction_port = 0x03f7u,
            .control_port = 0x03f7u, .irq = 6u, .dma_channel = 2u
        }
    };
    ibmpc_hardware_test_board_base_port_probe_state state = {0u, 0u, 0u, LIB_STATUS_OK,
        LIB_STATUS_OK};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_u32 value = 0u;
    lib_i32 failed = ibmpc_hardware_board_base_media_registry_create(&media) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(board, &dma_wiring, &dma_request) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine, 0x03f2u, 0x03f2u,
            &read_provider, &state) != LIB_STATUS_OK;

    topology.media_registry = media;
    topology.dma_request = dma_request;
    failed |= !failed && ibmpc_hardware_board_base_configure_fdc(board, &topology) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x03f2u, &value) !=
            LIB_STATUS_OK || value != 0x5au || state.reads != 1u ||
        x86_core_base_machine_bus_write(machine, 0x03f2u, 0x1cu) != LIB_STATUS_OK ||
        state.writes != 0u ||
        x86_core_base_machine_bus_read(machine, 0x03f4u, &value) != LIB_STATUS_OK ||
        value != 0x80u);
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_media_registry_destroy(media);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_port_probe_fdc_write_conflict_is_retained(void)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const x86_core_base_machine_port_provider write_provider = {
        LIB_NULL, ibmpc_hardware_test_board_base_port_probe_write
    };
    const ibmpc_hardware_board_base_dma_wiring dma_wiring = { .fdc_channel = 2u,
        .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
        .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL };
    ibmpc_hardware_board_base_media_registry *media = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding dma_request = {0};
    ibmpc_hardware_board_base_fdc_topology topology = {
        .media_registry = media,
        .drives = {{1u, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID,
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}},
        .config = {
            .dor_port = 0x03f2u, .status_port = 0x03f4u,
            .data_port = 0x03f5u, .direction_port = 0x03f7u,
            .control_port = 0x03f7u, .irq = 6u, .dma_channel = 2u
        }
    };
    ibmpc_hardware_test_board_base_port_probe_state state = {0u, 0u, 0u, LIB_STATUS_OK,
        LIB_STATUS_OK};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = ibmpc_hardware_board_base_media_registry_create(&media) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(board, &dma_wiring, &dma_request) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine, 0x03f2u, 0x03f2u,
            &write_provider, &state) != LIB_STATUS_OK;

    topology.media_registry = media;
    topology.dma_request = dma_request;
    failed |= !failed && ibmpc_hardware_board_base_configure_fdc(board, &topology) !=
        LIB_STATUS_INVALID_STATE;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && (x86_core_base_machine_bus_write(machine, 0x03f2u, 0x4du) !=
            LIB_STATUS_OK || state.writes != 1u || state.last_write != 0x4du);
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_media_registry_destroy(media);
    return failed;
}

lib_i32 main(void)
{
    static const lib_u8 program[] = {
        0xb0u, 0x5au, 0xe6u, 0xe0u, 0xe4u, 0xe0u, 0xf4u
    };
    static const lib_u8 failing_program[] = {0xb0u, 0x6cu, 0xe6u, 0xe0u};
    ibmpc_hardware_test_board_base_port_probe_state port_state = {0u, 0u, 0u, LIB_STATUS_OK,
        LIB_STATUS_OK};
    x86_core_base_machine_run_budget budget = {16u, 0u};
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u32 value = 0u;
    lib_i32 failed = ibmpc_hardware_test_board_base_port_probe_prepare(&machine, &port_state);

    if (!failed) {
        failed |= x86_core_base_machine_bus_write(machine, 0x00e0u, 0x33u) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_bus_read(machine, 0x00e0u, &value) != LIB_STATUS_OK ||
            value != 0xa5u ||
            !ibmpc_hardware_test_board_base_port_probe_prepare_real_mode(machine) ||
            x86_core_base_machine_memory_write(machine, 0u, program, sizeof(program)) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            port_state.reads != 2u || port_state.writes != 2u ||
            port_state.last_write != 0x5au;
        port_state.read_status = LIB_STATUS_INTERNAL_ERROR;
        value = 0xdeadbeefu;
        failed |= x86_core_base_machine_bus_read(machine, 0x00e0u, &value) !=
                LIB_STATUS_INTERNAL_ERROR || value != 0xdeadbeefu;
        port_state.read_status = LIB_STATUS_OK;
        failed |= x86_core_base_machine_bus_read(machine, 0x00e0u, &value) !=
                LIB_STATUS_OK || value != 0xa5u;
        port_state.write_status = LIB_STATUS_INTERNAL_ERROR;
        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_port_probe_prepare_real_mode(machine) ||
            x86_core_base_machine_memory_write(machine, 0u, failing_program,
                sizeof(failing_program)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_INTERNAL_ERROR;
        if (!failed) {
            x86_core_base_cpu_diagnostic diagnostic;

            failed |= x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) !=
                    LIB_STATUS_OK || !diagnostic.first_fault.valid ||
                !(((diagnostic.first_fault.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_CE)) != 0u) || diagnostic.first_fault.exception_code !=
                    0x00e0u;
        }
    }
    x86_core_base_machine_destroy(machine);
    failed |= ibmpc_hardware_test_board_base_port_probe_fdc_read_is_independent();
    failed |= ibmpc_hardware_test_board_base_port_probe_fdc_write_conflict_is_retained();
    if (failed) {
        lib_c_fprintf(lib_c_stderr,
            "PORT-OWNERSHIP:FAIL reads=%u writes=%u\n",
            port_state.reads, port_state.writes);
        return 1;
    }
    lib_c_printf("%s\n", "PORT-OWNERSHIP:OK");
    return 0;
}
