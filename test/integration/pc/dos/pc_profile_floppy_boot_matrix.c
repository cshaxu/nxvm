#include "ibmpc-machine/runtime/machine_interface.h"
#include "test/ibmpc-machine/runtime/support/session_checks_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include <ctype.h>

#include <windows.h>
#undef exception_code

#include "test/ibmpc-machine/runtime/support/nxvm_presentation_capture_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/retirement_observation_interface.h"
#include "ibmpc-hardware/board-base/floppy_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"
#include "test/ibmpc-hardware/board-base/support/controller_fixture_interface.h"

#define IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TIMEOUT 180000u
#define IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_POLL 10u
#define IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_TEXT_CELLS (80u * 25u)
#define IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_ASSET_UNAVAILABLE 77
#define IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_KBC_TRANSACTIONS 32u
#define IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_FDC_TRANSACTIONS 64u
#define IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_POST_CODES 64u

typedef struct ibmpc_machine_test_backend_integration_dos_boot_trace_kbc_transaction {
    lib_u16 port;
    lib_u8 value;
    lib_u8 kind;
} ibmpc_machine_test_backend_integration_dos_boot_trace_kbc_transaction;

typedef struct ibmpc_machine_test_backend_integration_dos_boot_retirement_sample {
    lib_u64 tick;
    lib_u64 source;
    lib_u32 eip;
    lib_u32 eax;
    lib_u16 port;
    lib_u32 value;
} ibmpc_machine_test_backend_integration_dos_boot_retirement_sample;

typedef struct ibmpc_machine_test_backend_integration_dos_boot_trace_probe {
    lib_u64 cpu_retires;
    lib_u64 external_cycle_commits;
    lib_u64 port61_reads;
    lib_u64 port61_refresh_low_reads;
    lib_u64 port61_refresh_high_reads;
    lib_u32 retirement_sample_count;
    ibmpc_machine_test_backend_integration_dos_boot_retirement_sample retirement_samples[32];
    lib_u32 pit_writes;
    lib_u32 kbc_writes;
    lib_u32 last_pit_address;
    lib_u32 last_pit_value;
    lib_u32 last_kbc_address;
    lib_u32 last_kbc_value;
    lib_u32 kbc_transaction_count;
    ibmpc_machine_test_backend_integration_dos_boot_trace_kbc_transaction kbc_transactions[IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_KBC_TRANSACTIONS];
    lib_u32 fdc_transaction_count;
    ibmpc_machine_test_backend_integration_dos_boot_trace_kbc_transaction fdc_transactions[IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_FDC_TRANSACTIONS];
    lib_u32 kbc_data_read_values[256];
    lib_u32 interrupt_acknowledges;
    lib_u32 interrupt_vectors[256];
    lib_u32 post_interrupt_flag_writes;
    lib_u8 last_post_interrupt_flag;
    lib_u32 post_code_count;
    lib_u8 post_codes[IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_POST_CODES];
} ibmpc_machine_test_backend_integration_dos_boot_trace_probe;

static void ibmpc_machine_test_backend_integration_dos_boot_retirement_observe(void *opaque,
    const x86_core_base_machine_retirement_observation *observation)
{
    ibmpc_machine_test_backend_integration_dos_boot_trace_probe *probe = opaque;

    if (observation->instruction_entry_cpu.cs.selector != 0xf000u ||
        observation->instruction_entry_cpu.eip < 0xd120u ||
        observation->instruction_entry_cpu.eip >= 0xd140u) return;
    probe->retirement_samples[probe->retirement_sample_count++ % 32u] =
        (ibmpc_machine_test_backend_integration_dos_boot_retirement_sample) {observation->elapsed_ticks, observation->source_ticks,
            observation->instruction_entry_cpu.eip, observation->current_cpu.eax,
            observation->io_port, observation->io_value};
}

