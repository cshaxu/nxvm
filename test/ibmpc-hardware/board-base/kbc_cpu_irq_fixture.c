#include "../board-at/controller_fixture_interface.h"
#include "kbc_controller_fixture.h"
#include "composition/bus_fixture_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"

typedef struct ibmpc_hardware_test_board_base_kbc_cpu_fixture {
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_state *board;
    lib_status reset_status;
} ibmpc_hardware_test_board_base_kbc_cpu_fixture;

static void ibmpc_hardware_test_board_base_kbc_cpu_reset(void *opaque)
{
    ibmpc_hardware_test_board_base_kbc_cpu_fixture *fixture = opaque;
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };

    if (fixture != LIB_NULL)
        fixture->reset_status = x86_core_base_machine_debug_patch_registers(
            fixture->machine, &entry);
}

/* Keep the POST-relevant path owner-local: a real CPU issues FFh, reads its
 * synchronous FAh, then receives the queued AAh through IRQ1 after STI's
 * architectural interrupt shadow. */
lib_i32 ibmpc_hardware_test_board_base_kbc_board_cpu_reset_irq1(void)
{
    static const lib_u8 code[] = {
        0xb0u, 0xffu, 0xe6u, 0x60u, 0xe4u, 0x60u, 0xfbu, 0x90u
    };
    static const lib_u8 handler = 0xf4u;
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .shared_pit_personality = IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253
    };
    ibmpc_hardware_test_board_base_kbc_cpu_fixture fixture = {0};
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_state cpu;
    lib_u16 offset = 0x0100u;
    lib_u16 segment = 0u;
    lib_i32 failed = ibmpc_hardware_board_base_create(&config, &fixture.machine,
        &fixture.board) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(fixture.machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(fixture.machine) != LIB_STATUS_OK;

    if (!failed) {
        ibmpc_hardware_test_board_base_kbc_cpu_reset(&fixture);
        failed |= fixture.reset_status != LIB_STATUS_OK;
    }

    if (!failed) {
        ibmpc_hardware_test_board_base_kbc_initialize_pic(fixture.machine);
        failed |= x86_core_base_machine_bus_write(fixture.machine, 0x0021u, 0xfdu) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(fixture.machine, 0u, code, sizeof(code)) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(fixture.machine, 0x0024u, &offset,
                sizeof(offset)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(fixture.machine, 0x0026u, &segment,
                sizeof(segment)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(fixture.machine, offset, &handler,
                sizeof(handler)) != LIB_STATUS_OK;
    }
    if (!failed) {
        failed |= x86_core_base_machine_run(fixture.machine, (x86_core_base_machine_run_budget){3u, 0u},
                &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_state(fixture.machine, &cpu) != LIB_STATUS_OK ||
            cpu.eip != 6u ||
            ibmpc_hardware_test_board_at_kbc_bat_ready(fixture.board->shared_kbc) ||
            (ibmpc_hardware_test_board_base_composition_machine_fixture_read_port(fixture.machine, 0x64u) & 0x01u) == 0u ||
            !ibmpc_hardware_board_base_pic_irq_source_is_asserted(fixture.board->keyboard_irq1_source);
    }
    if (!failed) {
        failed |= x86_core_base_machine_run(fixture.machine, (x86_core_base_machine_run_budget){2u, 0u},
                &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_state(fixture.machine, &cpu) != LIB_STATUS_OK ||
            cpu.eip != offset ||
            !ibmpc_hardware_test_board_base_pic_bit_is_set(ibmpc_hardware_test_board_base_pic_read(fixture.board->shared_pic_master, 0x0bu),
                IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(1u)) ||
            ibmpc_hardware_test_board_base_composition_machine_fixture_read_port(fixture.machine, 0x60u) != 0xaau ||
            (ibmpc_hardware_test_board_base_composition_machine_fixture_read_port(fixture.machine, 0x64u) & 0x01u) != 0u;
    }
    x86_core_base_machine_destroy(fixture.machine);
    return failed;
}