static void ibmpc_machine_test_backend_integration_dos_boot_trace_observe(void *opaque, const x86_core_base_machine_trace_event *event)
{
    ibmpc_machine_test_backend_integration_dos_boot_trace_probe *probe = (ibmpc_machine_test_backend_integration_dos_boot_trace_probe *)opaque;

    if (probe == LIB_NULL || event == LIB_NULL) return;
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_CPU_RETIRE) {
        ++probe->cpu_retires;
        return;
    }
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_CPU_EXTERNAL_CYCLE_COMMIT) {
        ++probe->external_cycle_commits;
        return;
    }
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT &&
        (event->address == 0x0060u || event->address == 0x0064u)) {
        probe->kbc_transactions[probe->kbc_transaction_count %
            IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_KBC_TRANSACTIONS] =
            (ibmpc_machine_test_backend_integration_dos_boot_trace_kbc_transaction) { (lib_u16)event->address,
                (lib_u8)event->value, (lib_u8)(event->detail >> 8u) };
        ++probe->kbc_transaction_count;
        if (event->address == 0x0060u &&
            (event->detail >> 8u) == X86_CORE_BASE_MACHINE_TRANSACTION_CPU_PORT_READ) {
            ++probe->kbc_data_read_values[(lib_u8)event->value];
        }
    }
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT &&
        (event->address == 0x03f5u || event->address == 0x03f7u)) {
        probe->fdc_transactions[probe->fdc_transaction_count %
            IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_FDC_TRANSACTIONS] =
            (ibmpc_machine_test_backend_integration_dos_boot_trace_kbc_transaction) { (lib_u16)event->address,
                (lib_u8)event->value, (lib_u8)(event->detail >> 8u) };
        ++probe->fdc_transaction_count;
    }
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT &&
        (event->detail >> 8u) == X86_CORE_BASE_MACHINE_TRANSACTION_CPU_INTERRUPT_ACKNOWLEDGE) {
        ++probe->interrupt_acknowledges;
        ++probe->interrupt_vectors[(lib_u8)event->value];
    }
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_MEMORY_WRITE && event->address == 0x0000046au) {
        ++probe->post_interrupt_flag_writes;
        probe->last_post_interrupt_flag = (lib_u8)event->value;
    }
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT &&
        (event->detail >> 8u) == X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_WRITE &&
        event->address == 0x0000046au) {
        ++probe->post_interrupt_flag_writes;
        probe->last_post_interrupt_flag = (lib_u8)event->value;
    }
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_PORT_READ && event->address == 0x0061u) {
        ++probe->port61_reads;
        if ((event->value & 0x10u) != 0u) ++probe->port61_refresh_high_reads;
        else ++probe->port61_refresh_low_reads;
        return;
    }
    if (event->type == X86_CORE_BASE_MACHINE_TRACE_PORT_WRITE && event->address == 0x0080u) {
        probe->post_codes[probe->post_code_count % IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_POST_CODES] =
            (lib_u8)event->value;
        ++probe->post_code_count;
    }
    if (event->type != X86_CORE_BASE_MACHINE_TRACE_PORT_WRITE) return;
    if (event->address >= 0x0040u && event->address <= 0x0043u) {
        ++probe->pit_writes;
        probe->last_pit_address = event->address;
        probe->last_pit_value = event->value;
    }
    if (event->address == 0x0060u || event->address == 0x0064u) {
        ++probe->kbc_writes;
        probe->last_kbc_address = event->address;
        probe->last_kbc_value = event->value;
    }
}

static lib_i32 ibmpc_machine_test_backend_integration_dos_boot_text_has(const ibmpc_machine_test_runtime_support_dos_text *frame, const char *text)
{
    lib_size cell;
    const lib_size length = text == LIB_NULL ? 0u : lib_text_length(text);

    if (frame == LIB_NULL || length == 0u || length > IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_TEXT_CELLS) return 0;
    for (cell = 0u; cell + length <= IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_TEXT_CELLS; ++cell) {
        if (frame->characters[cell] == (lib_u8)text[0] &&
            lib_memory_compare(&frame->characters[cell], text, length) == 0) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_machine_test_backend_integration_dos_boot_terminal(const ibmpc_machine_test_runtime_support_dos_text *frame,
    const char **out_name)
{
    lib_size cell;

    if (frame == LIB_NULL || out_name == LIB_NULL) return 0;
    for (cell = 0u; cell + 3u < IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_TEXT_CELLS; ++cell) {
        if (isalpha((lib_u8)frame->characters[cell]) && frame->characters[cell + 1u] == ':' &&
            frame->characters[cell + 2u] == '\\' && frame->characters[cell + 3u] == '>') {
            *out_name = "dos-prompt";
            return 1;
        }
    }
    if (ibmpc_machine_test_backend_integration_dos_boot_text_has(frame, "Enter new date")) { *out_name = "date-input"; return 1; }
    if (ibmpc_machine_test_backend_integration_dos_boot_text_has(frame, "ENTER=Continue")) { *out_name = "installer-ready"; return 1; }
    if (ibmpc_machine_test_backend_integration_dos_boot_text_has(frame, "Setup is determining your system configuration")) {
        *out_name = "installer-running";
        return 1;
    }
    return 0;
}

static lib_i32 ibmpc_machine_test_backend_integration_dos_boot_post_reports_keyboard_failure(
    const ibmpc_machine_test_runtime_support_dos_text *frame)
{
    return frame != LIB_NULL && (ibmpc_machine_test_backend_integration_dos_boot_text_has(frame, "301-Keyboard") || ibmpc_machine_test_backend_integration_dos_boot_text_has(frame, "303-Keyboard"));
}

static void ibmpc_machine_test_backend_integration_dos_boot_timeout_report(const ibmpc_machine_runtime_instance *session, const char *name,
    const ibmpc_machine_test_backend_integration_dos_boot_trace_probe *trace_probe)
{
    ibmpc_hardware_test_adapter_guest_display_frame frame;
    x86_core_base_cpu_state cpu;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_observation observation;
    x86_core_base_machine_time_observation time_observation;
    char line[81];
    lib_u8 equipment[2] = {0};
    lib_u8 interrupt_flag = 0u;
    lib_u8 option_signature[2] = {0};
    lib_u8 keyboard_vector[4] = {0};
    lib_u8 pc_bytes[8] = {0};
    lib_u8 boot_bytes[4] = {0};
    lib_u8 boot_signature[2] = {0};
    lib_size index;
    lib_size row;

    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    if (x86_core_base_machine_get_cpu_state(view.core, &cpu) == LIB_STATUS_OK) {
        const ibmpc_hardware_board_base_media_info floppy = ibmpc_machine_test_runtime_support_session_floppy_info(session);
        lib_c_printf("NXVM:INI-BOOT:%s:CPU:%04X:%08X:base=%08X:flags=%08X:halted=%u:FDD=%u:%ux%ux%u\n",
            name, cpu.cs, cpu.eip, cpu.cs_base, cpu.eflags, cpu.halted,
            floppy.present,
            floppy.geometry.cylinders, floppy.geometry.heads, floppy.geometry.sectors_per_track);
        if (x86_core_base_machine_capture_observation(view.core, &observation) ==
                LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:STATE:elapsed=%llu:lifecycle=%u\n", name,
                (unsigned long long)observation.elapsed_ticks, observation.lifecycle);
        }
        if (x86_core_base_machine_capture_time_observation(view.core,
                &time_observation) == LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:TIME:deadline=%llu:valid=%u:progress=%u\n",
                name, (unsigned long long)time_observation.next_deadline_tick,
                time_observation.next_deadline_valid,
                time_observation.progress_disposition);
        }
        if (x86_core_base_machine_memory_read(view.core, 0x00000410u,
                equipment, sizeof(equipment)) == LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:BDA:equipment=%02X%02X\n", name,
                equipment[1u], equipment[0u]);
        }
        if (x86_core_base_machine_memory_read(view.core, 0x0000046au,
                &interrupt_flag, 1u) == LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:POST-INTR-FLAG=%02X\n", name,
                interrupt_flag);
        }
        if (x86_core_base_machine_memory_read(view.core, 0x00000024u,
                keyboard_vector, sizeof(keyboard_vector)) == LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:INT09=%02X%02X:%02X%02X\n", name,
                keyboard_vector[1u], keyboard_vector[0u], keyboard_vector[3u],
                keyboard_vector[2u]);
        }
        if (x86_core_base_machine_memory_read(view.core, 0x000c0000u,
                option_signature, sizeof(option_signature)) == LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:C0000=%02X%02X\n", name,
                option_signature[0u], option_signature[1u]);
        }
        if (x86_core_base_machine_memory_read(view.core, 0x00007c00u,
                boot_bytes, sizeof(boot_bytes)) == LIB_STATUS_OK &&
            x86_core_base_machine_memory_read(view.core, 0x00007dfeu,
                boot_signature, sizeof(boot_signature)) == LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:BOOT=%02X/%02X/%02X/%02X:sig=%02X%02X\n",
                name, boot_bytes[0u], boot_bytes[1u], boot_bytes[2u], boot_bytes[3u],
                boot_signature[1u], boot_signature[0u]);
        }
        {
            lib_bool a20;
            if (ibmpc_hardware_board_base_observe_a20(view.board, &a20) == LIB_STATUS_OK)
                lib_c_printf("NXVM:INI-BOOT:%s:A20=%u\n", name, (unsigned int)a20);
        }
        {
            ibmpc_hardware_chips_fdc8272_observation fdc;
            if (ibmpc_hardware_test_board_base_support_fdc_capture(view.board, &fdc) == LIB_STATUS_OK)
                lib_c_printf("NXVM:INI-BOOT:%s:FDC:phase=%u:msr=%02X:cmd=%02X:st=%02X/%02X/%02X:remaining=%u:result=%u/%u:irq=%u:wire=%u:drq=%u\n",
                    name, (lib_u32)fdc.phase, (lib_u32)fdc.msr,
                    (lib_u32)fdc.command[0], (lib_u32)fdc.st0, (lib_u32)fdc.st1,
                    (lib_u32)fdc.st2, fdc.transfer_remaining,
                    (lib_u32)fdc.result_index, (lib_u32)fdc.result_length,
                    (lib_u32)fdc.irq,
                    (lib_u32)ibmpc_hardware_test_board_base_support_fdc_irq_source_is_asserted(view.board),
                    (lib_u32)fdc.drq);
        }
        if (trace_probe != LIB_NULL) {
            const lib_u32 retained_samples = trace_probe->retirement_sample_count < 32u ?
                trace_probe->retirement_sample_count : 32u;
            for (lib_u32 sample = trace_probe->retirement_sample_count - retained_samples;
                sample < trace_probe->retirement_sample_count; ++sample) {
                const ibmpc_machine_test_backend_integration_dos_boot_retirement_sample *value = &trace_probe->retirement_samples[sample % 32u];
                lib_c_printf("BOOT-DIAG:RETIRE:pc=%04X:tick=%llu:source=%llu:eax=%08X:port=%04X:value=%02X\n",
                    value->eip, value->tick, value->source, value->eax,
                    (lib_u32)value->port, value->value);
            }
#if X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED
            lib_c_printf("NXVM:INI-BOOT:%s:TRACE:retired=%llu:external=%llu:port61=%llu:low=%llu:high=%llu:ports-pit=%u:last=%04X/%02X:kbc=%u:last=%04X/%02X\n",
                name, (unsigned long long)trace_probe->cpu_retires,
                (unsigned long long)trace_probe->external_cycle_commits,
                (unsigned long long)trace_probe->port61_reads,
                (unsigned long long)trace_probe->port61_refresh_low_reads,
                (unsigned long long)trace_probe->port61_refresh_high_reads,
                trace_probe->pit_writes, trace_probe->last_pit_address,
                trace_probe->last_pit_value, trace_probe->kbc_writes,
                trace_probe->last_kbc_address, trace_probe->last_kbc_value);
            lib_c_printf("NXVM:INI-BOOT:%s:INTA=%u:IRQ1=%u:IRQ6=%u\n", name,
                trace_probe->interrupt_acknowledges, trace_probe->interrupt_vectors[0x09u],
                trace_probe->interrupt_vectors[0x0eu]);
            lib_c_printf("NXVM:INI-BOOT:%s:POST-INTR-WRITES=%u:last=%02X\n", name,
                trace_probe->post_interrupt_flag_writes,
                trace_probe->last_post_interrupt_flag);
            lib_c_printf("NXVM:INI-BOOT:%s:POST-CODES:", name);
            const lib_u32 retained_post = trace_probe->post_code_count <
                IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_POST_CODES ? trace_probe->post_code_count : IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_POST_CODES;
            const lib_u32 first_post = trace_probe->post_code_count - retained_post;
            for (index = 0u; index < retained_post; ++index) {
                lib_c_printf("%02X ", trace_probe->post_codes[(first_post + index) %
                    IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_POST_CODES]);
            }
            lib_c_printf("\n");
            lib_c_printf("NXVM:INI-BOOT:%s:KBC-CPU:", name);
            const lib_u32 retained = trace_probe->kbc_transaction_count <
                IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_KBC_TRANSACTIONS ? trace_probe->kbc_transaction_count :
                IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_KBC_TRANSACTIONS;
            const lib_u32 first = trace_probe->kbc_transaction_count - retained;
            for (index = 0u; index < retained; ++index) {
                const ibmpc_machine_test_backend_integration_dos_boot_trace_kbc_transaction *transaction =
                    &trace_probe->kbc_transactions[(first + index) %
                        IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_KBC_TRANSACTIONS];
                lib_c_printf("%04X/%02X/%u ", transaction->port,
                    transaction->value, transaction->kind);
            }
            lib_c_printf("\n");
            lib_c_printf("NXVM:INI-BOOT:%s:KBC-READS:00=%u:55=%u:65=%u:AA=%u:FA=%u:AB=%u:83=%u\n",
                name, trace_probe->kbc_data_read_values[0x00u],
                trace_probe->kbc_data_read_values[0x55u],
                trace_probe->kbc_data_read_values[0x65u],
                trace_probe->kbc_data_read_values[0xaau],
                trace_probe->kbc_data_read_values[0xfau],
                trace_probe->kbc_data_read_values[0xabu],
                trace_probe->kbc_data_read_values[0x83u]);
            lib_c_printf("NXVM:INI-BOOT:%s:FDC-CPU:", name);
            const lib_u32 retained_fdc = trace_probe->fdc_transaction_count <
                IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_FDC_TRANSACTIONS ? trace_probe->fdc_transaction_count :
                IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_FDC_TRANSACTIONS;
            const lib_u32 first_fdc = trace_probe->fdc_transaction_count -
                retained_fdc;
            for (index = 0u; index < retained_fdc; ++index) {
                const ibmpc_machine_test_backend_integration_dos_boot_trace_kbc_transaction *transaction =
                    &trace_probe->fdc_transactions[(first_fdc + index) %
                        IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TRACE_FDC_TRANSACTIONS];
                lib_c_printf("%04X/%02X/%u ", transaction->port,
                    transaction->value, transaction->kind);
            }
            lib_c_printf("\n");
#else
            lib_c_printf("NXVM:INI-BOOT:%s:TRACE:unavailable-release-build\n", name);
#endif
        }
        {
            const x86_core_base_cpu_debug_register registers[] = {
                X86_CORE_BASE_CPU_DEBUG_EAX, X86_CORE_BASE_CPU_DEBUG_EBX,
                X86_CORE_BASE_CPU_DEBUG_ECX, X86_CORE_BASE_CPU_DEBUG_EDX,
                X86_CORE_BASE_CPU_DEBUG_ESI, X86_CORE_BASE_CPU_DEBUG_EDI,
                X86_CORE_BASE_CPU_DEBUG_EBP
            };
            lib_u32 values[7];
            lib_size captured;

            for (captured = 0u; captured < sizeof(registers) / sizeof(registers[0]);
                    ++captured) {
                if (x86_core_base_machine_debug_read_register(view.core,
                        registers[captured], &values[captured]) != LIB_STATUS_OK) break;
            }
            if (captured == sizeof(registers) / sizeof(registers[0])) {
                lib_c_printf("NXVM:INI-BOOT:%s:REGS:EAX=%08X:EBX=%08X:ECX=%08X:EDX=%08X:ESI=%08X:EDI=%08X:EBP=%08X\n",
                    name, values[0], values[1], values[2], values[3],
                    values[4], values[5], values[6]);
            }
        }
        if (x86_core_base_machine_memory_read(view.core, cpu.cs_base + cpu.eip, pc_bytes,
                sizeof(pc_bytes)) == LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:PC-BYTES:%02X/%02X/%02X/%02X/%02X/%02X/%02X/%02X\n",
                name, pc_bytes[0u], pc_bytes[1u], pc_bytes[2u], pc_bytes[3u],
                pc_bytes[4u], pc_bytes[5u], pc_bytes[6u], pc_bytes[7u]);
        }
        if (x86_core_base_machine_get_cpu_diagnostic(view.core, &diagnostic) ==
                LIB_STATUS_OK && diagnostic.first_fault.valid) {
            lib_c_printf("BOOT-DIAG:%s:FIRST-FAULT:mask=%08X:code=%08X:pc=%04X:%08X\n",
                name, diagnostic.first_fault.exception_mask, diagnostic.first_fault.exception_code,
                diagnostic.first_fault.point.cs, diagnostic.first_fault.point.eip);
        }
        if (x86_core_base_machine_get_cpu_diagnostic(view.core, &diagnostic) ==
                LIB_STATUS_OK && diagnostic.recent_count != 0u) {
            const x86_core_base_cpu_execution_point *point =
                &diagnostic.recent[diagnostic.recent_count - 1u];
            lib_c_printf("NXVM:INI-BOOT:%s:RECENT:CS=%04X:EIP=%08X:bytes=%02X/%02X/%02X\n",
                name, point->cs, point->eip, point->bytes[0u], point->bytes[1u],
                point->bytes[2u]);
        }
    }
    {
        const lib_status status = ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame);
        ibmpc_hardware_chips_video_snapshot snapshot;
        const lib_status capture = ibmpc_hardware_board_base_capture_display_snapshot(
            view.board, &snapshot);
        lib_c_printf("NXVM:INI-BOOT:%s:DISPLAY:published-status=%u:kind=%u:core-status=%u:kind=%u\n",
            name, (lib_u32)status, status == LIB_STATUS_OK ? (lib_u32)frame.kind : 0u,
            (lib_u32)capture, capture == LIB_STATUS_OK ? (lib_u32)snapshot.kind : 0u);
        if (capture == LIB_STATUS_OK) {
            lib_c_printf("NXVM:INI-BOOT:%s:CORE-DISPLAY:text=%ux%u:cell=%u:pixels=%ux%u\n",
                name, (lib_u32)snapshot.columns, (lib_u32)snapshot.rows,
                (lib_u32)snapshot.text_cell_height, (lib_u32)snapshot.pixel_width,
                (lib_u32)snapshot.pixel_height);
        }
        {
            lib_u8 video_bda[6];
            if (x86_core_base_machine_memory_read(view.core, 0x449u,
                    video_bda, sizeof(video_bda)) == LIB_STATUS_OK) {
                lib_c_printf("NXVM:INI-BOOT:%s:VIDEO-BDA:mode=%02X:columns=%u:page-size=%u\n",
                    name, (lib_u32)video_bda[0],
                    (lib_u32)video_bda[1] | ((lib_u32)video_bda[2] << 8u),
                    (lib_u32)video_bda[3] | ((lib_u32)video_bda[4] << 8u));
            }
        }
        if (status != LIB_STATUS_OK || frame.kind != IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_TEXT)
            return;
    }
    for (row = 0u; row < 25u; ++row) {
        lib_i32 nonblank = 0;
        for (index = 0u; index < 80u; ++index) {
            lib_u8 character = (lib_u8)frame.characters[row * 80u + index];
            line[index] = character >= 0x20u && character < 0x7fu ? (char)character : ' ';
            nonblank |= line[index] != ' ';
        }
        line[80u] = '\0';
        if (nonblank) lib_c_printf("NXVM:INI-BOOT:%s:SCREEN:%u:%s\n", name,
            (unsigned int)row, line);
    }
}

static lib_i32 ibmpc_machine_test_backend_integration_dos_boot_timeout_parse(const char *text, lib_u32 *out_timeout)
{
    lib_u64 value = 0u;

    if (text == LIB_NULL || out_timeout == LIB_NULL || *text == '\0') return 0;
    while (*text != '\0') {
        if (*text < '0' || *text > '9' || value > 429496729u) return 0;
        value = value * 10u + (lib_u64)(*text - '0');
        if (value > 4294967295u) return 0;
        ++text;
    }
    *out_timeout = (lib_u32)value;
    return value != 0u;
}

static lib_i32 ibmpc_machine_test_backend_integration_dos_boot_cmos_seed_matches(const ibmpc_machine_runtime_instance *session)
{
    lib_u8 index;

    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    if (!view.construction->cmos_seed_present) return 1;
    for (index = 0x0eu; index < IBMPC_MACHINE_RUNTIME_CMOS_SEED_BYTES; ++index) {
        lib_u8 expected = view.construction->cmos_seed[index];
        lib_u32 actual;

        if (x86_core_base_machine_bus_write(view.core, 0x0070u, index) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_read(view.core, 0x0071u, &actual) != LIB_STATUS_OK)
            return 0;
        if (actual != expected) {
            lib_c_printf("NXVM:CMOS:index=%02X:expected=%02X:actual=%02X\n", index,
                expected, actual);
            return 0;
        }
    }
    return 1;
}

int main(int argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_instance *session;
    const char *terminal = LIB_NULL;
    lib_u32 timeout = IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_TIMEOUT;
    ULONGLONG started;
    ibmpc_machine_test_backend_integration_dos_boot_trace_probe trace_probe = {0};
    lib_i32 trace_enabled = 0;
    lib_i32 standard_speed = 0;
    lib_i32 keyboard_post_failure_seen = 0;
    lib_i32 result = 1;

    if ((argc < 3 || argc > 6) ||
        (argc >= 4 && !ibmpc_machine_test_backend_integration_dos_boot_timeout_parse(argv[3], &timeout)) ||
        (argc >= 5 && lib_text_compare(argv[4], "trace") != 0 &&
            lib_text_compare(argv[4], "standard") != 0) ||
        (argc == 6 && (lib_text_compare(argv[4], "trace") != 0 ||
            lib_text_compare(argv[5], "standard") != 0))) {
        return 1;
    }
    trace_enabled = argc >= 5 && !lib_text_compare(argv[4], "trace");
    standard_speed = (argc == 5 && !lib_text_compare(argv[4], "standard")) || argc == 6;
    if (ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2], &ini_session) ==
        LIB_STATUS_UNSUPPORTED) {
        lib_c_printf("NXVM:INI-BOOT:%s:UNAVAILABLE\n", argv[2]);
        return IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_ASSET_UNAVAILABLE;
    }
    if (ini_session.session == LIB_NULL) {
        lib_c_fprintf(lib_c_stderr, "NXVM:INI-BOOT:%s:SESSION-OPEN-FAILED\n", argv[2]);
        return 1;
    }
    session = ini_session.session;
    if (trace_enabled) {
        const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
        if (x86_core_base_machine_set_retirement_observation_provider(view.core,
                &(x86_core_base_machine_retirement_observation_provider) {ibmpc_machine_test_backend_integration_dos_boot_retirement_observe,
                    &trace_probe}) != LIB_STATUS_OK) goto done;
        if (x86_core_base_machine_set_trace_provider(view.core,
                &(x86_core_base_machine_trace_provider) {ibmpc_machine_test_backend_integration_dos_boot_trace_observe, &trace_probe}) !=
                LIB_STATUS_OK) {
            lib_c_fprintf(lib_c_stderr, "NXVM:INI-BOOT:%s:TRACE-SETUP-FAILED\n", argv[2]);
            goto done;
        }
    }
    if (!ibmpc_machine_test_backend_integration_dos_boot_cmos_seed_matches(session)) {
        lib_c_fprintf(lib_c_stderr, "NXVM:INI-BOOT:%s:CMOS-SEED-MISMATCH\n", argv[2]);
        goto done;
    }
    if (ibmpc_machine_runtime_set_speed(session, standard_speed ? IBMPC_MACHINE_RUNTIME_SPEED_STANDARD :
            IBMPC_MACHINE_RUNTIME_SPEED_TURBO) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK) goto done;
    started = GetTickCount64();
    while (GetTickCount64() - started < timeout) {
        ibmpc_machine_test_runtime_support_dos_text frame;
        if (ibmpc_machine_test_runtime_support_machine_capture_dos_text(session, &frame) == LIB_STATUS_OK) {
            if (ibmpc_machine_test_backend_integration_dos_boot_post_reports_keyboard_failure(&frame)) keyboard_post_failure_seen = 1;
            if (ibmpc_machine_test_backend_integration_dos_boot_terminal(&frame, &terminal)) break;
        }
        Sleep(IBMPC_MACHINE_TEST_BACKEND_INTEGRATION_DOS_BOOT_POLL);
    }
    if (terminal == LIB_NULL || keyboard_post_failure_seen) {
        if (ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 2000u) == LIB_STATUS_OK) {
            ibmpc_machine_test_backend_integration_dos_boot_timeout_report(session, argv[2], trace_enabled ? &trace_probe : LIB_NULL);
        }
    }
    if (terminal == LIB_NULL || keyboard_post_failure_seen) {
        if (keyboard_post_failure_seen) {
            lib_c_printf("NXVM:INI-BOOT:%s:KEYBOARD-POST-FAILURE\n", argv[2]);
        }
        if (terminal == LIB_NULL) {
            lib_c_printf("NXVM:INI-BOOT:%s:TERMINAL-TIMEOUT\n", argv[2]);
        }
        goto done;
    }
    lib_c_printf("NXVM:INI-BOOT:%s:%s\n", argv[2], terminal);
    result = 0;
done:
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return result;
}
