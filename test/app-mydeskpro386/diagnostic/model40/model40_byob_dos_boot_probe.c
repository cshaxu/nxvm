#include "test/x86-nxvm/machine/support/guest_input.h"
#include "x86-nxvm/machine/machine_interface.h"
#include "test/app-mydeskpro386/diagnostic/model40/model40_profile.h"
#include "test/x86-nxvm/board-base/support/boot_fixture.h"
#include "lib/types/types_interface.h"
#include <ctype.h>
#include <stdio.h>

#include "x86-core-base/machine/debug_interface.h"
#include <windows.h>
#ifdef exception_code
#undef exception_code
#endif

#include "x86-nxvm/board-base/machine_board_interface.h"
#include "x86-nxvm/board-base/machine_board_state.h"
#include "x86-nxvm/board-base/vadp.h"
#include "x86-nxvm/chips/video/video.h"
#include "test/x86-nxvm/board-base/composition/composition_fixture.h"
#include "x86-core-base/machine/retirement_observation_interface.h"
#include "x86-core-base/machine/trace_interface.h"
#include "test/x86-nxvm/setup/session_ini.h"
#include "x86-nxvm/machine/control.h"
#include "x86-nxvm/machine/lifecycle.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-nxvm/machine/machine_private.h"
#include "x86-nxvm/machine/waiting.h"

#define VM_BYOB_BOOT_WALL_LIMIT_MILLISECONDS 300000u
#define VM_BYOB_BOOT_NO_PROGRESS_LIMIT_MILLISECONDS 15000u
#define VM_BYOB_BOOT_DISPLAY_CADENCE_MILLISECONDS 16u
#define VM_BYOB_FDC_PORT_HISTORY 256u
#define VM_BYOB_HDC_PORT_HISTORY 64u
#define VM_BYOB_MODEL40_VIDEO_PORT_HISTORY 64u
#define VM_BYOB_MODEL40_VIDEO_SPECIAL_HISTORY 32u
#define VM_BYOB_MODEL40_VIDEO_PIT_HISTORY 16u
#define VM_BYOB_NEAR_UD_HISTORY 16u
#define VM_BYOB_KBC_WRITE_HISTORY 16u
#define VM_BYOB_MODEL40_POST_LATCH_PATHS 5u
#define VM_BYOB_MODEL40_POST_STATUS_WRITERS 12u
#define VM_BYOB_MODEL40_POST_STATUS_HELPER_HISTORY 4u
#define VM_BYOB_MODEL40_MEMORY_BASE_HISTORY 32u
#define VM_BYOB_MODEL40_POST_STATUS_58_HISTORY 16u
#define VM_BYOB_MODEL40_POST_PRIVATE_STATUS_PHYSICAL 0x0001c058u
#define VM_BYOB_MODEL40_POST_PRIVATE_STATUS_HISTORY 16u
#define VM_BYOB_MODEL40_HIGH_B_PAGE_BYTES 16u
#define VM_BYOB_MODEL40_HIGH_B_WRITE_HISTORY 32u
#define VM_BYOB_MODEL40_INT10_VECTOR_HISTORY 16u
#define VM_BYOB_MODEL40_ES_HISTORY 32u

typedef struct vm_byob_fdc_port_event {
    lib_u32 linear_pc;
    lib_u16 port;
    lib_u8 value;
    lib_u8 write;
} vm_byob_fdc_port_event;

typedef struct vm_byob_boot_trace {
    x86_core_machine *machine;
    x86_nxvm_board_state *board;
    x86_core_machine_retirement_observation pending_retirement;
    lib_bool retirement_pending;
    lib_u64 cpu_retires;
    lib_u64 rom_retires;
    lib_u64 low_memory_retires;
    lib_u64 other_retires;
    lib_u64 reset_events;
    lib_u64 rom_memory_reads;
    lib_u64 fdc_port_accesses;
    vm_byob_fdc_port_event fdc_port_history[VM_BYOB_FDC_PORT_HISTORY];
    lib_u64 hdc_port_accesses;
    vm_byob_fdc_port_event hdc_port_history[VM_BYOB_HDC_PORT_HISTORY];
    lib_u64 model40_video_port_accesses;
    vm_byob_fdc_port_event
        model40_video_port_history[VM_BYOB_MODEL40_VIDEO_PORT_HISTORY];
    lib_u32 model40_video_port_phases[VM_BYOB_MODEL40_VIDEO_PORT_HISTORY];
    lib_u64 model40_video_special_accesses[5u];
    lib_u8 model40_video_special_last_values[5u];
    lib_u64 model40_video_error_writes;
    lib_u8 model40_video_error_last_value;
    lib_u32 model40_video_error_last_pc;
    lib_u8 model40_video_pit_read_pending;
    lib_u8 model40_video_pit_low;
    lib_u64 model40_video_pit_samples;
    lib_u16 model40_video_pit_history[VM_BYOB_MODEL40_VIDEO_PIT_HISTORY];
    vm_byob_fdc_port_event
        model40_video_special_history[VM_BYOB_MODEL40_VIDEO_SPECIAL_HISTORY];
    lib_u64 model40_video_special_history_count;
    lib_u8 cmos_index;
    lib_u64 cmos_reads[X86_NXVM_MACHINE_CMOS_SEED_BYTES];
    lib_u64 cmos_writes[X86_NXVM_MACHINE_CMOS_SEED_BYTES];
    lib_u8 cmos_last_values[X86_NXVM_MACHINE_CMOS_SEED_BYTES];
    lib_u32 cmos_last_write_pc[X86_NXVM_MACHINE_CMOS_SEED_BYTES];
    lib_u64 xt_ppi_port_accesses;
    lib_u64 pic_port_accesses;
    lib_u64 pit_port_accesses;
    lib_u64 cga_port_accesses;
    lib_u64 cga_memory_writes;
    lib_u64 pit_wait_first_retires;
    lib_u64 pit_wait_second_retires;
    lib_u64 irq0_retires;
    lib_u32 last_linear_pc;
    lib_u32 int15_linear;
    lib_u64 int15_calls;
    lib_u8 last_int15_ah;
    lib_u32 int15_ah_seen;
    lib_u64 sgdt_calls;
    lib_u64 sidt_calls;
    lib_u64 pushf_calls;
    lib_u16 last_pushf_high;
    lib_u8 int6_vector_write_bytes[4];
    lib_u8 int6_vector_write_mask;
    lib_u8 int6_pre_fault_snapshot_valid;
    lib_u16 int6_pre_fault_offset;
    lib_u16 int6_pre_fault_segment;
    x86_core_cpu_execution_point near_ud_history[VM_BYOB_NEAR_UD_HISTORY];
    lib_u32 near_ud_eflags[VM_BYOB_NEAR_UD_HISTORY];
    lib_u32 near_ud_eax[VM_BYOB_NEAR_UD_HISTORY];
    lib_u32 near_ud_ebx[VM_BYOB_NEAR_UD_HISTORY];
    lib_u64 near_ud_count;
    lib_u8 real_286_high_flags_observed;
    x86_core_cpu_execution_point real_286_high_flags_point;
    lib_u32 real_286_high_flags_value;
    lib_u8 boot_loader_jz_observed;
    x86_core_machine_retirement_control_outcome boot_loader_jz_outcome;
    lib_u32 boot_loader_previous_pc;
    x86_core_machine_retirement_control_outcome boot_loader_previous_outcome;
    lib_u8 boot_loader_error_observed;
    lib_u16 boot_loader_ds;
    lib_u16 boot_loader_es;
    lib_u16 boot_loader_si;
    lib_u16 boot_loader_di;
    lib_u16 boot_loader_cx;
    lib_u16 boot_loader_flags;
    lib_u8 boot_loader_left[11];
    lib_u8 boot_loader_right[11];
    lib_u8 boot_loader_read_return_observed;
    lib_u16 boot_loader_read_return_flags;
    lib_u8 boot_loader_int13_state[5];
    lib_u64 fdc_terminal_count;
    lib_u64 fdc_failed_terminal_count;
    x86_nxvm_board_fdc_terminal_observation last_fdc_terminal;
    lib_u64 ibm5170_gdt_writes;
    lib_u32 ibm5170_gdt_last_address;
    lib_u8 ibm5170_gdt_last_value;
    lib_u64 ibm5170_rep_stos_entries;
    lib_u16 ibm5170_rep_stos_es;
    lib_u32 ibm5170_rep_stos_es_base;
    lib_u16 ibm5170_rep_stos_di;
    lib_u16 ibm5170_rep_stos_cx;
    lib_u16 ibm5170_rep_stos_ax;
    lib_u8 model40_invalid_entry_observed;
    x86_core_cpu_execution_point model40_invalid_entry_source;
    lib_u16 model40_invalid_entry_ss;
    lib_u16 model40_invalid_entry_sp;
    lib_u8 model40_int10_vector_write_observed;
    lib_u64 model40_int10_vector_write_count;
    lib_u32 model40_int10_vector_write_pc;
    lib_u16 model40_int10_vector_write_cs;
    lib_u16 model40_int10_vector_offset;
    lib_u16 model40_int10_vector_segment;
    lib_u32 model40_int10_vector_history_pc[VM_BYOB_MODEL40_INT10_VECTOR_HISTORY];
    lib_u16 model40_int10_vector_history_cs[VM_BYOB_MODEL40_INT10_VECTOR_HISTORY];
    lib_u16 model40_int10_vector_history_offset[VM_BYOB_MODEL40_INT10_VECTOR_HISTORY];
    lib_u16 model40_int10_vector_history_segment[VM_BYOB_MODEL40_INT10_VECTOR_HISTORY];
    lib_u64 model40_int42_vector_write_count;
    lib_u32 model40_int42_vector_write_pc[VM_BYOB_MODEL40_INT10_VECTOR_HISTORY];
    lib_u16 model40_int42_vector_history_offset[VM_BYOB_MODEL40_INT10_VECTOR_HISTORY];
    lib_u16 model40_int42_vector_history_segment[VM_BYOB_MODEL40_INT10_VECTOR_HISTORY];
    lib_u64 model40_int10_entry_count;
    lib_u32 model40_int10_entry_predecessor;
    lib_u16 model40_int10_entry_ss;
    lib_u16 model40_int10_entry_sp;
    lib_u8 model40_int10_iret_frame_observed;
    lib_u64 model40_int10_iret_frame_count;
    lib_u32 model40_int10_iret_frame_pc;
    lib_u16 model40_int10_iret_ss;
    lib_u16 model40_int10_iret_sp;
    lib_u32 model40_int10_iret_esp;
    lib_u32 model40_int10_iret_ss_base;
    lib_u32 model40_int10_iret_ss_limit;
    lib_u8 model40_int10_iret_ss_big;
    lib_u8 model40_int10_iret_cs_default_32;
    lib_u16 model40_int10_iret_words[4u];
    lib_u8 model40_bios_iret_frame_observed;
    lib_u16 model40_bios_iret_ss;
    lib_u16 model40_bios_iret_sp;
    lib_u16 model40_bios_iret_words[4u];
    lib_u64 model40_video_rom_entries;
    lib_u32 model40_video_rom_first_pc;
    lib_u64 kbc_port_accesses;
    lib_u16 kbc_last_port;
    lib_u8 kbc_last_value;
    lib_u32 kbc_last_pc;
    vm_byob_fdc_port_event kbc_port_history[VM_BYOB_KBC_WRITE_HISTORY];
    lib_u64 kbc_write_count;
    vm_byob_fdc_port_event kbc_write_history[VM_BYOB_KBC_WRITE_HISTORY];
    lib_u8 kbc_first_self_test_status;
    lib_u16 kbc_self_test_after_input_ax;
    lib_u32 kbc_self_test_after_input_flags;
    lib_u16 kbc_self_test_after_compare_ax;
    lib_u32 kbc_self_test_after_compare_flags;
    lib_u8 kbc_self_test_input_values[4u];
    lib_u8 kbc_self_test_input_count;
    lib_u8 kbc_self_test_jne_outcomes[4u];
    lib_u8 kbc_self_test_jne_count;
    lib_u8 kbc_keyboard_reset_seen;
    lib_u8 kbc_keyboard_reset_read_count;
    vm_byob_fdc_port_event kbc_keyboard_reset_reads[4u];
    lib_u8 kbc_reset_xmit_status_count;
    lib_u8 kbc_reset_xmit_status_values[4u];
    lib_u64 kbc_data4d_writes;
    lib_u32 kbc_data4d_pc;
    lib_u8 kbc_data4d_bat_pending;
    lib_u8 kbc_data4d_irq_asserted;
    lib_u16 kbc_reset_loop_cx;
    lib_u16 kbc_reset_jcxz_cx;
    lib_u8 kbc_reset_loop_outcome;
    lib_u8 kbc_reset_jcxz_outcome;
    lib_u8 kbc_reset_xmit_output_seen;
    lib_u8 kbc_reset_xmit_output;
    lib_u8 kbc_reset_xmit_path_count;
    lib_u32 kbc_reset_xmit_path[8u];
    lib_u8 kbc_reset_xmit_transaction_count;
    x86_core_machine_trace_event kbc_reset_xmit_transactions[4u];
    lib_u64 a20_port_write_count;
    lib_u8 a20_port_last_value;
    lib_u32 a20_port_last_pc;
    lib_u64 model40_resume_entries;
    lib_u32 model40_resume_predecessor;
    lib_u16 model40_resume_ax;
    lib_u64 model40_reset_vector_target_entries;
    lib_u32 model40_reset_vector_target_predecessor;
    lib_u8 model40_shutdown_diagnostic_valid;
    x86_core_cpu_diagnostic model40_shutdown_diagnostic;
    lib_u8 model40_protected_transition_observed;
    lib_u8 model40_gdt[32];
    lib_u8 model40_gdtr_pointer[6];
    lib_u64 model40_post_setup_entries;
    lib_u32 model40_post_setup_predecessor;
    lib_u64 model40_video_clear_entries;
    lib_u64 model40_video_delay_entries;
    lib_u32 model40_video_delay_predecessor;
    lib_u64 model40_post_latch_writes;
    lib_u32 model40_post_latch_last_pc;
    lib_u8 model40_post_latch_last_value;
    lib_u64 model40_post_latch_path_entries[VM_BYOB_MODEL40_POST_LATCH_PATHS];
    lib_u32 model40_post_latch_path_predecessors[VM_BYOB_MODEL40_POST_LATCH_PATHS];
    lib_u64 model40_resume_prompt_entries;
    lib_u32 model40_resume_prompt_predecessor;
    lib_u64 model40_resume_wait_entries;
    lib_u32 model40_resume_wait_predecessor;
    lib_u64 model40_post_status_helper_entries;
    lib_u32 model40_post_status_helper_predecessor;
    lib_u32 model40_post_status_helper_predecessors[
        VM_BYOB_MODEL40_POST_STATUS_HELPER_HISTORY];
    lib_u64 model40_post_status_writer_entries[VM_BYOB_MODEL40_POST_STATUS_WRITERS];
    lib_u32 model40_post_status_writer_predecessors[VM_BYOB_MODEL40_POST_STATUS_WRITERS];
    lib_u8 model40_post_status_value;
    lib_u64 model40_memory_address_error_entries;
    lib_u32 model40_memory_address_error_predecessor;
    lib_u16 model40_memory_address_error_ds;
    lib_u32 model40_memory_address_error_ds_base;
    lib_u16 model40_memory_address_error_status;
    lib_u64 model40_memory_address_test_entries;
    lib_u32 model40_memory_address_test_eflags;
    lib_u16 model40_memory_address_test_status;
    lib_u64 model40_memory_compare_failures;
    lib_u64 model40_memory_compare_branch_taken;
    lib_u64 model40_memory_scas_entries;
    lib_u16 model40_memory_scas_ax;
    lib_u16 model40_memory_scas_di;
    lib_u16 model40_memory_scas_es;
    lib_u32 model40_memory_scas_es_base;
    lib_u32 model40_memory_scas_eflags;
    lib_u64 model40_memory_mismatch_entries;
    lib_u16 model40_memory_mismatch_ax;
    lib_u16 model40_memory_mismatch_di;
    lib_u16 model40_memory_mismatch_es;
    lib_u32 model40_memory_mismatch_es_base;
    lib_u16 model40_memory_mismatch_value;
    lib_u64 model40_memory_test_return_entries;
    lib_u16 model40_memory_test_return_ax;
    lib_u64 model40_memory_test_entries;
    lib_u16 model40_memory_test_dx;
    lib_u16 model40_memory_test_ax_entry;
    lib_u8 model40_memory_status_test_active;
    lib_u16 model40_memory_status_test_ax_entry;
    lib_u64 model40_memory_status_test_mismatches;
    lib_u16 model40_memory_status_test_expected;
    lib_u16 model40_memory_status_test_actual;
    lib_u16 model40_memory_status_test_offset;
    lib_u16 model40_memory_status_test_es;
    lib_u32 model40_memory_status_test_es_base;
    lib_u32 model40_memory_status_test_gdtr_base;
    lib_u16 model40_memory_status_test_gdtr_limit;
    lib_u8 model40_memory_status_test_descriptor[8u];
    lib_u32 model40_memory_status_test_cr0;
    lib_u8 model40_memory_status_test_video_memory_disabled;
    lib_u8 model40_memory_status_test_graphics_6;
    lib_u8 model40_memory_status_test_sequencer_0;
    lib_u8 model40_memory_status_test_high_b_page[
        VM_BYOB_MODEL40_HIGH_B_PAGE_BYTES];
    lib_u64 model40_memory_high_b_page_writes;
    lib_u32 model40_memory_high_b_page_first_pc;
    lib_u32 model40_memory_high_b_page_last_pc;
    lib_u8 model40_memory_pattern_producer_active;
    lib_u64 model40_memory_pattern_producer_entries;
    lib_u64 model40_memory_pattern_producer_high_b_writes;
    lib_u32 model40_memory_high_b_write_pcs[
        VM_BYOB_MODEL40_HIGH_B_WRITE_HISTORY];
    lib_u8 model40_memory_high_b_write_producer[
        VM_BYOB_MODEL40_HIGH_B_WRITE_HISTORY];
    lib_u8 model40_memory_high_b_write_pages[
        VM_BYOB_MODEL40_HIGH_B_WRITE_HISTORY][VM_BYOB_MODEL40_HIGH_B_PAGE_BYTES];
    lib_u64 model40_post_status_58_writes;
    lib_u32 model40_post_status_58_last_pc;
    lib_u16 model40_post_status_58_last_value;
    lib_u64 model40_post_status_58_observer_writes;
    lib_u32 model40_post_status_58_observer_last_pc;
    lib_u8 model40_post_status_58_observer_last_value;
    lib_u32 model40_post_status_58_observer_pcs[
        VM_BYOB_MODEL40_POST_STATUS_58_HISTORY];
    lib_u8 model40_post_status_58_observer_values[
        VM_BYOB_MODEL40_POST_STATUS_58_HISTORY];
    lib_u64 model40_post_private_status_writes;
    lib_u32 model40_post_private_status_last_pc;
    lib_u16 model40_post_private_status_last_value;
    lib_u32 model40_post_private_status_pcs[
        VM_BYOB_MODEL40_POST_PRIVATE_STATUS_HISTORY];
    lib_u16 model40_post_private_status_values[
        VM_BYOB_MODEL40_POST_PRIVATE_STATUS_HISTORY];
    lib_u64 model40_port61_reads;
    lib_u64 model40_port61_refresh_low_reads;
    lib_u64 model40_port61_refresh_low_wait_reads;
    lib_u32 model40_port61_last_pc;
    lib_u8 model40_port61_last_value;
    lib_u64 ibm5170_refresh_diagnostic_reads;
    lib_u64 ibm5170_refresh_diagnostic_low_reads;
    lib_u64 ibm5170_refresh_diagnostic_in_ticks;
    lib_u64 ibm5170_refresh_diagnostic_test_ticks;
    lib_u64 ibm5170_refresh_diagnostic_loop_ticks;
    lib_u64 ibm5170_refresh_diagnostic_loop_taken;
    lib_u64 ibm5170_refresh_diagnostic_loop_not_taken;
    lib_u64 ibm5170_refresh_diagnostic_error_branch_taken;
    lib_u16 ibm5170_refresh_diagnostic_count;
    lib_i32 ibm5170_refresh_diagnostic_count_valid;
    lib_u64 model40_memory_compare_error_branches;
    lib_u64 model40_memory_parity_error_branches;
    lib_u64 model40_memory_parity_test_reads;
    lib_u8 model40_memory_parity_test_last_value;
    lib_u64 model40_memory_error_exit_entries;
    lib_u32 model40_memory_error_exit_predecessor;
    lib_u16 model40_memory_error_es;
    lib_u16 model40_memory_error_di;
    lib_u16 model40_memory_error_ax;
    lib_u32 model40_memory_compare_eax;
    lib_u32 model40_memory_compare_edi;
    lib_u32 model40_memory_compare_es_base;
    lib_u16 model40_memory_compare_es_selector;
    lib_u64 model40_memory_address_failures;
    lib_u16 model40_memory_address_failure_ds;
    lib_u16 model40_memory_address_failure_si;
    lib_u32 model40_memory_address_failure_eax;
    lib_u32 model40_memory_address_failure_ebx;
    lib_u32 model40_memory_address_failure_ebp;
    lib_u32 model40_memory_address_failure_eflags;
    lib_u32 model40_memory_compare_cr0;
    lib_u32 model40_memory_compare_gdtr_base;
    lib_u32 model40_memory_compare_gdtr_limit;
    lib_u8 model40_memory_compare_descriptor[8];
    lib_u16 model40_memory_compare_value;
    lib_u64 model40_memory_pattern_entries;
    lib_u64 model40_ram_post_entries;
    lib_u64 model40_ram_post_returns;
    lib_u64 model40_ram_post_failures;
    lib_u32 model40_memory_pattern_es_base;
    lib_u16 model40_memory_pattern_es_selector;
    lib_u32 model40_memory_pattern_after_es_base;
    lib_u16 model40_memory_pattern_after_value;
    lib_u32 model40_memory_pattern_after_eax;
    lib_u32 model40_memory_pattern_after_edi;
    lib_u32 model40_memory_pattern_bases[VM_BYOB_MODEL40_MEMORY_BASE_HISTORY];
    lib_u32 model40_memory_compare_bases[VM_BYOB_MODEL40_MEMORY_BASE_HISTORY];
    lib_u64 model40_memory_1e_writes;
    lib_u32 model40_memory_1e_last_pc;
    lib_u8 model40_memory_1e_last_value;
    lib_u64 model40_memory_high_writes;
    lib_u32 model40_memory_high_first_address;
    lib_u32 model40_memory_high_last_address;
    lib_u32 model40_memory_high_last_pc;
    lib_u8 model40_memory_high_first_value;
    lib_u8 model40_memory_high_last_value;
    lib_u64 model40_memory_b_window_writes;
    lib_u32 model40_memory_b_window_first_pc;
    lib_u32 model40_memory_b_window_last_pc;
    lib_u64 model40_memory_b_window_writes_at_mismatch;
    lib_u32 model40_memory_b_window_last_pc_at_mismatch;
    lib_u64 model40_memory_b_first_word_writes;
    lib_u32 model40_memory_b_first_word_last_pc;
    lib_u16 model40_memory_b_first_word_last_value;
    lib_u8 model40_memory_b_first_word_graphics_6;
    lib_u8 model40_memory_b_first_word_sequencer_0;
    lib_u8 model40_memory_b_first_word_video_memory_disabled;
    lib_u64 model40_retirements;
    lib_u16 model40_last_es_selector;
    lib_u32 model40_last_es_base;
    lib_u64 model40_es_change_count;
    lib_u32 model40_es_change_pcs[VM_BYOB_MODEL40_ES_HISTORY];
    lib_u16 model40_es_change_selectors[VM_BYOB_MODEL40_ES_HISTORY];
    lib_u32 model40_es_change_bases[VM_BYOB_MODEL40_ES_HISTORY];
    lib_u32 model40_es_change_cr0[VM_BYOB_MODEL40_ES_HISTORY];
    lib_u64 model40_memory_b_first_word_retirements;
    lib_u64 model40_memory_fb_first_word_retirements;
    lib_u64 model40_memory_fb_page_writes;
    lib_u32 model40_memory_fb_page_first_pc;
    lib_u32 model40_memory_fb_page_last_pc;
    lib_u64 model40_memory_fb_first_word_writes;
    lib_u32 model40_memory_fb_first_word_last_pc;
    lib_u16 model40_memory_fb_first_word_last_value;
    lib_u64 model40_memory_pattern_write_count;
    lib_u32 model40_memory_pattern_write_first_address;
    lib_u32 model40_memory_pattern_write_last_address;
} vm_byob_boot_trace;

static lib_i32 vm_byob_text_memory_has(x86_core_machine *machine, const char *text);

static void vm_byob_fdc_port_record(vm_byob_boot_trace *trace,
    const x86_core_machine_trace_event *event)
{
    vm_byob_fdc_port_event *record;
    lib_size index;

    if (trace == LIB_NULL || event == LIB_NULL) return;
    index = (lib_size)(trace->fdc_port_accesses % VM_BYOB_FDC_PORT_HISTORY);
    record = &trace->fdc_port_history[index];
    record->linear_pc = event->linear_pc;
    record->port = (lib_u16)event->address;
    record->value = (lib_u8)event->value;
    record->write = event->type == X86_CORE_MACHINE_TRACE_PORT_WRITE;
}

static void vm_byob_hdc_port_record(vm_byob_boot_trace *trace,
    const x86_core_machine_trace_event *event)
{
    vm_byob_fdc_port_event *record;
    lib_size index;

    if (trace == LIB_NULL || event == LIB_NULL) return;
    index = (lib_size)(trace->hdc_port_accesses % VM_BYOB_HDC_PORT_HISTORY);
    record = &trace->hdc_port_history[index];
    record->linear_pc = event->linear_pc;
    record->port = (lib_u16)event->address;
    record->value = (lib_u8)event->value;
    record->write = event->type == X86_CORE_MACHINE_TRACE_PORT_WRITE;
}

static void vm_byob_fdc_terminal_observe(void *context,
    const x86_nxvm_board_fdc_terminal_observation *observation)
{
    vm_byob_boot_trace *trace = context;

    if (trace == LIB_NULL || observation == LIB_NULL) return;
    ++trace->fdc_terminal_count;
    if (!observation->successful) ++trace->fdc_failed_terminal_count;
    trace->last_fdc_terminal = *observation;
}

static void vm_byob_fdc_retirement_record(vm_byob_boot_trace *trace,
    const x86_core_machine_retirement_observation *observation)
{
    vm_byob_fdc_port_event *record;
    lib_size index;

    if (trace == LIB_NULL || observation == LIB_NULL ||
        observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_NONE ||
        observation->io_port < 0x03f0u || observation->io_port > 0x03f7u ||
        observation->io_port == 0x03f4u) return;
    index = (lib_size)(trace->fdc_port_accesses % VM_BYOB_FDC_PORT_HISTORY);
    record = &trace->fdc_port_history[index];
    record->linear_pc = observation->point.linear_pc;
    record->port = observation->io_port;
    record->value = (lib_u8)observation->io_value;
    record->write = observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_WRITE;
    ++trace->fdc_port_accesses;
}

static void vm_byob_model40_video_retirement_record(vm_byob_boot_trace *trace,
    const x86_core_machine_retirement_observation *observation)
{
    vm_byob_fdc_port_event *record;
    lib_size index;

    if (trace == LIB_NULL || observation == LIB_NULL ||
        observation->point.linear_pc < 0x000c0000u ||
        observation->point.linear_pc >= 0x000c4000u ||
        observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_NONE) return;
    if (observation->io_port == 0x0084u &&
        observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_WRITE) {
        ++trace->model40_video_error_writes;
        trace->model40_video_error_last_value = (lib_u8)observation->io_value;
        trace->model40_video_error_last_pc = observation->point.linear_pc;
    }
    if (observation->io_port < 0x03b0u || observation->io_port > 0x0fc6u) return;
    index = (lib_size)(trace->model40_video_port_accesses %
        VM_BYOB_MODEL40_VIDEO_PORT_HISTORY);
    record = &trace->model40_video_port_history[index];
    record->linear_pc = observation->point.linear_pc;
    record->port = observation->io_port;
    record->value = (lib_u8)observation->io_value;
    record->write = observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_WRITE;
    trace->model40_video_port_phases[index] = trace->board != LIB_NULL &&
        trace->board->shared_vadp != LIB_NULL && trace->board->shared_vadp->chip != LIB_NULL ?
        (lib_u32)trace->board->shared_vadp->chip->data.raster_phase : 0u;
    ++trace->model40_video_port_accesses;
    {
        const lib_u16 ports[5u] = { 0x03c2u, 0x03c6u, 0x07c6u,
            0x0bc6u, 0x0fc6u };
        lib_size special;

        for (special = 0u; special < 5u; ++special) {
            if (observation->io_port == ports[special]) {
                const lib_size special_index = (lib_size)(
                    trace->model40_video_special_history_count %
                    VM_BYOB_MODEL40_VIDEO_SPECIAL_HISTORY);

                ++trace->model40_video_special_accesses[special];
                trace->model40_video_special_last_values[special] =
                    (lib_u8)observation->io_value;
                trace->model40_video_special_history[special_index] = *record;
                ++trace->model40_video_special_history_count;
                break;
            }
        }
    }
}

static void vm_byob_cmos_retirement_record(vm_byob_boot_trace *trace,
    const x86_core_machine_retirement_observation *observation)
{
    lib_u8 index;

    if (trace == LIB_NULL || observation == LIB_NULL ||
        observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_NONE) return;
    if (observation->io_port == 0x0070u &&
        observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_WRITE) {
        trace->cmos_index = (lib_u8)observation->io_value & 0x7fu;
        return;
    }
    if (observation->io_port != 0x0071u) return;
    index = trace->cmos_index;
    if (index >= X86_NXVM_MACHINE_CMOS_SEED_BYTES) return;
    trace->cmos_last_values[index] = (lib_u8)observation->io_value;
    if (observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_READ)
        ++trace->cmos_reads[index];
    else {
        ++trace->cmos_writes[index];
        trace->cmos_last_write_pc[index] = observation->point.linear_pc;
    }
}

static void vm_byob_retirement_sample(void *context,
    const x86_core_machine_retirement_observation *observation)
{
    vm_byob_boot_trace *trace = context;

    if (trace == LIB_NULL || observation == LIB_NULL) return;
    if (observation->sequence == 1u) {
        printf("BOOT-PROBE=first-retirement-pc=%08X-bytes=",
            (unsigned)observation->point.linear_pc);
        for (lib_size byte = 0u; byte < observation->point.byte_count; ++byte)
            printf("%02X", (unsigned)observation->point.bytes[byte]);
        printf("\n");
    }
    if (observation->point.linear_pc == 0xf0368u) {
        if (trace->kbc_self_test_input_count < sizeof(trace->kbc_self_test_input_values)) {
            trace->kbc_self_test_input_values[trace->kbc_self_test_input_count++] =
                (lib_u8)observation->io_value;
        }
        trace->kbc_self_test_after_input_ax =
            (lib_u16)observation->current_cpu.eax;
        trace->kbc_self_test_after_input_flags = observation->current_cpu.eflags;
    } else if (observation->point.linear_pc == 0xf036au) {
        trace->kbc_self_test_after_compare_ax =
            (lib_u16)observation->current_cpu.eax;
        trace->kbc_self_test_after_compare_flags = observation->current_cpu.eflags;
    } else if (observation->point.linear_pc == 0xf0370u &&
        trace->kbc_self_test_jne_count < sizeof(trace->kbc_self_test_jne_outcomes)) {
            trace->kbc_self_test_jne_outcomes[trace->kbc_self_test_jne_count++] =
                (lib_u8)observation->control_outcome;
    }
    if (trace->machine != LIB_NULL && observation->point.linear_pc == 0xf1fefu) {
        trace->kbc_reset_loop_cx = (lib_u16)observation->current_cpu.ecx;
        trace->kbc_reset_loop_outcome = (lib_u8)observation->control_outcome;
    } else if (trace->machine != LIB_NULL && observation->point.linear_pc == 0xf1ff1u) {
        trace->kbc_reset_jcxz_cx = (lib_u16)observation->current_cpu.ecx;
        trace->kbc_reset_jcxz_outcome = (lib_u8)observation->control_outcome;
    }
    if (observation->point.linear_pc >= 0xf1ff0u && observation->point.linear_pc < 0xf2028u &&
        trace->kbc_reset_xmit_path_count < sizeof(trace->kbc_reset_xmit_path) /
            sizeof(trace->kbc_reset_xmit_path[0u])) {
        trace->kbc_reset_xmit_path[trace->kbc_reset_xmit_path_count++] =
            observation->point.linear_pc;
    }
    if (trace->machine != LIB_NULL) {
        const x86_core_cpu_debug_segment_snapshot *es = &observation->current_cpu.es;

        ++trace->model40_retirements;
        if (observation->point.linear_pc == 0x000f08f8u) {
            ++trace->ibm5170_rep_stos_entries;
            trace->ibm5170_rep_stos_es = es->selector;
            trace->ibm5170_rep_stos_es_base = es->base;
            trace->ibm5170_rep_stos_di = (lib_u16)
                observation->current_cpu.edi;
            trace->ibm5170_rep_stos_cx = (lib_u16)
                observation->current_cpu.ecx;
            trace->ibm5170_rep_stos_ax = (lib_u16)
                observation->current_cpu.eax;
        }
        if (es->selector != trace->model40_last_es_selector ||
            es->base != trace->model40_last_es_base) {
            const lib_size index = (lib_size)(trace->model40_es_change_count %
                VM_BYOB_MODEL40_ES_HISTORY);

            trace->model40_es_change_pcs[index] = observation->point.linear_pc;
            trace->model40_es_change_selectors[index] = es->selector;
            trace->model40_es_change_bases[index] = es->base;
            trace->model40_es_change_cr0[index] = observation->current_cpu.cr0;
            ++trace->model40_es_change_count;
            trace->model40_last_es_selector = es->selector;
            trace->model40_last_es_base = es->base;
        }
    }
    if (observation->point.linear_pc == 0x000c0cd7u && trace->machine != LIB_NULL) {
        ++trace->model40_int10_entry_count;
        trace->model40_int10_entry_predecessor = trace->last_linear_pc;
        trace->model40_int10_entry_ss = observation->current_cpu.ss.selector;
        trace->model40_int10_entry_sp = (lib_u16)
            observation->current_cpu.esp;
    }
    if ((observation->point.linear_pc == 0x000c0d2du ||
         observation->point.linear_pc == 0x000c0d30u) && trace->machine != LIB_NULL) {
        trace->model40_int10_iret_frame_observed = LIB_TRUE;
        ++trace->model40_int10_iret_frame_count;
        trace->model40_int10_iret_frame_pc = observation->point.linear_pc;
        trace->model40_int10_iret_ss = observation->current_cpu.ss.selector;
        trace->model40_int10_iret_sp = (lib_u16)
            observation->current_cpu.esp;
        trace->model40_int10_iret_esp = observation->current_cpu.esp;
        trace->model40_int10_iret_ss_base = observation->current_cpu.ss.base;
        trace->model40_int10_iret_ss_limit = observation->current_cpu.ss.limit;
        trace->model40_int10_iret_ss_big = observation->current_cpu.ss.big;
        trace->model40_int10_iret_cs_default_32 =
            observation->current_cpu.cs.defsize;
        (void)x86_core_machine_memory_read(trace->machine,
            observation->current_cpu.ss.base + trace->model40_int10_iret_sp,
            trace->model40_int10_iret_words,
            sizeof(trace->model40_int10_iret_words));
    }
    if (observation->point.linear_pc == 0x000fd7a6u && trace->machine != LIB_NULL) {
        trace->model40_bios_iret_frame_observed = LIB_TRUE;
        trace->model40_bios_iret_ss = observation->current_cpu.ss.selector;
        trace->model40_bios_iret_sp = (lib_u16)observation->current_cpu.esp;
        (void)x86_core_machine_memory_read(trace->machine,
            observation->current_cpu.ss.base +
                (lib_u16)(trace->model40_bios_iret_sp - 6u),
            trace->model40_bios_iret_words,
            sizeof(trace->model40_bios_iret_words));
    }
    if (!trace->model40_invalid_entry_observed && trace->machine != LIB_NULL &&
        observation->current_cpu.cs.base + observation->current_cpu.eip ==
            0x000e0cd7u) {
        trace->model40_invalid_entry_observed = LIB_TRUE;
        trace->model40_invalid_entry_source = observation->point;
        trace->model40_invalid_entry_ss = observation->current_cpu.ss.selector;
        trace->model40_invalid_entry_sp = (lib_u16)
            observation->current_cpu.esp;
    }
    if (observation->point.linear_pc >= 0x000c0000u &&
        observation->point.linear_pc < 0x000c4000u) {
        if (trace->model40_video_rom_entries == 0u)
            trace->model40_video_rom_first_pc = observation->point.linear_pc;
        ++trace->model40_video_rom_entries;
    }
    if (observation->point.linear_pc == 0x000c04c4u)
        trace->model40_video_pit_read_pending = 2u;
    vm_byob_fdc_retirement_record(trace, observation);
    vm_byob_model40_video_retirement_record(trace, observation);
    vm_byob_cmos_retirement_record(trace, observation);
    if (trace->model40_video_pit_read_pending != 0u &&
        observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_READ &&
        observation->io_port == 0x0040u) {
        if (trace->model40_video_pit_read_pending == 2u) {
            trace->model40_video_pit_low = (lib_u8)observation->io_value;
            trace->model40_video_pit_read_pending = 1u;
        } else {
            const lib_size index = (lib_size)(trace->model40_video_pit_samples %
                VM_BYOB_MODEL40_VIDEO_PIT_HISTORY);

            trace->model40_video_pit_history[index] = (lib_u16)(
                trace->model40_video_pit_low | ((lib_u16)observation->io_value << 8u));
            ++trace->model40_video_pit_samples;
            trace->model40_video_pit_read_pending = 0u;
        }
    }
    if (observation->point.byte_count >= 3u &&
        observation->point.bytes[0u] == 0x0fu &&
        observation->point.bytes[1u] == 0x22u &&
        observation->point.bytes[2u] == 0x00u && trace->machine != LIB_NULL) {
        trace->model40_protected_transition_observed =
            x86_core_machine_memory_read(trace->machine, 0x0009f300u,
                trace->model40_gdt, sizeof(trace->model40_gdt)) == LIB_STATUS_OK;
        (void)x86_core_machine_memory_read(trace->machine, 0x000f0a13u,
            trace->model40_gdtr_pointer, sizeof(trace->model40_gdtr_pointer));
    }
    if ((observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_READ ||
         observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_WRITE) &&
        (observation->io_port == 0x0060u || observation->io_port == 0x0064u)) {
        const lib_size index = (lib_size)(trace->kbc_port_accesses %
            VM_BYOB_KBC_WRITE_HISTORY);

        trace->kbc_port_history[index] = (vm_byob_fdc_port_event) {
            observation->point.linear_pc, observation->io_port,
            (lib_u8)observation->io_value,
            observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_WRITE };
        ++trace->kbc_port_accesses;
        trace->kbc_last_port = observation->io_port;
        trace->kbc_last_value = (lib_u8)observation->io_value;
        trace->kbc_last_pc = observation->point.linear_pc;
        if (observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_READ &&
            observation->point.linear_pc == 0xf1febu && observation->io_port == 0x0064u) {
            if (trace->kbc_reset_xmit_status_count < sizeof(trace->kbc_reset_xmit_status_values)) {
                trace->kbc_reset_xmit_status_values[trace->kbc_reset_xmit_status_count++] =
                    (lib_u8)observation->io_value;
            }
        }
        if (observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_WRITE &&
            observation->point.linear_pc >= 0xf1fe0u && observation->point.linear_pc < 0xf2028u &&
            observation->io_port == 0x0060u) {
            trace->kbc_reset_xmit_output_seen = LIB_TRUE;
            trace->kbc_reset_xmit_output = (lib_u8)observation->io_value;
        }
        if (observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_WRITE) {
            trace->kbc_write_history[trace->kbc_write_count %
                VM_BYOB_KBC_WRITE_HISTORY] = trace->kbc_port_history[index];
            ++trace->kbc_write_count;
            if (observation->io_port == 0x0060u && observation->io_value == 0xffu) {
                trace->kbc_keyboard_reset_seen = LIB_TRUE;
                trace->kbc_keyboard_reset_read_count = 0u;
            }
            if (observation->io_port == 0x0060u && observation->io_value == 0x4du) {
                ++trace->kbc_data4d_writes;
                trace->kbc_data4d_pc = observation->point.linear_pc;
                trace->kbc_data4d_bat_pending =
                    test_board_boot_bat_ready(trace->board);
                trace->kbc_data4d_irq_asserted =
                    test_board_boot_keyboard_irq(trace->board);
            }
        } else if (trace->kbc_keyboard_reset_seen && observation->io_port == 0x0060u &&
            trace->kbc_keyboard_reset_read_count <
                sizeof(trace->kbc_keyboard_reset_reads) /
                    sizeof(trace->kbc_keyboard_reset_reads[0u])) {
            trace->kbc_keyboard_reset_reads[trace->kbc_keyboard_reset_read_count++] =
                trace->kbc_port_history[index];
        } else if (observation->point.linear_pc == 0xf03a6u &&
            observation->io_port == 0x0064u && trace->kbc_first_self_test_status == 0u) {
            trace->kbc_first_self_test_status = (lib_u8)observation->io_value;
        }
    }
    if (observation->io_direction == X86_CORE_MACHINE_RETIREMENT_IO_READ &&
        observation->io_port == 0x0061u) {
        ++trace->model40_port61_reads;
        if ((observation->io_value & 0x10u) == 0u) {
            ++trace->model40_port61_refresh_low_reads;
            if (observation->point.linear_pc == 0x000f1a3bu) {
                ++trace->model40_port61_refresh_low_wait_reads;
            }
        }
        trace->model40_port61_last_pc = observation->point.linear_pc;
        trace->model40_port61_last_value = (lib_u8)observation->io_value;
        if (observation->point.linear_pc == 0x000f05a8u ||
            observation->point.linear_pc == 0x000f05aeu) {
            ++trace->ibm5170_refresh_diagnostic_reads;
            trace->ibm5170_refresh_diagnostic_in_ticks += observation->source_ticks;
            if ((observation->io_value & 0x10u) == 0u)
                ++trace->ibm5170_refresh_diagnostic_low_reads;
        }
        if (observation->point.linear_pc == 0x000fd1b1u) {
            ++trace->model40_memory_parity_test_reads;
            trace->model40_memory_parity_test_last_value =
                (lib_u8)observation->io_value;
        }
    }
    if (observation->point.linear_pc == 0x000f05acu ||
        observation->point.linear_pc == 0x000f05b2u) {
        trace->ibm5170_refresh_diagnostic_loop_ticks += observation->source_ticks;
        if (observation->control_outcome == X86_CORE_MACHINE_RETIREMENT_CONTROL_TAKEN)
            ++trace->ibm5170_refresh_diagnostic_loop_taken;
        else if (observation->control_outcome ==
            X86_CORE_MACHINE_RETIREMENT_CONTROL_FALLTHROUGH)
            ++trace->ibm5170_refresh_diagnostic_loop_not_taken;
    }
    if (observation->point.linear_pc == 0x000f05aau ||
        observation->point.linear_pc == 0x000f05b0u)
        trace->ibm5170_refresh_diagnostic_test_ticks += observation->source_ticks;
    if (observation->point.linear_pc == 0x000f05c9u &&
        observation->control_outcome == X86_CORE_MACHINE_RETIREMENT_CONTROL_TAKEN)
        ++trace->ibm5170_refresh_diagnostic_error_branch_taken;
    if (observation->point.linear_pc == 0x000f05b8u && trace->machine != LIB_NULL) {
        trace->ibm5170_refresh_diagnostic_count =
            (lib_u16)observation->current_cpu.ecx;
        trace->ibm5170_refresh_diagnostic_count_valid = 1;
    }
    if (observation->point.linear_pc == 0x000fd1abu &&
        observation->control_outcome == X86_CORE_MACHINE_RETIREMENT_CONTROL_TAKEN) {
        ++trace->model40_memory_compare_error_branches;
    }
    if (observation->point.linear_pc == 0x000fd1b7u &&
        observation->control_outcome == X86_CORE_MACHINE_RETIREMENT_CONTROL_TAKEN) {
        ++trace->model40_memory_parity_error_branches;
    }
    if (observation->point.linear_pc == 0x000fc2d0u && trace->machine != LIB_NULL) {
        trace->model40_memory_error_es = observation->current_cpu.es.selector;
        trace->model40_memory_error_di = (lib_u16)observation->current_cpu.edi;
        trace->model40_memory_error_ax = (lib_u16)observation->current_cpu.eax;
    }
    if (observation->point.linear_pc == 0x000fc1a9u && trace->machine != LIB_NULL) {
        ++trace->model40_memory_test_entries;
        trace->model40_memory_test_dx = (lib_u16)observation->current_cpu.edx;
        trace->model40_memory_test_ax_entry = (lib_u16)observation->current_cpu.eax;
    }
    if (observation->point.linear_pc == 0x000fc101u) {
        ++trace->model40_memory_pattern_producer_entries;
        trace->model40_memory_pattern_producer_active = LIB_TRUE;
    }
    if (observation->point.linear_pc == 0x000fc1c8u) {
        trace->model40_memory_pattern_producer_active = LIB_FALSE;
    }
    if (observation->point.linear_pc == 0x000fbe83u && trace->machine != LIB_NULL) {
        x86_video_bus_observation video = {0};

        (void)test_board_boot_video(trace->board, &video);
        trace->model40_memory_status_test_active = LIB_TRUE;
        trace->model40_memory_status_test_ax_entry =
            (lib_u16)observation->current_cpu.eax;
        trace->model40_memory_status_test_video_memory_disabled =
            video.cpu_memory_disabled;
        trace->model40_memory_status_test_graphics_6 =
            video.graphics_miscellaneous;
        trace->model40_memory_status_test_sequencer_0 =
            video.sequencer_reset;
        trace->model40_memory_status_test_gdtr_base =
            observation->current_cpu.gdtr.base;
        trace->model40_memory_status_test_gdtr_limit =
            observation->current_cpu.gdtr.limit;
        (void)x86_core_machine_memory_read(trace->machine,
            trace->model40_memory_status_test_gdtr_base + 0x48u,
            trace->model40_memory_status_test_descriptor,
            sizeof(trace->model40_memory_status_test_descriptor));
        (void)x86_core_machine_memory_read(trace->machine,
            0x00fb0000u,
            trace->model40_memory_status_test_high_b_page,
            sizeof(trace->model40_memory_status_test_high_b_page));
    }
    if (observation->point.linear_pc == 0x000fbe86u) {
        trace->model40_memory_status_test_active = LIB_FALSE;
    }
    if (observation->point.linear_pc == 0x000fc2d2u) {
        ++trace->model40_memory_error_exit_entries;
        trace->model40_memory_error_exit_predecessor = trace->last_linear_pc;
    }
    if (observation->point.linear_pc == 0x000fd1eau && trace->machine != LIB_NULL) {
        const x86_core_cpu_debug_cpu_snapshot *cpu = &observation->current_cpu;

        ++trace->model40_memory_address_failures;
        trace->model40_memory_address_failure_ds = cpu->ds.selector;
        trace->model40_memory_address_failure_si = (lib_u16)cpu->esi;
        trace->model40_memory_address_failure_eax = cpu->eax;
        trace->model40_memory_address_failure_ebx = cpu->ebx;
        trace->model40_memory_address_failure_ebp = cpu->ebp;
        trace->model40_memory_address_failure_eflags = cpu->eflags;
    }
    if (observation->point.linear_pc == 0x000fd14cu) {
        ++trace->model40_ram_post_entries;
    } else if (observation->point.linear_pc == 0x000fd1ddu) {
        ++trace->model40_ram_post_returns;
    } else if (observation->point.linear_pc == 0x000fd1eau) {
        ++trace->model40_ram_post_failures;
    }
    if (observation->point.linear_pc == 0x000fa660u) {
        ++trace->model40_resume_entries;
        trace->model40_resume_predecessor = trace->last_linear_pc;
        trace->model40_resume_ax = trace->machine == LIB_NULL ? 0u :
            (lib_u16)observation->current_cpu.eax;
    } else if (observation->point.linear_pc == 0x000fb8deu) {
        ++trace->model40_post_setup_entries;
        trace->model40_post_setup_predecessor = trace->last_linear_pc;
    } else if (observation->point.linear_pc == 0x000fb9b5u) {
        ++trace->model40_video_clear_entries;
    } else if (observation->point.linear_pc == 0x000fb9d5u) {
        ++trace->model40_video_delay_entries;
        trace->model40_video_delay_predecessor = trace->last_linear_pc;
    } else if (observation->point.linear_pc >= 0x000fd41du &&
        observation->point.linear_pc <= 0x000fd49eu) {
        lib_size post_latch_index = VM_BYOB_MODEL40_POST_LATCH_PATHS;

        switch (observation->point.linear_pc) {
        case 0x000fd41du: post_latch_index = 0u; break;
        case 0x000fd434u: post_latch_index = 1u; break;
        case 0x000fd44cu: post_latch_index = 2u; break;
        case 0x000fd461u: post_latch_index = 3u; break;
        case 0x000fd49eu: post_latch_index = 4u; break;
        }
        if (post_latch_index < VM_BYOB_MODEL40_POST_LATCH_PATHS) {
            ++trace->model40_post_latch_path_entries[post_latch_index];
            trace->model40_post_latch_path_predecessors[post_latch_index] =
                trace->last_linear_pc;
        }
    } else if (observation->point.linear_pc == 0x000fd4b4u) {
        ++trace->model40_resume_prompt_entries;
        trace->model40_resume_prompt_predecessor = trace->last_linear_pc;
    } else if (observation->point.linear_pc == 0x000fd501u) {
        ++trace->model40_resume_wait_entries;
        trace->model40_resume_wait_predecessor = trace->last_linear_pc;
    }
    if (observation->point.linear_pc == 0x000fc7fbu) {
        const lib_size helper_index = (lib_size)(
            trace->model40_post_status_helper_entries %
            VM_BYOB_MODEL40_POST_STATUS_HELPER_HISTORY);

        trace->model40_post_status_helper_predecessors[helper_index] =
            trace->last_linear_pc;
        ++trace->model40_post_status_helper_entries;
        trace->model40_post_status_helper_predecessor = trace->last_linear_pc;
    } else if (observation->point.linear_pc == 0x000fc043u && trace->machine != LIB_NULL) {
        ++trace->model40_memory_address_test_entries;
        trace->model40_memory_address_test_eflags = observation->current_cpu.eflags;
        (void)x86_core_machine_memory_read(trace->machine,
            observation->current_cpu.ds.base + 0x58u,
            &trace->model40_memory_address_test_status,
            sizeof(trace->model40_memory_address_test_status));
    } else if (observation->point.linear_pc == 0x000fc04bu && trace->machine != LIB_NULL) {
        ++trace->model40_memory_address_error_entries;
        trace->model40_memory_address_error_predecessor = trace->last_linear_pc;
        trace->model40_memory_address_error_ds = observation->current_cpu.ds.selector;
        trace->model40_memory_address_error_ds_base = observation->current_cpu.ds.base;
        (void)x86_core_machine_memory_read(trace->machine,
            trace->model40_memory_address_error_ds_base + 0x58u,
            &trace->model40_memory_address_error_status,
            sizeof(trace->model40_memory_address_error_status));
    } else if (observation->point.linear_pc == 0x000f8720u && trace->machine != LIB_NULL) {
        const lib_size history_index = (lib_size)(
            trace->model40_memory_pattern_entries % VM_BYOB_MODEL40_MEMORY_BASE_HISTORY);

        trace->model40_memory_pattern_bases[history_index] =
            observation->current_cpu.es.base;
        if (trace->model40_memory_pattern_entries == 0u) {
            trace->model40_memory_pattern_es_base = observation->current_cpu.es.base;
            trace->model40_memory_pattern_es_selector =
                observation->current_cpu.es.selector;
        }
        ++trace->model40_memory_pattern_entries;
    } else if (observation->point.linear_pc == 0x000f8738u && trace->machine != LIB_NULL &&
        trace->model40_memory_pattern_after_edi == 0u) {
        trace->model40_memory_pattern_after_es_base =
            observation->current_cpu.es.base;
        trace->model40_memory_pattern_after_eax = observation->current_cpu.eax;
        trace->model40_memory_pattern_after_edi = observation->current_cpu.edi;
        {
            const lib_u32 physical =
                trace->model40_memory_pattern_after_es_base +
                (lib_u16)((trace->model40_memory_pattern_after_edi - 4u) & 0xffffu);

            if (physical >= 0x00fa0000u && physical <= 0x00fffffeu) {
                (void)x86_core_machine_memory_read(trace->machine, physical,
                    &trace->model40_memory_pattern_after_value,
                    sizeof(trace->model40_memory_pattern_after_value));
            }
        }
    } else if (observation->point.linear_pc == 0x000fc1cbu && trace->machine != LIB_NULL) {
        lib_u32 physical = observation->current_cpu.es.base +
            (lib_u16)((observation->current_cpu.edi - 2u) & 0xffffu);
        const lib_size history_index = (lib_size)(
            trace->model40_memory_compare_failures % VM_BYOB_MODEL40_MEMORY_BASE_HISTORY);

        trace->model40_memory_compare_bases[history_index] =
            observation->current_cpu.es.base;
        ++trace->model40_memory_compare_failures;
        trace->model40_memory_compare_eax = observation->current_cpu.eax;
        trace->model40_memory_compare_edi = observation->current_cpu.edi;
        trace->model40_memory_compare_es_base = observation->current_cpu.es.base;
        trace->model40_memory_compare_es_selector =
            observation->current_cpu.es.selector;
        trace->model40_memory_compare_cr0 = observation->current_cpu.cr0;
        trace->model40_memory_compare_gdtr_base = observation->current_cpu.gdtr.base;
        trace->model40_memory_compare_gdtr_limit = observation->current_cpu.gdtr.limit;
        (void)x86_core_machine_memory_read(trace->machine,
            trace->model40_memory_compare_gdtr_base + 0x48u,
            trace->model40_memory_compare_descriptor,
            sizeof(trace->model40_memory_compare_descriptor));
        if (physical >= 0x00fa0000u && physical <= 0x00fffffeu) {
            (void)x86_core_machine_memory_read(trace->machine, physical,
                &trace->model40_memory_compare_value,
                sizeof(trace->model40_memory_compare_value));
        }
        ++trace->model40_memory_scas_entries;
        trace->model40_memory_scas_ax = (lib_u16)observation->current_cpu.eax;
        trace->model40_memory_scas_di = (lib_u16)observation->current_cpu.edi;
        trace->model40_memory_scas_es = observation->current_cpu.es.selector;
        trace->model40_memory_scas_es_base = observation->current_cpu.es.base;
        trace->model40_memory_scas_eflags = observation->current_cpu.eflags;
    } else if (observation->point.linear_pc == 0x000fc1ccu &&
        observation->control_outcome == X86_CORE_MACHINE_RETIREMENT_CONTROL_TAKEN &&
        trace->machine != LIB_NULL) {
        ++trace->model40_memory_compare_branch_taken;
        trace->model40_memory_compare_eax = observation->current_cpu.eax;
        trace->model40_memory_compare_edi = observation->current_cpu.edi;
        trace->model40_memory_compare_es_selector =
            observation->current_cpu.es.selector;
        trace->model40_memory_compare_es_base = observation->current_cpu.es.base;
        {
            const lib_u32 physical = trace->model40_memory_compare_es_base +
                (lib_u16)((trace->model40_memory_compare_edi - 2u) & 0xffffu);

            if (physical >= 0x00fa0000u && physical <= 0x00fffffeu) {
                (void)x86_core_machine_memory_read(trace->machine, physical,
                    &trace->model40_memory_compare_value,
                    sizeof(trace->model40_memory_compare_value));
            }
        }
    } else if (observation->point.linear_pc == 0x000fc207u &&
        trace->machine != LIB_NULL) {
        const lib_u32 physical = observation->current_cpu.es.base +
            (lib_u16)observation->current_cpu.edi;

        ++trace->model40_memory_mismatch_entries;
        trace->model40_memory_mismatch_ax = (lib_u16)observation->current_cpu.eax;
        trace->model40_memory_mismatch_di = (lib_u16)observation->current_cpu.edi;
        trace->model40_memory_mismatch_es = observation->current_cpu.es.selector;
        trace->model40_memory_mismatch_es_base = observation->current_cpu.es.base;
        trace->model40_memory_b_window_writes_at_mismatch =
            trace->model40_memory_b_window_writes;
        trace->model40_memory_b_window_last_pc_at_mismatch =
            trace->model40_memory_b_window_last_pc;
        (void)x86_core_machine_memory_read(trace->machine, physical,
            &trace->model40_memory_mismatch_value,
            sizeof(trace->model40_memory_mismatch_value));
        if (trace->model40_memory_status_test_active) {
            ++trace->model40_memory_status_test_mismatches;
            trace->model40_memory_status_test_expected =
                (lib_u16)observation->current_cpu.eax;
            trace->model40_memory_status_test_offset =
                (lib_u16)observation->current_cpu.edi;
            trace->model40_memory_status_test_es =
                observation->current_cpu.es.selector;
            trace->model40_memory_status_test_es_base =
                observation->current_cpu.es.base;
            trace->model40_memory_status_test_cr0 =
                observation->current_cpu.cr0;
            (void)x86_core_machine_memory_read(trace->machine,
                trace->model40_memory_status_test_es_base +
                    trace->model40_memory_status_test_offset,
                &trace->model40_memory_status_test_actual,
                sizeof(trace->model40_memory_status_test_actual));
        }
    } else if ((observation->point.linear_pc == 0x000fbe62u ||
        observation->point.linear_pc == 0x000fbe86u) &&
        trace->machine != LIB_NULL) {
        ++trace->model40_memory_test_return_entries;
        trace->model40_memory_test_return_ax =
            (lib_u16)observation->current_cpu.eax;
    } else if ((observation->point.linear_pc == 0x000f85b4u ||
        observation->point.linear_pc == 0x000fbc8au ||
        observation->point.linear_pc == 0x000fbcf3u ||
        observation->point.linear_pc == 0x000fbd51u ||
        observation->point.linear_pc == 0x000fbd9bu ||
        observation->point.linear_pc == 0x000fbdd4u ||
        observation->point.linear_pc == 0x000fbe09u ||
        observation->point.linear_pc == 0x000fbe38u ||
        observation->point.linear_pc == 0x000fbe67u ||
        observation->point.linear_pc == 0x000fbe8bu ||
        observation->point.linear_pc == 0x000fc084u ||
        observation->point.linear_pc == 0x000fc0acu) && trace->machine != LIB_NULL) {
        ++trace->model40_post_status_58_writes;
        trace->model40_post_status_58_last_pc = observation->point.linear_pc;
        (void)x86_core_machine_memory_read(trace->machine,
            0x00000458u, &trace->model40_post_status_58_last_value,
            sizeof(trace->model40_post_status_58_last_value));
    } else {
        lib_size post_status_index = VM_BYOB_MODEL40_POST_STATUS_WRITERS;

        switch (observation->point.linear_pc) {
        case 0x000f8324u: post_status_index = 0u; break;
        case 0x000fbbd1u: post_status_index = 1u; break;
        case 0x000fc801u: post_status_index = 2u; break;
        case 0x000fd30cu: post_status_index = 3u; break;
        case 0x000fd323u: post_status_index = 4u; break;
        case 0x000fd41du: post_status_index = 5u; break;
        case 0x000fd434u: post_status_index = 6u; break;
        case 0x000fd44cu: post_status_index = 7u; break;
        case 0x000fd461u: post_status_index = 8u; break;
        case 0x000fd49eu: post_status_index = 9u; break;
        case 0x000ff4e2u: post_status_index = 10u; break;
        case 0x000ff54du: post_status_index = 11u; break;
        }
        if (post_status_index < VM_BYOB_MODEL40_POST_STATUS_WRITERS) {
            ++trace->model40_post_status_writer_entries[post_status_index];
            trace->model40_post_status_writer_predecessors[post_status_index] =
                trace->last_linear_pc;
        }
        if (observation->point.linear_pc == 0x000fc801u) {
            (void)x86_core_machine_memory_read(trace->machine, 0x00000412u,
                &trace->model40_post_status_value, 1u);
        }
    }
    if (!trace->real_286_high_flags_observed && trace->machine != LIB_NULL &&
        observation->cpu_profile == X86_CORE_CPU_PROFILE_80286 &&
        (observation->current_cpu.cr0 & VCPU_CR0_PE) == 0u &&
        (observation->current_cpu.eflags & 0xf000u) != 0u) {
        trace->real_286_high_flags_observed = LIB_TRUE;
        trace->real_286_high_flags_point = observation->point;
        trace->real_286_high_flags_value = observation->current_cpu.eflags;
    }
    if (trace->machine != LIB_NULL &&
        (observation->current_cpu.cs.base +
            observation->current_cpu.eip == 0x0001450fu ||
         observation->current_cpu.cs.base +
            observation->current_cpu.eip == 0x000145efu)) {
        const lib_u8 index = (lib_u8)(
            trace->near_ud_count % VM_BYOB_NEAR_UD_HISTORY);

        trace->near_ud_history[index] = observation->point;
        trace->near_ud_eflags[index] = trace->machine == LIB_NULL ? 0u :
            observation->current_cpu.eflags;
        trace->near_ud_eax[index] = trace->machine == LIB_NULL ? 0u :
            observation->current_cpu.eax;
        trace->near_ud_ebx[index] = trace->machine == LIB_NULL ? 0u :
            observation->current_cpu.ebx;
        ++trace->near_ud_count;
    }
    if (observation->point.linear_pc == trace->int15_linear &&
            trace->machine != LIB_NULL) {
        ++trace->int15_calls;
        trace->last_int15_ah = (lib_u8)(
            observation->current_cpu.eax >> 8u);
        if (trace->last_int15_ah == 0x24u) trace->int15_ah_seen |= 0x01u;
        if (trace->last_int15_ah == 0x87u) trace->int15_ah_seen |= 0x02u;
        if (trace->last_int15_ah == 0x88u) trace->int15_ah_seen |= 0x04u;
        if (trace->last_int15_ah == 0xc0u) trace->int15_ah_seen |= 0x08u;
    }
    if (observation->point.byte_count >= 3u &&
            observation->point.bytes[0u] == 0x0fu &&
            observation->point.bytes[1u] == 0x01u) {
        if ((observation->point.bytes[2u] & 0x38u) == 0u) ++trace->sgdt_calls;
        if ((observation->point.bytes[2u] & 0x38u) == 0x08u) ++trace->sidt_calls;
    }
    if (observation->point.byte_count >= 1u &&
            observation->point.bytes[0u] == 0x9cu && trace->machine != LIB_NULL) {
        ++trace->pushf_calls;
        trace->last_pushf_high = (lib_u16)(
            observation->current_cpu.eflags & 0xf000u);
    }
    if (observation->point.linear_pc == 0x00007cebu) {
        if (trace->machine != LIB_NULL) {
            const lib_u16 ds = observation->current_cpu.ds.selector;
            const lib_u16 es = observation->current_cpu.es.selector;
            const lib_u16 si = (lib_u16)observation->current_cpu.esi;
            const lib_u16 di = (lib_u16)observation->current_cpu.edi;

            trace->boot_loader_ds = ds;
            trace->boot_loader_es = es;
            trace->boot_loader_si = si;
            trace->boot_loader_di = di;
            trace->boot_loader_cx = (lib_u16)observation->current_cpu.ecx;
            trace->boot_loader_flags =
                (lib_u16)observation->current_cpu.eflags;
            (void)x86_core_machine_memory_read(trace->machine, (lib_u32)ds * 16u + si,
                trace->boot_loader_left, sizeof(trace->boot_loader_left));
            (void)x86_core_machine_memory_read(trace->machine, (lib_u32)es * 16u + di,
                trace->boot_loader_right, sizeof(trace->boot_loader_right));
        }
        trace->boot_loader_jz_observed = LIB_TRUE;
        trace->boot_loader_jz_outcome = observation->control_outcome;
    }
    if (observation->point.linear_pc == 0x00007cedu) {
        trace->boot_loader_error_observed = LIB_TRUE;
        trace->boot_loader_previous_pc = trace->last_linear_pc;
        trace->boot_loader_previous_outcome = trace->boot_loader_jz_outcome;
    }
    if (observation->point.linear_pc == 0x00007d30u && trace->machine != LIB_NULL) {
        trace->boot_loader_read_return_observed = LIB_TRUE;
        trace->boot_loader_read_return_flags =
            (lib_u16)observation->current_cpu.eflags;
        (void)x86_core_machine_memory_read(trace->machine, 0x003eu,
            trace->boot_loader_int13_state, sizeof(trace->boot_loader_int13_state));
    }
    trace->last_linear_pc = observation->point.linear_pc;
}

/* Run is bounded to one instruction. The callback copies only public facts;
 * guest memory is sampled after run returns to the paused boundary. */
static void vm_byob_retirement_observe(void *context,
    const x86_core_machine_retirement_observation *observation)
{
    vm_byob_boot_trace *trace = context;

    trace->pending_retirement = *observation;
    trace->retirement_pending = LIB_TRUE;
}

static void vm_byob_trace(void *context, const x86_core_machine_trace_event *event)
{
    vm_byob_boot_trace *trace = (vm_byob_boot_trace *)context;

    if (trace == LIB_NULL || event == LIB_NULL) return;
    if ((event->type == X86_CORE_MACHINE_TRACE_PORT_WRITE ||
         event->type == X86_CORE_MACHINE_TRACE_TRANSACTION_BEGIN ||
         event->type == X86_CORE_MACHINE_TRACE_TRANSACTION_COMMIT ||
         event->type == X86_CORE_MACHINE_TRACE_TRANSACTION_CANCEL) && event->address == 0x0060u &&
        event->linear_pc >= 0x000f1fe0u && event->linear_pc < 0x000f2028u &&
        trace->kbc_reset_xmit_transaction_count <
            sizeof(trace->kbc_reset_xmit_transactions) /
            sizeof(trace->kbc_reset_xmit_transactions[0u])) {
        trace->kbc_reset_xmit_transactions[trace->kbc_reset_xmit_transaction_count++] = *event;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_RESET) {
        ++trace->reset_events;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_PORT_WRITE && event->address == 0x0092u) {
        ++trace->a20_port_write_count;
        trace->a20_port_last_value = (lib_u8)event->value;
        trace->a20_port_last_pc = event->linear_pc;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_MEMORY_READ &&
        event->address >= 0x000f0000u && event->address < 0x00100000u) {
        ++trace->rom_memory_reads;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_MEMORY_WRITE &&
        event->address >= 0x000b8000u && event->address < 0x000bc000u) {
        ++trace->cga_memory_writes;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_MEMORY_WRITE &&
        event->address == 0x00000412u) {
        ++trace->model40_post_latch_writes;
        trace->model40_post_latch_last_pc = event->linear_pc;
        trace->model40_post_latch_last_value = (lib_u8)event->value;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_MEMORY_WRITE &&
        event->address >= 0x001e0000u && event->address < 0x001e0010u) {
        ++trace->model40_memory_1e_writes;
        trace->model40_memory_1e_last_pc = event->linear_pc;
        trace->model40_memory_1e_last_value = (lib_u8)event->value;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_MEMORY_WRITE &&
        event->address >= 0x0000d8a0u && event->address < 0x0000d930u) {
        ++trace->ibm5170_gdt_writes;
        trace->ibm5170_gdt_last_address = event->address;
        trace->ibm5170_gdt_last_value = (lib_u8)event->value;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_MEMORY_WRITE &&
        event->address >= 0x0018u && event->address < 0x001cu) {
        const lib_u8 index = (lib_u8)(event->address - 0x0018u);

        trace->int6_vector_write_bytes[index] = (lib_u8)event->value;
        trace->int6_vector_write_mask |= (lib_u8)(1u << index);
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_CPU_RETIRE) {
        if (event->linear_pc == 0x000fa5d3u) {
            ++trace->model40_reset_vector_target_entries;
            trace->model40_reset_vector_target_predecessor = trace->last_linear_pc;
        }
        ++trace->cpu_retires;
        trace->last_linear_pc = event->linear_pc;
        if (event->linear_pc >= 0x000fe360u && event->linear_pc < 0x000fe37cu)
            ++trace->pit_wait_first_retires;
        if (event->linear_pc >= 0x000fe37cu && event->linear_pc < 0x000fe398u)
            ++trace->pit_wait_second_retires;
        if (event->linear_pc >= 0x000fe390u && event->linear_pc < 0x000fe3a6u)
            ++trace->irq0_retires;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_TRANSACTION_BEGIN &&
        (event->detail & 0xffu) == X86_CORE_MACHINE_TRANSACTION_OWNER_CPU &&
        ((event->detail >> 8u) & 0xffu) ==
            X86_CORE_MACHINE_TRANSACTION_CPU_PORT_WRITE &&
        event->address >= 0x03f0u && event->address <= 0x03f7u) {
        x86_core_machine_trace_event write = *event;

        write.type = X86_CORE_MACHINE_TRACE_PORT_WRITE;
        vm_byob_fdc_port_record(trace, &write);
        ++trace->fdc_port_accesses;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_TRANSACTION_BEGIN &&
        (event->detail & 0xffu) == X86_CORE_MACHINE_TRANSACTION_OWNER_CPU &&
        ((event->detail >> 8u) & 0xffu) ==
            X86_CORE_MACHINE_TRANSACTION_CPU_PORT_WRITE && event->address == 0x0092u) {
        ++trace->a20_port_write_count;
        trace->a20_port_last_value = (lib_u8)event->value;
        trace->a20_port_last_pc = event->linear_pc;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_TRANSACTION_BEGIN &&
        (event->detail & 0xffu) == X86_CORE_MACHINE_TRANSACTION_OWNER_CPU &&
        ((event->detail >> 8u) & 0xffu) ==
            X86_CORE_MACHINE_TRANSACTION_CPU_PORT_WRITE &&
        event->address >= 0x01f0u && event->address <= 0x01f7u) {
        x86_core_machine_trace_event write = *event;

        write.type = X86_CORE_MACHINE_TRACE_PORT_WRITE;
        vm_byob_hdc_port_record(trace, &write);
        ++trace->hdc_port_accesses;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_TRANSACTION_COMMIT &&
        (event->detail & 0xffu) == X86_CORE_MACHINE_TRANSACTION_OWNER_CPU &&
        ((event->detail >> 8u) & 0xffu) ==
            X86_CORE_MACHINE_TRANSACTION_CPU_PORT_READ &&
        event->address >= 0x03f0u && event->address <= 0x03f7u) {
        x86_core_machine_trace_event read = *event;

        read.type = X86_CORE_MACHINE_TRACE_PORT_READ;
        vm_byob_fdc_port_record(trace, &read);
        ++trace->fdc_port_accesses;
        return;
    }
    if (event->type == X86_CORE_MACHINE_TRACE_TRANSACTION_COMMIT &&
        (event->detail & 0xffu) == X86_CORE_MACHINE_TRANSACTION_OWNER_CPU &&
        ((event->detail >> 8u) & 0xffu) ==
            X86_CORE_MACHINE_TRANSACTION_CPU_PORT_READ &&
        event->address >= 0x01f0u && event->address <= 0x01f7u) {
        x86_core_machine_trace_event read = *event;

        read.type = X86_CORE_MACHINE_TRACE_PORT_READ;
        vm_byob_hdc_port_record(trace, &read);
        ++trace->hdc_port_accesses;
        return;
    }
    if (event->type != X86_CORE_MACHINE_TRACE_PORT_READ &&
        event->type != X86_CORE_MACHINE_TRACE_PORT_WRITE) return;
    if (event->type == X86_CORE_MACHINE_TRACE_PORT_WRITE && event->address == 0x0084u) {
        ++trace->model40_video_error_writes;
        trace->model40_video_error_last_value = (lib_u8)event->value;
        trace->model40_video_error_last_pc = event->linear_pc;
    }
    if (event->address >= 0x03f0u && event->address <= 0x03f7u) {
        vm_byob_fdc_port_record(trace, event);
        ++trace->fdc_port_accesses;
    } else if (event->address >= 0x01f0u && event->address <= 0x01f7u) {
        vm_byob_hdc_port_record(trace, event);
        ++trace->hdc_port_accesses;
    } else if (event->address >= 0x0060u && event->address <= 0x0063u) {
        ++trace->xt_ppi_port_accesses;
    } else if (event->address >= 0x0020u && event->address <= 0x0021u) {
        ++trace->pic_port_accesses;
    } else if (event->address >= 0x0040u && event->address <= 0x0043u) {
        ++trace->pit_port_accesses;
    } else if (event->address >= 0x03d0u && event->address <= 0x03dfu) {
        ++trace->cga_port_accesses;
    }
}

static void vm_byob_model40_memory_write_sample(vm_byob_boot_trace *trace,
    const x86_core_cpu_debug_cpu_snapshot *cpu, lib_u32 physical, lib_size bytes)
{
    lib_u32 pc;

    if (trace == LIB_NULL || trace->machine == LIB_NULL) return;
    /* The producer is instruction entry; values are read at the paused
     * boundary and may include later writes within that instruction. */
    pc = cpu->cs.base + cpu->eip;
    if (physical <= 0x00000042u &&
        (lib_u64)physical + bytes > 0x00000040u) {
        const lib_size index = (lib_size)(trace->model40_int10_vector_write_count %
            VM_BYOB_MODEL40_INT10_VECTOR_HISTORY);

        trace->model40_int10_vector_write_observed = LIB_TRUE;
        ++trace->model40_int10_vector_write_count;
        trace->model40_int10_vector_write_pc = pc;
        trace->model40_int10_vector_write_cs = cpu->cs.selector;
        (void)x86_core_machine_memory_read(trace->machine,
            0x00000040u,
            &trace->model40_int10_vector_offset,
            sizeof(trace->model40_int10_vector_offset));
        (void)x86_core_machine_memory_read(trace->machine,
            0x00000042u,
            &trace->model40_int10_vector_segment,
            sizeof(trace->model40_int10_vector_segment));
        trace->model40_int10_vector_history_pc[index] = pc;
        trace->model40_int10_vector_history_cs[index] = cpu->cs.selector;
        trace->model40_int10_vector_history_offset[index] =
            trace->model40_int10_vector_offset;
        trace->model40_int10_vector_history_segment[index] =
            trace->model40_int10_vector_segment;
    }
    if (physical <= 0x0000010au &&
        (lib_u64)physical + bytes > 0x00000108u) {
        const lib_size index = (lib_size)(trace->model40_int42_vector_write_count %
            VM_BYOB_MODEL40_INT10_VECTOR_HISTORY);

        ++trace->model40_int42_vector_write_count;
        trace->model40_int42_vector_write_pc[index] = pc;
        (void)x86_core_machine_memory_read(trace->machine,
            0x00000108u, &trace->model40_int42_vector_history_offset[index],
            sizeof(trace->model40_int42_vector_history_offset[index]));
        (void)x86_core_machine_memory_read(trace->machine,
            0x0000010au, &trace->model40_int42_vector_history_segment[index],
            sizeof(trace->model40_int42_vector_history_segment[index]));
    }
    if (physical <= 0x00000458u && (lib_u64)physical + bytes > 0x00000458u) {
        const lib_size index = (lib_size)(
            trace->model40_post_status_58_observer_writes %
            VM_BYOB_MODEL40_POST_STATUS_58_HISTORY);

        ++trace->model40_post_status_58_observer_writes;
        trace->model40_post_status_58_observer_last_pc = pc;
        (void)x86_core_machine_memory_read(trace->machine,
            0x00000458u,
            &trace->model40_post_status_58_observer_last_value,
            sizeof(trace->model40_post_status_58_observer_last_value));
        trace->model40_post_status_58_observer_pcs[index] = pc;
        trace->model40_post_status_58_observer_values[index] =
            trace->model40_post_status_58_observer_last_value;
    }
    if (physical <= VM_BYOB_MODEL40_POST_PRIVATE_STATUS_PHYSICAL &&
        (lib_u64)physical + bytes > VM_BYOB_MODEL40_POST_PRIVATE_STATUS_PHYSICAL) {
        const lib_size index = (lib_size)(
            trace->model40_post_private_status_writes %
            VM_BYOB_MODEL40_POST_PRIVATE_STATUS_HISTORY);

        ++trace->model40_post_private_status_writes;
        trace->model40_post_private_status_last_pc = pc;
        (void)x86_core_machine_memory_read(trace->machine,
            VM_BYOB_MODEL40_POST_PRIVATE_STATUS_PHYSICAL,
            &trace->model40_post_private_status_last_value,
            sizeof(trace->model40_post_private_status_last_value));
        trace->model40_post_private_status_pcs[index] = pc;
        trace->model40_post_private_status_values[index] =
            trace->model40_post_private_status_last_value;
    }
    if (physical >= 0x000b0000u && physical < 0x000c0000u) {
        if (trace->model40_memory_b_window_writes == 0u)
            trace->model40_memory_b_window_first_pc = pc;
        ++trace->model40_memory_b_window_writes;
        trace->model40_memory_b_window_last_pc = pc;
    }
    if (physical < 0x000b0002u && (lib_u64)physical + bytes > 0x000b0000u) {
        x86_video_bus_observation video = {0};

        (void)test_board_boot_video(trace->board, &video);
        ++trace->model40_memory_b_first_word_writes;
        trace->model40_memory_b_first_word_retirements = trace->model40_retirements;
        trace->model40_memory_b_first_word_last_pc = pc;
        (void)x86_core_machine_memory_read(trace->machine,
            0x000b0000u, &trace->model40_memory_b_first_word_last_value,
            sizeof(trace->model40_memory_b_first_word_last_value));
        trace->model40_memory_b_first_word_graphics_6 =
            video.graphics_miscellaneous;
        trace->model40_memory_b_first_word_sequencer_0 =
            video.sequencer_reset;
        trace->model40_memory_b_first_word_video_memory_disabled =
            video.cpu_memory_disabled;
    }
    if (physical >= 0x00fb0000u && physical < 0x00fc0000u) {
        if (trace->model40_memory_fb_page_writes == 0u)
            trace->model40_memory_fb_page_first_pc = pc;
        ++trace->model40_memory_fb_page_writes;
        trace->model40_memory_fb_page_last_pc = pc;
    }
    if (physical < 0x00fb0010u && (lib_u64)physical + bytes > 0x00fb0000u) {
        const lib_size history = (lib_size)(trace->model40_memory_high_b_page_writes %
            VM_BYOB_MODEL40_HIGH_B_WRITE_HISTORY);

        if (trace->model40_memory_high_b_page_writes == 0u)
            trace->model40_memory_high_b_page_first_pc = pc;
        ++trace->model40_memory_high_b_page_writes;
        trace->model40_memory_high_b_page_last_pc = pc;
        trace->model40_memory_high_b_write_pcs[history] = pc;
        trace->model40_memory_high_b_write_producer[history] =
            trace->model40_memory_pattern_producer_active;
        if (trace->model40_memory_pattern_producer_active)
            ++trace->model40_memory_pattern_producer_high_b_writes;
        (void)x86_core_machine_memory_read(trace->machine,
            0x00fb0000u,
            trace->model40_memory_high_b_write_pages[history],
            sizeof(trace->model40_memory_high_b_write_pages[history]));
    }
    if (physical < 0x00fb0002u && (lib_u64)physical + bytes > 0x00fb0000u) {
        ++trace->model40_memory_fb_first_word_writes;
        trace->model40_memory_fb_first_word_retirements = trace->model40_retirements;
        trace->model40_memory_fb_first_word_last_pc = pc;
        (void)x86_core_machine_memory_read(trace->machine,
            0x00fb0000u, &trace->model40_memory_fb_first_word_last_value,
            sizeof(trace->model40_memory_fb_first_word_last_value));
    }
    if (physical < 0x00fa0000u || physical >= 0x01000000u) return;
    if (trace->model40_memory_high_writes == 0u) {
        trace->model40_memory_high_first_address = physical;
        trace->model40_memory_high_first_value = (lib_u8)bytes;
    }
    ++trace->model40_memory_high_writes;
    trace->model40_memory_high_last_address = physical;
    trace->model40_memory_high_last_pc = pc;
    trace->model40_memory_high_last_value = (lib_u8)bytes;
    if (trace->model40_memory_high_last_pc == 0x000f8738u) {
        if (trace->model40_memory_pattern_write_count == 0u)
            trace->model40_memory_pattern_write_first_address = physical;
        ++trace->model40_memory_pattern_write_count;
        trace->model40_memory_pattern_write_last_address = physical;
    }
}

static lib_status vm_byob_paused_write_sample(vm_byob_boot_trace *trace)
{
    x86_core_cpu_debug_instruction_observation instruction;
    x86_core_cpu_debug_cpu_snapshot entry;
    lib_u32 clear_mask;
    lib_status status = x86_core_machine_debug_capture_instruction_observation(
        trace->machine, &instruction);

    if (status == LIB_STATUS_OK) status = x86_core_machine_debug_capture_cpu_snapshot(
        trace->machine, X86_CORE_CPU_SNAPSHOT_INSTRUCTION_ENTRY, &entry);
    if (status == LIB_STATUS_OK) status = x86_core_machine_observe_address_clear_mask(
        trace->machine, &clear_mask);
    if (status != LIB_STATUS_OK) return status;
    /* Physical POST probes cannot translate paged linear records, or prove
     * completeness when the bounded debugger record is full. */
    if ((entry.cr0 & VCPU_CR0_PG) != 0u) return LIB_STATUS_UNSUPPORTED;
    if (instruction.memory_access_count == X86_CORE_CPU_DEBUG_MEMORY_ACCESS_CAPACITY)
        return LIB_STATUS_LIMIT_EXCEEDED;
    for (lib_size access = 0u; access < instruction.memory_access_count; ++access) {
        const x86_core_cpu_debug_memory_access *memory = &instruction.memory_accesses[access];

        if (memory->write) vm_byob_model40_memory_write_sample(trace, &entry,
            memory->linear & ~clear_mask, memory->bytes);
    }
    return LIB_STATUS_OK;
}

static lib_i32 vm_byob_paused_sample_smoke(void)
{
    /* Authored jump and two vector writes; no external firmware or media. */
    const lib_u8 rom[32] = {
        0xeau, 0x10u, 0x80u, 0u, 0u,
        [16] = 0xc7u, 0x06u, 0x40u, 0u, 0x34u, 0x12u,
        0xc7u, 0x06u, 0x42u, 0u, 0x78u, 0x56u, 0xf4u
    };
    const x86_core_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_CPU_PROFILE_80386,
        .ticks_per_instruction = 1u
    };
    vm_byob_boot_trace trace = {0};
    x86_core_machine_run_result result;
    lib_i32 failed = 1;

    if (x86_core_machine_neutral_create(&config, &trace.machine) != LIB_STATUS_OK ||
        x86_core_machine_register_immutable_rom_mapping(trace.machine, 0x8000u,
            rom, sizeof(rom)) != LIB_STATUS_OK ||
        x86_core_machine_register_immutable_rom_mapping_reset_alias(trace.machine,
            0x8000u, 0xfffffff0u, 16u) != LIB_STATUS_OK ||
        x86_core_machine_freeze_execution_providers(trace.machine) != LIB_STATUS_OK ||
        x86_core_machine_reset(trace.machine) != LIB_STATUS_OK ||
        x86_core_machine_set_retirement_observation_provider(trace.machine,
            &(x86_core_machine_retirement_observation_provider){
                vm_byob_retirement_observe, &trace}) != LIB_STATUS_OK) goto done;
    for (lib_size instruction = 0u; instruction < 3u; ++instruction) {
        const lib_u64 before = trace.model40_int10_vector_write_count;

        if (x86_core_machine_run(trace.machine,
                (x86_core_machine_run_budget){1u, 0u}, &result) != LIB_STATUS_OK ||
            result.executed != 1u || !trace.retirement_pending ||
            trace.model40_int10_vector_write_count != before ||
            vm_byob_paused_write_sample(&trace) != LIB_STATUS_OK) goto done;
        trace.retirement_pending = LIB_FALSE;
    }
    if (trace.model40_int10_vector_write_count != 2u ||
        trace.model40_int10_vector_offset != 0x1234u ||
        trace.model40_int10_vector_segment != 0x5678u ||
        trace.model40_int10_vector_history_pc[0u] != 0x8010u ||
        trace.model40_int10_vector_history_pc[1u] != 0x8016u ||
        trace.model40_int10_vector_history_segment[0u] != 0u) goto done;
    failed = 0;
done:
    x86_core_machine_destroy(trace.machine);
    printf("MODEL40:PAUSED-WRITE-SAMPLE:%s\n", failed ? "FAIL" : "OK");
    return failed;
}

static lib_i32 vm_byob_snapshot_has(const x86_video_snapshot *snapshot,
    const char *text)
{
    lib_size cell;
    lib_size length;

    if (snapshot == LIB_NULL || text == LIB_NULL ||
        snapshot->kind != X86_VIDEO_KIND_TEXT) return 0;
    length = lib_text_length(text);
    for (cell = 0u; cell + length <= (lib_size)snapshot->columns * snapshot->rows;
        ++cell) {
        if (!lib_memory_compare(snapshot->characters + cell, text, length)) return 1;
    }
    return 0;
}

static lib_i32 vm_byob_snapshot_has_prompt(const x86_video_snapshot *snapshot)
{
    lib_size cell;
    lib_size cells;

    if (snapshot == LIB_NULL || snapshot->kind != X86_VIDEO_KIND_TEXT) return 0;
    cells = (lib_size)snapshot->columns * snapshot->rows;
    for (cell = 0u; cell + 3u < cells; ++cell) {
        if (isalpha(snapshot->characters[cell]) &&
            snapshot->characters[cell + 1u] == ':' &&
            snapshot->characters[cell + 2u] == '\\' &&
            snapshot->characters[cell + 3u] == '>') return 1;
    }
    return 0;
}

static lib_i32 vm_byob_send_f1(x86_nxvm_machine *session, lib_i32 pressed,
    lib_u8 *out_scan_set)
{
    x86_nxvm_test_guest_input_event event = {0};
    lib_u8 scan_set = 0u;

    if (session == LIB_NULL || session->x86_core_machine == LIB_NULL ||
        out_scan_set == LIB_NULL || x86_nxvm_board_keyboard_get_native_scan_set(
            session->board, &scan_set) !=
            LIB_STATUS_OK) return 0;
    *out_scan_set = scan_set;
    event.kind = X86_NXVM_TEST_GUEST_INPUT_KEY;
    event.data.key.scan_code = 0x3bu;
    event.data.key.virtual_key = 0x70u;
    event.data.key.pressed = pressed != 0;
    return vm_test_submit_host_input(session, &event) == LIB_STATUS_OK;
}

static lib_i32 vm_byob_text_memory_has(x86_core_machine *machine, const char *text)
{
    lib_u8 bytes[0x4000];
    lib_size offset;
    lib_size length;

    if (machine == LIB_NULL || text == LIB_NULL ||
        x86_core_machine_memory_read(machine, 0x000b8000u, bytes, sizeof(bytes)) !=
            LIB_STATUS_OK) return 0;
    length = lib_text_length(text);
    for (offset = 0u; offset + length * 2u <= sizeof(bytes); offset += 2u) {
        lib_size index;

        for (index = 0u; index < length && bytes[offset + index * 2u] == text[index];
            ++index) {}
        if (index == length) return 1;
    }
    return 0;
}

static void vm_byob_print_text_rows(x86_core_machine *machine)
{
    lib_u8 bytes[80u * 25u * 2u];
    lib_u32 row;

    if (machine == LIB_NULL || x86_core_machine_memory_read(machine, 0x000b8000u,
            bytes, sizeof(bytes)) != LIB_STATUS_OK) return;
    for (row = 0u; row < 25u; ++row) {
        char line[81];
        lib_u32 column;
        lib_i32 nonblank = 0;

        for (column = 0u; column < 80u; ++column) {
            lib_u8 character = bytes[(row * 80u + column) * 2u];

            line[column] = character >= 0x20u && character < 0x7fu ?
                (char)character : ' ';
            if (line[column] != ' ') nonblank = 1;
        }
        line[80u] = '\0';
        if (nonblank) printf("BOOT-PROBE=text-row-%u=%s\n",
            (unsigned int)row, line);
    }
}

static lib_i32 vm_byob_memory_has(x86_core_machine *machine, lib_u32 address,
    lib_size byte_count, const char *text)
{
    lib_u8 bytes[1024];
    lib_size offset;
    lib_size length;

    if (machine == LIB_NULL || text == LIB_NULL || byte_count > sizeof(bytes) ||
        x86_core_machine_memory_read(machine, address, bytes, byte_count) != LIB_STATUS_OK) {
        return 0;
    }
    length = lib_text_length(text);
    for (offset = 0u; offset + length <= byte_count; ++offset) {
        if (!lib_memory_compare(bytes + offset, text, length)) return 1;
    }
    return 0;
}

static lib_i32 vm_byob_memory_equal(x86_core_machine *machine, lib_u32 left,
    lib_u32 right, lib_size byte_count)
{
    lib_u8 left_bytes[32];
    lib_u8 right_bytes[32];

    return machine != LIB_NULL && byte_count <= sizeof(left_bytes) &&
        x86_core_machine_memory_read(machine, left, left_bytes, byte_count) == LIB_STATUS_OK &&
        x86_core_machine_memory_read(machine, right, right_bytes, byte_count) == LIB_STATUS_OK &&
        !lib_memory_compare(left_bytes, right_bytes, byte_count);
}

static lib_u32 vm_byob_snapshot_checksum(
    const x86_video_snapshot *snapshot)
{
    lib_u32 checksum = 0u;
    lib_size cell;
    lib_size cells;

    if (snapshot == LIB_NULL) return 0u;
    cells = (lib_size)snapshot->columns * snapshot->rows;
    for (cell = 0u; cell < cells; ++cell) {
        checksum = checksum * 33u + snapshot->characters[cell];
    }
    return checksum;
}

int main(lib_i32 argc, char **argv)
{
    if (argc == 2 && !lib_text_compare(argv[1], "--self-test"))
        return vm_byob_paused_sample_smoke();
    /* Keep the host-side diagnostic wall-clock budget observable even when a
       guest instruction is stalled behind an unbounded Core wait path. */
    x86_core_machine_run_budget budget = {256u, 256u};
    integration_ini_session ini_session = {0};
    x86_nxvm_machine *session = LIB_NULL;
    x86_core_machine_run_result result = {0};
    x86_video_snapshot snapshot;
    x86_core_cpu_diagnostic diagnostic = {0};
    x86_core_cpu_debug_cpu_snapshot current_cpu;
    x86_core_machine_trace_provider trace_provider;
    vm_byob_boot_trace trace = {0};
    ULONGLONG started;
    ULONGLONG progress;
    ULONGLONG next_display_capture;
    lib_u32 checksum = 0u;
    lib_u32 linear_pc = 0u;
    lib_u32 port_61 = 0u;
    lib_u32 port_87 = 0u;
    lib_u32 waiting_linear_pc = 0u;
    lib_u16 post_caller_offset = 0u;
    lib_u16 int6_offset = 0u;
    lib_u16 int6_segment = 0u;
    lib_u8 post_interrupt_flag = 0u;
    lib_u8 post_manufacturing_error_flag = 0u;
    lib_u8 last_fdc_command = 0u;
    lib_u8 last_fdc_bytes[9] = {0};
    lib_u8 last_fdc_result[3] = {0u, 0u, 0u};
    lib_u8 last_fdc_phase = 0u;
    lib_u32 last_fdc_remaining = 0u;
    x86_dma_signals last_dma = { 0u, 4u, LIB_FALSE };
    lib_u64 executed_total = 0u;
    lib_u64 run_count = 0u;
    lib_u32 last_reason = X86_CORE_MACHINE_STOP_NONE;
    lib_u32 last_detail = 0u;
    lib_i32 last_wait_advanced = 0;
    lib_u32 wall_limit = VM_BYOB_BOOT_WALL_LIMIT_MILLISECONDS;
    lib_u32 no_progress_limit = VM_BYOB_BOOT_NO_PROGRESS_LIMIT_MILLISECONDS;
    ULONGLONG resume_f1_prompt_at = 0u;
    ULONGLONG resume_f1_make_at = 0u;
    ULONGLONG next_text_memory_scan;
    lib_i32 have_checksum = 0;
    lib_i32 have_linear_pc = 0;
    lib_i32 waiting_for_interrupt = 0;
    lib_i32 waiting_with_deadline = 0;
    lib_i32 waiting_interrupts_enabled = 0;
    lib_i32 waiting_in_rom = 0;
    lib_i32 waiting_in_low_memory = 0;
    lib_i32 post_memory_failure = 0;
    lib_i32 post_keyboard_failure = 0;
    lib_i32 post_floppy_failure = 0;
    lib_i32 post_resume_required = 0;
    lib_i32 resume_f1_sent = 0;
    lib_i32 short_budget;
    lib_i32 stop_at_first_exception;
    lib_i32 trace_enabled;
    lib_i32 turbo;
    lib_i32 no_retirement_observation;
    lib_i32 press_resume_f1;
    lib_i32 exit_code = 1;

    stop_at_first_exception = 0;
    short_budget = 0;
    trace_enabled = 0;
    no_retirement_observation = 0;
    press_resume_f1 = 0;
    turbo = 0;
    while (argc > 1) {
        const char *option = argv[argc - 1];

        if (!lib_text_compare(option, "--first-exception")) stop_at_first_exception = 1;
        else if (!lib_text_compare(option, "--short")) short_budget = 1;
        else if (!lib_text_compare(option, "--trace")) trace_enabled = 1;
        else if (!lib_text_compare(option, "--no-retirement-observation"))
            no_retirement_observation = 1;
        else if (!lib_text_compare(option, "--resume-f1")) press_resume_f1 = 1;
        else if (!lib_text_compare(option, "--turbo")) turbo = 1;
        else break;
        --argc;
    }
    if (short_budget) {
        wall_limit = 25000u;
        no_progress_limit = 7500u;
    }
    if (argc != 3) {
        printf("BOOT-PROBE=invalid-arguments\n");
        goto done;
    }
    if (integration_ini_session_open(argv[1], argv[2], &ini_session) != LIB_STATUS_OK)
        return 77;
    session = ini_session.session;
    if (session == LIB_NULL) goto done;
    /* A diagnostic begins at the same explicit reset boundary as the delivery
       runner, rather than inheriting construction's initial Core reset. */
    if (x86_nxvm_machine_reset(session) != LIB_STATUS_OK) {
        printf("BOOT-PROBE=reset-failed\n");
        goto done;
    }
    {
        x86_core_machine_memory_route boundary_route = X86_CORE_MACHINE_MEMORY_ROUTE_PROVIDER;
        const lib_status boundary_status = x86_core_machine_memory_query(session->x86_core_machine, 0x00100000u, 2u,
            X86_CORE_MACHINE_MEMORY_ACCESS_WRITE, &boundary_route);
        lib_size memory_bytes = 0u;

        if (x86_core_machine_get_memory_bytes(session->x86_core_machine,
                &memory_bytes) != LIB_STATUS_OK) goto done;

        printf("BOOT-PROBE=memory-installed=%llu-a20=%u-boundary-write-status=%u-route=%u\n",
            (unsigned long long)memory_bytes,
            (unsigned int)test_x86_nxvm_a20_is_enabled(session->x86_core_machine),
            (unsigned int)boundary_status, (unsigned int)boundary_route);
    }
    trace.machine = session->x86_core_machine;
    trace.board = session->board;
    if (model40_profile_is_selected(&session->construction)) {
        (void)x86_core_machine_debug_set_watchpoint(session->x86_core_machine,
            X86_CORE_CPU_DEBUG_WATCH_WRITE, 0x00fe0000u);
    }
    {
        lib_u16 offset = 0u;
        lib_u16 segment = 0u;

        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0054u, &offset,
                sizeof(offset)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x0056u, &segment,
                sizeof(segment)) == LIB_STATUS_OK) {
            trace.int15_linear = (lib_u32)segment * 16u + offset;
        }
    }
    if (turbo && x86_nxvm_machine_set_speed(session, X86_NXVM_MACHINE_SPEED_TURBO) != LIB_STATUS_OK) {
        printf("BOOT-PROBE=setup-failed\n");
        goto done;
    }
    if (turbo) {
        /* The probe has no interactive command/display loop.  A larger,
         * instruction-only quantum matches the production Turbo runner:
         * Core still performs every instruction and deadline, but an
         * unrelated tick ceiling cannot turn this diagnostic into Standard. */
        budget.instructions = 4096u;
        budget.ticks = 0u;
    }
    if (!no_retirement_observation &&
        x86_core_machine_set_retirement_observation_provider(session->x86_core_machine,
            &(x86_core_machine_retirement_observation_provider) {
                vm_byob_retirement_observe, &trace }) != LIB_STATUS_OK) {
        printf("BOOT-PROBE=setup-failed\n");
        goto done;
    }
    if (!no_retirement_observation || model40_profile_is_selected(&session->construction)) {
        budget.instructions = 1u;
        printf("BOOT-PROBE=memory-sampling=paused-instruction-boundary-write-source=cpu-debug-record-not-bus-log\n");
    }
    /* This is probe-only observability after construction; the FDC retains the
       sole terminal event path and no guest-visible state is changed. */
    test_board_boot_bind_fdc_observer(session->board,
        &(x86_nxvm_board_fdc_terminal_observation_provider) {
            vm_byob_fdc_terminal_observe, &trace });
    if (trace_enabled) {
        trace_provider.callback = vm_byob_trace;
        trace_provider.context = &trace;
        if (x86_core_machine_set_trace_provider(session->x86_core_machine, &trace_provider) !=
            LIB_STATUS_OK) {
            printf("BOOT-PROBE=setup-failed\n");
            goto done;
        }
    }
    x86_nxvm_machine_executor_state_start(&session->control.state);
    started = GetTickCount64();
    progress = started;
    next_display_capture = started;
    next_text_memory_scan = started;
    while (GetTickCount64() - started < wall_limit) {
        x86_core_machine_run_budget run_budget = budget;
        lib_u32 current;
        ULONGLONG now;

        if (stop_at_first_exception && have_linear_pc &&
            (linear_pc == 0x0001450fu || linear_pc == 0x000145efu) &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x0018u,
                &trace.int6_pre_fault_offset,
                sizeof(trace.int6_pre_fault_offset)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x001au,
                &trace.int6_pre_fault_segment,
                sizeof(trace.int6_pre_fault_segment)) == LIB_STATUS_OK) {
            trace.int6_pre_fault_snapshot_valid = LIB_TRUE;
            run_budget.instructions = 1u;
        }
        /* This probe drives Core directly; its host input is delivered by the
         * VM adapter before each Core quantum. */
        const lib_status run_status = x86_core_machine_run(
            session->x86_core_machine, run_budget, &result);
        if (trace_enabled && result.reason == X86_CORE_MACHINE_STOP_RESET_REQUESTED) {
            trace.model40_shutdown_diagnostic_valid =
                x86_core_machine_get_cpu_diagnostic(session->x86_core_machine,
                    &trace.model40_shutdown_diagnostic) == LIB_STATUS_OK;
            trace.model40_protected_transition_observed =
                x86_core_machine_memory_read(session->x86_core_machine, 0x0009f300u,
                    trace.model40_gdt, sizeof(trace.model40_gdt)) == LIB_STATUS_OK;
        }
        if (result.executed != 0u &&
            model40_profile_is_selected(&session->construction)) {
            const lib_status sample_status = vm_byob_paused_write_sample(&trace);

            if (sample_status != LIB_STATUS_OK) {
                printf("BOOT-PROBE=write-sample-failed-status=%u\n", (unsigned)sample_status);
                goto done;
            }
        }
        if (trace.retirement_pending) {
            trace.retirement_pending = LIB_FALSE;
            vm_byob_retirement_sample(&trace, &trace.pending_retirement);
        }
        if (run_status != LIB_STATUS_OK) {
            lib_u8 fault_bytes[4] = {0u};
            lib_u8 far_pointer[6] = {0u};
            lib_u8 descriptor[8] = {0u};
            x86_core_cpu_debug_cpu_snapshot fault_cpu;

            (void)x86_core_machine_memory_read(session->x86_core_machine,
                result.linear_pc, fault_bytes, sizeof(fault_bytes));
            (void)x86_core_machine_memory_read(session->x86_core_machine,
                0x000f8a1fu, far_pointer, sizeof(far_pointer));
            (void)x86_core_machine_memory_read(session->x86_core_machine,
                0x000f0a0bu, descriptor, sizeof(descriptor));
            printf("BOOT-PROBE=run-failed-reason=%u-detail=%08X-pc=%05X\n",
                (unsigned int)result.reason, (unsigned int)result.detail,
                (unsigned int)result.linear_pc);
            printf("BOOT-PROBE=fault-bytes=%02X,%02X,%02X,%02X\n",
                (unsigned int)fault_bytes[0u], (unsigned int)fault_bytes[1u],
                (unsigned int)fault_bytes[2u], (unsigned int)fault_bytes[3u]);
            if (x86_core_machine_debug_capture_cpu_snapshot(session->x86_core_machine,
                    X86_CORE_CPU_SNAPSHOT_CURRENT, &fault_cpu) == LIB_STATUS_OK) {
                printf("BOOT-PROBE=cpu-cr0=%08X-cs=%04X-base=%08X-eip=%08X-gdt=%08X/%08X\n",
                    (unsigned int)fault_cpu.cr0, (unsigned int)fault_cpu.cs.selector,
                    (unsigned int)fault_cpu.cs.base, (unsigned int)fault_cpu.eip,
                    (unsigned int)fault_cpu.gdtr.base, (unsigned int)fault_cpu.gdtr.limit);
            }
            mydeskpro386_d4_platform_observation d4 = {0};
            (void)model40_profile_d4_observe(session, &d4);
            printf("BOOT-PROBE=d4-control=%02X-ram-setup=%04X\n",
                (unsigned int)d4.memory_control,
                (unsigned int)d4.memory_ram_setup);
            printf("BOOT-PROBE=refresh-pending=%u\n",
                (unsigned int)test_board_boot_refresh_request(session->board,
                    &(lib_u8){0}));
            printf("BOOT-PROBE=far-pointer=%02X,%02X,%02X,%02X,%02X,%02X-gdt-entry=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)far_pointer[0u], (unsigned int)far_pointer[1u],
                (unsigned int)far_pointer[2u], (unsigned int)far_pointer[3u],
                (unsigned int)far_pointer[4u], (unsigned int)far_pointer[5u],
                (unsigned int)descriptor[0u], (unsigned int)descriptor[1u],
                (unsigned int)descriptor[2u], (unsigned int)descriptor[3u],
                (unsigned int)descriptor[4u], (unsigned int)descriptor[5u],
                (unsigned int)descriptor[6u], (unsigned int)descriptor[7u]);
            goto done;
        }
        ++run_count;
        last_reason = result.reason;
        last_detail = result.detail;
        executed_total += result.executed;
        if (stop_at_first_exception && x86_core_machine_get_cpu_diagnostic(
                session->x86_core_machine, &diagnostic) == LIB_STATUS_OK &&
            diagnostic.first_delivered_exception.valid) {
            lib_size index;

            printf("BOOT-PROBE=first-exception-pc=%05X\n", (unsigned int)
                diagnostic.first_delivered_exception.point.linear_pc);
            printf("BOOT-PROBE=first-exception-flags=%08X-eax=%08X-ebx=%08X-ecx=%08X-edx=%08X\n",
                (unsigned int)diagnostic.first_delivered_exception.eflags,
                (unsigned int)diagnostic.first_delivered_exception.eax,
                (unsigned int)diagnostic.first_delivered_exception.ebx,
                (unsigned int)diagnostic.first_delivered_exception.ecx,
                (unsigned int)diagnostic.first_delivered_exception.edx);
            for (index = 0u; index < diagnostic.recent_count; ++index) {
                const x86_core_cpu_execution_point *point = &diagnostic.recent[index];

                printf("BOOT-PROBE=pre-exception-%u=%05X-%02X,%02X,%02X,%02X\n",
                    (unsigned int)index, (unsigned int)point->linear_pc,
                    (unsigned int)point->bytes[0u], (unsigned int)point->bytes[1u],
                    (unsigned int)point->bytes[2u], (unsigned int)point->bytes[3u]);
            }
            goto done;
        }
        x86_fdc_observation fdc_observation;
        if (test_board_fdc_capture(session->board, &fdc_observation) != LIB_STATUS_OK) {
            printf("BOOT-PROBE=fdc-observation-unavailable\n");
            goto done;
        }
        if (fdc_observation.command_index != 0u ||
            (fdc_observation.msr & 0x10u) != 0u) {
            last_fdc_command = fdc_observation.command[0u];
            lib_memory_copy(last_fdc_bytes, fdc_observation.command,
                sizeof(last_fdc_bytes));
            last_fdc_result[0u] = fdc_observation.st0;
            last_fdc_result[1u] = fdc_observation.st1;
            last_fdc_result[2u] = fdc_observation.st2;
            last_fdc_phase = (lib_u8)fdc_observation.phase;
            last_fdc_remaining = fdc_observation.transfer_remaining;
            last_dma = test_board_boot_dma_signals(session->board, 0u);
        }
        if (result.reason == X86_CORE_MACHINE_STOP_FAULT) {
            printf("BOOT-PROBE=guest-fault\n");
            goto done;
        }
        if (result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            x86_core_cpu_state cpu;
            x86_core_machine_time_observation observation;
            lib_bool advanced = LIB_FALSE;

            if (x86_core_machine_capture_time_observation(session->x86_core_machine,
                    &observation) != LIB_STATUS_OK ||
                x86_core_machine_get_cpu_state(session->x86_core_machine, &cpu) !=
                    LIB_STATUS_OK) {
                printf("BOOT-PROBE=run-failed\n");
                goto done;
            }
            waiting_for_interrupt = 1;
            waiting_with_deadline = observation.next_deadline_valid;
            waiting_interrupts_enabled = (cpu.eflags & 0x00000200u) != 0u;
            waiting_in_rom = cpu.cs_base + cpu.eip >= 0x000f0000u &&
                cpu.cs_base + cpu.eip < 0x00100000u;
            waiting_in_low_memory = cpu.cs_base + cpu.eip < 0x00040000u;
            waiting_linear_pc = cpu.cs_base + cpu.eip;
            if (x86_nxvm_machine_waiting_advance(session, &result, &advanced) !=
                LIB_STATUS_OK) {
                printf("BOOT-PROBE=run-failed\n");
                goto done;
            }
            last_wait_advanced = advanced;
        }
        else waiting_for_interrupt = 0;
        now = GetTickCount64();
        /* REP string instructions may correctly retire thousands of units at
         * one linear PC during firmware memory tests.  A changing PC is useful
         * diagnostic context, but it is not the definition of guest progress. */
        if (result.executed != 0u || result.ticks != 0u) progress = now;
        if (now >= next_display_capture) {
            lib_status display_status = x86_nxvm_board_capture_display_snapshot(
                session->board, &snapshot);

            next_display_capture = now + VM_BYOB_BOOT_DISPLAY_CADENCE_MILLISECONDS;
            if (display_status != LIB_STATUS_OK && display_status != LIB_STATUS_UNSUPPORTED) {
                printf("BOOT-PROBE=display-failed-status=%u\n",
                    (unsigned int)display_status);
                goto done;
            }
            if (now >= next_text_memory_scan) {
                const lib_i32 resume_visible = vm_byob_text_memory_has(
                    session->x86_core_machine, "RESUME");
                const lib_i32 installer_visible = resume_f1_sent &&
                    vm_byob_text_memory_has(session->x86_core_machine, "ENTER=Continue");

                next_text_memory_scan = now + 250u;
                if (press_resume_f1 && !resume_f1_sent &&
                    resume_f1_prompt_at == 0u && resume_visible) {
                    resume_f1_prompt_at = now;
                }
                post_resume_required |= resume_visible;
                if (installer_visible) {
                    printf("BOOT-PROBE=installer-ready\n");
                    exit_code = 0;
                    goto done;
                }
            }
            if (display_status == LIB_STATUS_OK) {
                if (vm_byob_snapshot_has(&snapshot,
                        "Setup is determining your system configuration")) {
                    printf("BOOT-PROBE=installer-running\n");
                    exit_code = 0;
                    goto done;
                }
                if (vm_byob_snapshot_has_prompt(&snapshot)) {
                    printf("BOOT-PROBE=dos-prompt\n");
                    exit_code = 0;
                    goto done;
                }
                if (vm_byob_snapshot_has(&snapshot, "Current date")) {
                    printf("BOOT-PROBE=date-input\n");
                    exit_code = 0;
                    goto done;
                }
                if (vm_byob_snapshot_has(&snapshot, "ENTER=Continue")) {
                    printf("BOOT-PROBE=installer-ready\n");
                    exit_code = 0;
                    goto done;
                }
                current = vm_byob_snapshot_checksum(&snapshot);
                post_memory_failure |= vm_byob_snapshot_has(&snapshot, "201");
                post_keyboard_failure |= vm_byob_snapshot_has(&snapshot, "301");
                post_floppy_failure |= vm_byob_snapshot_has(&snapshot, "601");
                post_resume_required |= vm_byob_snapshot_has(&snapshot, "RESUME");
                if (!have_checksum || current != checksum) {
                    checksum = current;
                    have_checksum = 1;
                    progress = now;
                }
            }
        }
        if (press_resume_f1 && !resume_f1_sent && resume_f1_prompt_at != 0u &&
            now - resume_f1_prompt_at >= 100u) {
            lib_u8 scan_set = 0u;

            if (!vm_byob_send_f1(session, 1, &scan_set)) {
                printf("BOOT-PROBE=resume-f1-input-failed\n");
                goto done;
            }
            resume_f1_sent = 1;
            resume_f1_make_at = now;
            started = GetTickCount64();
            progress = started;
            printf("BOOT-PROBE=resume-f1-sent-scan-set=%u\n",
                (unsigned int)scan_set);
        }
        if (resume_f1_sent && resume_f1_make_at != 0u &&
            now - resume_f1_make_at >= 25u) {
            lib_u8 scan_set = 0u;

            if (!vm_byob_send_f1(session, 0, &scan_set)) {
                printf("BOOT-PROBE=resume-f1-release-failed\n");
                goto done;
            }
            resume_f1_make_at = 0u;
        }
        if (!have_linear_pc || result.linear_pc != linear_pc) {
            linear_pc = result.linear_pc;
            have_linear_pc = 1;
        }
        if (GetTickCount64() - progress >= no_progress_limit) {
            if (waiting_for_interrupt) {
                if (x86_core_machine_debug_capture_cpu_snapshot(session->x86_core_machine,
                        X86_CORE_CPU_SNAPSHOT_CURRENT, &current_cpu) != LIB_STATUS_OK) {
                    printf("BOOT-PROBE=waiting-cpu-snapshot-unavailable\n");
                    goto done;
                }
                if (!waiting_with_deadline) printf("BOOT-PROBE=waiting-no-deadline\n");
                else if (waiting_interrupts_enabled)
                    printf("BOOT-PROBE=waiting-deadline-if-enabled\n");
                else if (waiting_in_rom) printf("BOOT-PROBE=waiting-rom-if-disabled\n");
                else if (waiting_in_low_memory)
                    printf("BOOT-PROBE=waiting-low-memory-if-disabled\n");
                else printf("BOOT-PROBE=waiting-other-if-disabled\n");
                printf("BOOT-PROBE=waiting-linear-pc=%05X\n",
                    (unsigned int)waiting_linear_pc);
                printf("BOOT-PROBE=post-message-offset=%04X\n",
                    (unsigned int)(lib_u16)current_cpu.ebp);
                if (x86_core_machine_memory_read(session->x86_core_machine,
                        current_cpu.ss.base +
                        (lib_u16)current_cpu.esp + 2u,
                        &post_caller_offset, sizeof(post_caller_offset)) == LIB_STATUS_OK) {
                    printf("BOOT-PROBE=post-caller-offset=%04X\n",
                        (unsigned int)post_caller_offset);
                }
                if (x86_core_machine_memory_read(session->x86_core_machine, 0x046bu,
                        &post_interrupt_flag, sizeof(post_interrupt_flag)) ==
                    LIB_STATUS_OK) {
                    printf(post_interrupt_flag == 0u ?
                        "BOOT-PROBE=post-interrupt-flag-cleared\n" :
                        "BOOT-PROBE=post-interrupt-flag-set\n");
                }
                if (x86_core_machine_memory_read(session->x86_core_machine, 0x0415u,
                        &post_manufacturing_error_flag,
                        sizeof(post_manufacturing_error_flag)) == LIB_STATUS_OK) {
                    printf("BOOT-PROBE=post-manufacturing-error-flag=%02X\n",
                        (unsigned int)post_manufacturing_error_flag);
                }
                printf("BOOT-PROBE=post-bl=%02X-post-flags=%04X\n",
                    (unsigned int)(current_cpu.ebx & 0xffu),
                    (unsigned int)(current_cpu.eflags & 0xffffu));
                {
                    x86_dma_signals dma = test_board_boot_dma_signals(session->board, 0u);
                    printf("BOOT-PROBE=post-dma-eligible=%02X-active=%u-enabled=%u\n",
                        (unsigned int)dma.requests, (unsigned int)dma.active_channel,
                        (unsigned int)dma.enabled);
                }
                printf("BOOT-PROBE=post-elapsed-ticks=%llu\n",
                    (unsigned long long)test_x86_nxvm_elapsed_ticks(session->x86_core_machine));
                printf("BOOT-PROBE=pit-waits-first=%llu-second=%llu-irq0=%llu\n",
                    (unsigned long long)trace.pit_wait_first_retires,
                    (unsigned long long)trace.pit_wait_second_retires,
                    (unsigned long long)trace.irq0_retires);
                printf("BOOT-PROBE=trace-cpu-retires=%llu\n",
                    (unsigned long long)trace.cpu_retires);
                printf("PIT:out0=%u:out1=%u\n",
                    (unsigned int)test_board_boot_pit_output(session->board, 0u),
                    (unsigned int)test_board_boot_pit_output(session->board, 1u));
                {
                    x86_ppi8255_pins pins = {0u, 0u};
                    lib_u64 next = 0u;
                    if (test_board_boot_ppi_output(session->board,
                            1u, &pins) == LIB_STATUS_OK) {
                        printf("BOOT-PROBE=xt-ppi-pb=%02X-drive=%02X\n",
                            (unsigned int)pins.latch, (unsigned int)pins.output_mask);
                    }
                    if (test_board_boot_xt_keyboard_event(session->board,
                            &next) == LIB_STATUS_OK) {
                        printf("BOOT-PROBE=xt-keyboard-next=%llu\n", (unsigned long long)next);
                    }
                }
                if (test_board_boot_xt_byte_ready(session->board))
                    printf("BOOT-PROBE=xt-keyboard-byte-ready\n");
                {
                    lib_u8 mask = 0u;
                    mask = test_board_boot_pic_mask(session->board);
                    printf("BOOT-PROBE=pic-imr=%02X\n", (unsigned int)mask);
                    if (mask == 0xffu) printf("BOOT-PROBE=pic-imr-ff\n");
                    else printf("BOOT-PROBE=pic-imr-not-ff\n");
                }
                if (post_memory_failure) printf("BOOT-PROBE=post-memory-failure\n");
                else if (post_keyboard_failure)
                    printf("BOOT-PROBE=post-keyboard-failure\n");
                else if (post_floppy_failure)
                    printf("BOOT-PROBE=post-floppy-failure\n");
                else printf("BOOT-PROBE=post-other-failure\n");
            } else {
                printf("BOOT-PROBE=running-no-display-progress\n");
            }
            if (executed_total < 16u) printf("BOOT-PROBE=retirement-under-16\n");
            else if (executed_total < 256u) printf("BOOT-PROBE=retirement-under-256\n");
            else printf("BOOT-PROBE=retirement-at-least-256\n");
            if (trace_enabled && trace.int15_calls != 0u) {
                printf("BOOT-PROBE=trace-int15-calls=%llu-last-ah=%02X\n",
                    (unsigned long long)trace.int15_calls,
                    (unsigned int)trace.last_int15_ah);
                printf("BOOT-PROBE=trace-int15-known-services=%02X\n",
                    (unsigned int)trace.int15_ah_seen);
            }
            if (trace_enabled && (trace.sgdt_calls != 0u || trace.sidt_calls != 0u)) {
                printf("BOOT-PROBE=trace-sgdt=%llu-sidt=%llu\n",
                    (unsigned long long)trace.sgdt_calls,
                    (unsigned long long)trace.sidt_calls);
            }
            if (trace_enabled && trace.pushf_calls != 0u) {
                printf("BOOT-PROBE=trace-pushf=%llu-last-high=%04X\n",
                    (unsigned long long)trace.pushf_calls,
                    (unsigned int)trace.last_pushf_high);
            }
            goto done;
        }
    }
    printf("BOOT-PROBE=wall-timeout-limit=%u\n", (unsigned int)wall_limit);
    if (trace_enabled) {
    (void)x86_core_machine_get_cpu_diagnostic(session->x86_core_machine, &diagnostic);
    printf("BOOT-PROBE=run-count=%llu-last-reason=%u-wait-advanced=%u\n",
        (unsigned long long)run_count, (unsigned int)last_reason,
        (unsigned int)last_wait_advanced);
    if (x86_core_machine_debug_capture_cpu_snapshot(session->x86_core_machine,
            X86_CORE_CPU_SNAPSHOT_CURRENT, &current_cpu) == LIB_STATUS_OK) {
        printf("BOOT-PROBE=last-detail=%08X-cs=%08X-ip=%08X\n",
            (unsigned int)last_detail,
            (unsigned int)current_cpu.cs.base,
            (unsigned int)current_cpu.eip);
    }
    printf("BOOT-PROBE=last-retired-pc=%05X\n",
        (unsigned int)trace.last_linear_pc);
    if (diagnostic.last_delivered_exception.valid) {
        printf("BOOT-PROBE=delivered-exceptions=%u-last-mask=%08X-last-code=%08X\n",
            (unsigned int)diagnostic.delivered_exception_count,
            (unsigned int)diagnostic.last_delivered_exception.exception_mask,
            (unsigned int)diagnostic.last_delivered_exception.exception_code);
        printf("BOOT-PROBE=first-exception-pc=%05X-last-exception-pc=%05X\n",
            (unsigned int)diagnostic.first_delivered_exception.point.linear_pc,
            (unsigned int)diagnostic.last_delivered_exception.point.linear_pc);
    }
        if (trace.reset_events != 0u) printf("BOOT-PROBE=trace-reset\n");
    if (trace.rom_memory_reads != 0u) printf("BOOT-PROBE=trace-rom-read\n");
    if (trace.xt_ppi_port_accesses != 0u) printf("BOOT-PROBE=trace-xt-ppi\n");
    if (trace.pic_port_accesses != 0u) printf("BOOT-PROBE=trace-pic\n");
    if (trace.pit_port_accesses != 0u) printf("BOOT-PROBE=trace-pit\n");
    if (trace.cga_port_accesses != 0u) printf("BOOT-PROBE=trace-cga-port\n");
    if (trace.cga_memory_writes != 0u) printf("BOOT-PROBE=trace-cga-memory\n");
    if (trace.fdc_port_accesses != 0u) printf("BOOT-PROBE=trace-fdc\n");
    if (trace.int15_calls != 0u) {
        printf("BOOT-PROBE=trace-int15-calls=%llu-last-ah=%02X\n",
            (unsigned long long)trace.int15_calls,
            (unsigned int)trace.last_int15_ah);
    }
    if (trace.fdc_port_accesses == 0u && trace.xt_ppi_port_accesses == 0u) {
        printf("BOOT-PROBE=wall-timeout-pre-fdc-no-xt-ppi\n");
    }
    else if (trace.fdc_port_accesses == 0u) {
        printf("BOOT-PROBE=wall-timeout-pre-fdc-after-xt-ppi\n");
    }
    else if (trace.xt_ppi_port_accesses == 0u) {
        printf("BOOT-PROBE=wall-timeout-fdc-without-xt-ppi\n");
    } else printf("BOOT-PROBE=wall-timeout-fdc-and-xt-ppi\n");
    }
done:
    if (session != LIB_NULL && session->x86_core_machine != LIB_NULL) {
        lib_u16 bda_equipment = 0u;
        lib_u8 low_memory_12 = 0u;
        lib_u16 bda_keyboard_head = 0u;
        lib_u16 bda_keyboard_tail = 0u;
        lib_u8 bda_wait_state[16] = {0};
        lib_u16 bda_memory_kib = 0u;
        lib_u16 stack_words[8] = {0};
        lib_u8 bda_post_status = 0u;
        lib_u8 bda_diskette_status = 0u;
        lib_u8 bda_motor_wait = 0u;
        lib_u8 bda_motor_status = 0u;
        lib_u16 int13_offset = 0u;
        lib_u16 int13_segment = 0u;
        lib_u16 int1e_offset = 0u;
        lib_u16 int1e_segment = 0u;
        lib_u16 irq6_offset = 0u;
        lib_u16 irq6_segment = 0u;
        lib_u16 int15_offset = 0u;
        lib_u16 int15_segment = 0u;
        lib_u8 int13_state[5] = {0u};
        lib_u8 next_instruction_bytes[8] = {0u};

        if (x86_core_machine_debug_capture_cpu_snapshot(session->x86_core_machine,
                X86_CORE_CPU_SNAPSHOT_CURRENT, &current_cpu) != LIB_STATUS_OK) {
            printf("BOOT-PROBE=final-cpu-snapshot-unavailable\n");
            exit_code = 1;
            goto cleanup;
        }
        lib_memory_set(&diagnostic, 0, sizeof(diagnostic));
        (void)x86_core_machine_get_cpu_diagnostic(session->x86_core_machine, &diagnostic);
        if (diagnostic.first_fault.valid) {
            const x86_core_cpu_execution_point *point =
                &diagnostic.first_fault.point;
            lib_u8 descriptor[8] = {0u};
            lib_u8 idt_descriptor[8] = {0u};
            const lib_u32 descriptor_linear =
                current_cpu.gdtr.base +
                (diagnostic.first_fault.exception_code & 0xfff8u);
            const lib_u32 idt_linear =
                current_cpu.idtr.base + 0x68u;

            printf("BOOT-PROBE=first-fault-mask=%08X-code=%08X-pc=%05X-bytes=%02X,%02X,%02X,%02X\n",
                (unsigned int)diagnostic.first_fault.exception_mask,
                (unsigned int)diagnostic.first_fault.exception_code,
                (unsigned int)point->linear_pc, (unsigned int)point->bytes[0u],
                (unsigned int)point->bytes[1u], (unsigned int)point->bytes[2u],
                (unsigned int)point->bytes[3u]);
            (void)x86_core_machine_memory_read(session->x86_core_machine, descriptor_linear,
                descriptor, sizeof(descriptor));
            (void)x86_core_machine_memory_read(session->x86_core_machine, idt_linear,
                idt_descriptor, sizeof(idt_descriptor));
            printf("BOOT-PROBE=first-fault-gdtr=%05X/%04X-selector=%04X-desc=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)current_cpu.gdtr.base,
                (unsigned int)current_cpu.gdtr.limit,
                (unsigned int)(diagnostic.first_fault.exception_code & 0xffffu),
                (unsigned int)descriptor[0u], (unsigned int)descriptor[1u],
                (unsigned int)descriptor[2u], (unsigned int)descriptor[3u],
                (unsigned int)descriptor[4u], (unsigned int)descriptor[5u],
                (unsigned int)descriptor[6u], (unsigned int)descriptor[7u]);
            printf("BOOT-PROBE=first-fault-idtr=%05X/%04X-vector13=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)current_cpu.idtr.base,
                (unsigned int)current_cpu.idtr.limit,
                (unsigned int)idt_descriptor[0u], (unsigned int)idt_descriptor[1u],
                (unsigned int)idt_descriptor[2u], (unsigned int)idt_descriptor[3u],
                (unsigned int)idt_descriptor[4u], (unsigned int)idt_descriptor[5u],
                (unsigned int)idt_descriptor[6u], (unsigned int)idt_descriptor[7u]);
            (void)x86_core_machine_memory_read(session->x86_core_machine,
                current_cpu.gdtr.base + 0x30u,
                descriptor, sizeof(descriptor));
            printf("BOOT-PROBE=debug-gdt-30=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)descriptor[0u], (unsigned int)descriptor[1u],
                (unsigned int)descriptor[2u], (unsigned int)descriptor[3u],
                (unsigned int)descriptor[4u], (unsigned int)descriptor[5u],
                (unsigned int)descriptor[6u], (unsigned int)descriptor[7u]);
            printf("BOOT-PROBE=ibm5170-gdt-writes=%llu-last=%05X/%02X\n",
                (unsigned long long)trace.ibm5170_gdt_writes,
                (unsigned int)trace.ibm5170_gdt_last_address,
                (unsigned int)trace.ibm5170_gdt_last_value);
            printf("BOOT-PROBE=ibm5170-rep-stos=entries:%llu-es:%04X/%05X-di:%04X-cx:%04X-ax:%04X\n",
                (unsigned long long)trace.ibm5170_rep_stos_entries,
                (unsigned int)trace.ibm5170_rep_stos_es,
                (unsigned int)trace.ibm5170_rep_stos_es_base,
                (unsigned int)trace.ibm5170_rep_stos_di,
                (unsigned int)trace.ibm5170_rep_stos_cx,
                (unsigned int)trace.ibm5170_rep_stos_ax);
        }
        if (diagnostic.last_delivered_exception.valid) {
            const x86_core_cpu_execution_point *point =
                &diagnostic.last_delivered_exception.point;

            printf("BOOT-PROBE=last-delivered-pc=%05X-bytes=%02X,%02X,%02X,%02X\n",
                (unsigned int)point->linear_pc, (unsigned int)point->bytes[0u],
                (unsigned int)point->bytes[1u], (unsigned int)point->bytes[2u],
                (unsigned int)point->bytes[3u]);
        }
        if (trace.model40_invalid_entry_observed) {
            const x86_core_cpu_execution_point *point =
                &trace.model40_invalid_entry_source;

            printf("BOOT-PROBE=model40-invalid-entry-source=%05X-bytes=%02X,%02X,%02X,%02X-ss=%04X-sp=%04X\n",
                (unsigned int)point->linear_pc, (unsigned int)point->bytes[0u],
                (unsigned int)point->bytes[1u], (unsigned int)point->bytes[2u],
                (unsigned int)point->bytes[3u], (unsigned int)trace.model40_invalid_entry_ss,
                (unsigned int)trace.model40_invalid_entry_sp);
        }
        if (trace.model40_int10_vector_write_observed) {
            lib_u64 entry;
            const lib_u64 count = trace.model40_int10_vector_write_count <
                VM_BYOB_MODEL40_INT10_VECTOR_HISTORY ?
                trace.model40_int10_vector_write_count :
                VM_BYOB_MODEL40_INT10_VECTOR_HISTORY;

            printf("BOOT-PROBE=model40-int10-vector-writer=%llu-%05X-cs=%04X-vector=%04X:%04X\n",
                (unsigned long long)trace.model40_int10_vector_write_count,
                (unsigned int)trace.model40_int10_vector_write_pc,
                (unsigned int)trace.model40_int10_vector_write_cs,
                (unsigned int)trace.model40_int10_vector_segment,
                (unsigned int)trace.model40_int10_vector_offset);
            for (entry = 0u; entry < count; ++entry) {
                const lib_size index = (lib_size)(
                    (trace.model40_int10_vector_write_count - count + entry) %
                    VM_BYOB_MODEL40_INT10_VECTOR_HISTORY);

                printf("BOOT-PROBE=model40-int10-vector-write-%05X-cs=%04X=%04X:%04X\n",
                    (unsigned int)trace.model40_int10_vector_history_pc[index],
                    (unsigned int)trace.model40_int10_vector_history_cs[index],
                    (unsigned int)trace.model40_int10_vector_history_segment[index],
                    (unsigned int)trace.model40_int10_vector_history_offset[index]);
            }
        }
        {
            lib_u16 int42_offset = 0u;
            lib_u16 int42_segment = 0u;
            lib_u64 entry;

            (void)x86_core_machine_memory_read(session->x86_core_machine, 0x0108u,
                &int42_offset, sizeof(int42_offset));
            (void)x86_core_machine_memory_read(session->x86_core_machine, 0x010au,
                &int42_segment, sizeof(int42_segment));
            printf("BOOT-PROBE=model40-int42-vector=%04X:%04X\n",
                (unsigned int)int42_segment, (unsigned int)int42_offset);
            for (entry = 0u; entry < trace.model40_int42_vector_write_count &&
                    entry < VM_BYOB_MODEL40_INT10_VECTOR_HISTORY; ++entry) {
                printf("BOOT-PROBE=model40-int42-vector-write-%05X=%04X:%04X\n",
                    (unsigned int)trace.model40_int42_vector_write_pc[entry],
                    (unsigned int)trace.model40_int42_vector_history_segment[entry],
                    (unsigned int)trace.model40_int42_vector_history_offset[entry]);
            }
        }
        if (trace.model40_int10_entry_count != 0u) {
            printf("BOOT-PROBE=model40-int10-entry=%llu-predecessor=%05X-ss=%04X-sp=%04X\n",
                (unsigned long long)trace.model40_int10_entry_count,
                (unsigned int)trace.model40_int10_entry_predecessor,
                (unsigned int)trace.model40_int10_entry_ss,
                (unsigned int)trace.model40_int10_entry_sp);
        }
        if (trace.model40_int10_iret_frame_observed) {
            printf("BOOT-PROBE=model40-int10-iret-frame=%llu-pc:%05X-cs-default-32:%u-ss:%04X-base:%08X-limit:%08X-big:%u-esp:%08X-words:%04X,%04X,%04X,%04X\n",
                (unsigned long long)trace.model40_int10_iret_frame_count,
                (unsigned int)trace.model40_int10_iret_frame_pc,
                (unsigned int)trace.model40_int10_iret_cs_default_32,
                (unsigned int)trace.model40_int10_iret_ss,
                (unsigned int)trace.model40_int10_iret_ss_base,
                (unsigned int)trace.model40_int10_iret_ss_limit,
                (unsigned int)trace.model40_int10_iret_ss_big,
                (unsigned int)trace.model40_int10_iret_esp,
                (unsigned int)trace.model40_int10_iret_words[0u],
                (unsigned int)trace.model40_int10_iret_words[1u],
                (unsigned int)trace.model40_int10_iret_words[2u],
                (unsigned int)trace.model40_int10_iret_words[3u]);
        }
        if (trace.model40_bios_iret_frame_observed) {
            printf("BOOT-PROBE=model40-bios-iret-frame=ss:%04X-sp:%04X-words:%04X,%04X,%04X,%04X\n",
                (unsigned int)trace.model40_bios_iret_ss,
                (unsigned int)trace.model40_bios_iret_sp,
                (unsigned int)trace.model40_bios_iret_words[0u],
                (unsigned int)trace.model40_bios_iret_words[1u],
                (unsigned int)trace.model40_bios_iret_words[2u],
                (unsigned int)trace.model40_bios_iret_words[3u]);
        }
        printf("BOOT-PROBE=model40-video-rom-entries=%llu-first=%05X\n",
            (unsigned long long)trace.model40_video_rom_entries,
            (unsigned int)trace.model40_video_rom_first_pc);
        printf("BOOT-PROBE=model40-video-special=3C2:%llu/%02X-3C6:%llu/%02X-7C6:%llu/%02X-BC6:%llu/%02X-FC6:%llu/%02X\n",
            (unsigned long long)trace.model40_video_special_accesses[0u],
            (unsigned int)trace.model40_video_special_last_values[0u],
            (unsigned long long)trace.model40_video_special_accesses[1u],
            (unsigned int)trace.model40_video_special_last_values[1u],
            (unsigned long long)trace.model40_video_special_accesses[2u],
            (unsigned int)trace.model40_video_special_last_values[2u],
            (unsigned long long)trace.model40_video_special_accesses[3u],
            (unsigned int)trace.model40_video_special_last_values[3u],
            (unsigned long long)trace.model40_video_special_accesses[4u],
            (unsigned int)trace.model40_video_special_last_values[4u]);
        printf("BOOT-PROBE=model40-video-error-port-84=%llu/%02X-at-%05X\n",
            (unsigned long long)trace.model40_video_error_writes,
            (unsigned int)trace.model40_video_error_last_value,
            (unsigned int)trace.model40_video_error_last_pc);
        if (trace.model40_video_pit_samples != 0u) {
            const lib_size count = trace.model40_video_pit_samples <
                VM_BYOB_MODEL40_VIDEO_PIT_HISTORY ?
                (lib_size)trace.model40_video_pit_samples :
                VM_BYOB_MODEL40_VIDEO_PIT_HISTORY;
            const lib_u64 first = trace.model40_video_pit_samples - count;
            lib_size index;

            for (index = 0u; index < count; ++index) {
                const lib_size slot = (lib_size)((first + index) %
                    VM_BYOB_MODEL40_VIDEO_PIT_HISTORY);

                printf("BOOT-PROBE=model40-video-pit-%u=%04X\n",
                    (unsigned int)index,
                    (unsigned int)trace.model40_video_pit_history[slot]);
            }
        }
        if (trace.board != LIB_NULL && trace.board->shared_vadp != LIB_NULL &&
            trace.board->shared_vadp->chip != LIB_NULL) {
            const x86_video_data *video = &trace.board->shared_vadp->chip->data;

            printf("BOOT-PROBE=model40-video-state=phase:%llu-seq:%02X/%02X-graphics:%02X/%02X-attribute:%02X/%02X-crtc:"
                "%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned long long)video->raster_phase, (unsigned int)video->sequencer[0u],
                (unsigned int)video->sequencer[1u], (unsigned int)video->graphics[5u],
                (unsigned int)video->graphics[6u], (unsigned int)video->attribute[16u],
                (unsigned int)video->attribute[18u], (unsigned int)video->crtc[0u],
                (unsigned int)video->crtc[1u], (unsigned int)video->crtc[2u],
                (unsigned int)video->crtc[3u], (unsigned int)video->crtc[4u],
                (unsigned int)video->crtc[5u], (unsigned int)video->crtc[6u],
                (unsigned int)video->crtc[7u], (unsigned int)video->crtc[8u],
                (unsigned int)video->crtc[9u], (unsigned int)video->crtc[10u],
                (unsigned int)video->crtc[11u], (unsigned int)video->crtc[12u],
                (unsigned int)video->crtc[13u], (unsigned int)video->crtc[14u],
                (unsigned int)video->crtc[15u], (unsigned int)video->crtc[16u],
                (unsigned int)video->crtc[17u], (unsigned int)video->crtc[18u],
                (unsigned int)video->crtc[19u], (unsigned int)video->crtc[20u],
                (unsigned int)video->crtc[21u], (unsigned int)video->crtc[22u],
                (unsigned int)video->crtc[23u], (unsigned int)video->crtc[24u]);
        }
        {
            lib_u64 entry;
            const lib_u64 count = trace.model40_video_special_history_count <
                VM_BYOB_MODEL40_VIDEO_SPECIAL_HISTORY ?
                trace.model40_video_special_history_count :
                VM_BYOB_MODEL40_VIDEO_SPECIAL_HISTORY;

            for (entry = 0u; entry < count; ++entry) {
                const lib_size index = (lib_size)(
                    (trace.model40_video_special_history_count - count + entry) %
                    VM_BYOB_MODEL40_VIDEO_SPECIAL_HISTORY);
                const vm_byob_fdc_port_event *record =
                    &trace.model40_video_special_history[index];

                printf("BOOT-PROBE=model40-video-special-port-%05X-%c-%04X-%02X\n",
                    (unsigned int)record->linear_pc, record->write ? 'w' : 'r',
                    (unsigned int)record->port, (unsigned int)record->value);
            }
        }
        if (trace.model40_video_port_accesses != 0u) {
            lib_u64 entry;
            const lib_u64 count = trace.model40_video_port_accesses <
                VM_BYOB_MODEL40_VIDEO_PORT_HISTORY ? trace.model40_video_port_accesses :
                VM_BYOB_MODEL40_VIDEO_PORT_HISTORY;

            for (entry = 0u; entry < count; ++entry) {
                const lib_size index = (lib_size)((trace.model40_video_port_accesses -
                    count + entry) % VM_BYOB_MODEL40_VIDEO_PORT_HISTORY);
                const vm_byob_fdc_port_event *record =
                    &trace.model40_video_port_history[index];

                printf("BOOT-PROBE=model40-video-port-%05X-%c-%04X-%02X-phase:%u\n",
                    (unsigned int)record->linear_pc, record->write ? 'w' : 'r',
                    (unsigned int)record->port, (unsigned int)record->value,
                    (unsigned int)trace.model40_video_port_phases[index]);
            }
        }
        if (diagnostic.first_delivered_exception.valid) {
            const x86_core_cpu_execution_point *point =
                &diagnostic.first_delivered_exception.point;

            printf("BOOT-PROBE=first-delivered-pc=%05X-bytes=%02X,%02X,%02X,%02X\n",
                (unsigned int)point->linear_pc, (unsigned int)point->bytes[0u],
                (unsigned int)point->bytes[1u], (unsigned int)point->bytes[2u],
                (unsigned int)point->bytes[3u]);
        }
        if (trace.int6_vector_write_mask != 0u) {
            printf("BOOT-PROBE=int6-vector-write-mask=%02X-bytes=%02X,%02X,%02X,%02X\n",
                (unsigned int)trace.int6_vector_write_mask,
                (unsigned int)trace.int6_vector_write_bytes[0u],
                (unsigned int)trace.int6_vector_write_bytes[1u],
                (unsigned int)trace.int6_vector_write_bytes[2u],
                (unsigned int)trace.int6_vector_write_bytes[3u]);
        }
        if (trace.int6_pre_fault_snapshot_valid) {
            printf("BOOT-PROBE=int6-vector-before-66-prefix=%04X:%04X\n",
                (unsigned int)trace.int6_pre_fault_segment,
                (unsigned int)trace.int6_pre_fault_offset);
        }
        if (trace.near_ud_count != 0u) {
            lib_u64 count = trace.near_ud_count;
            lib_u64 index;

            if (count > VM_BYOB_NEAR_UD_HISTORY) count = VM_BYOB_NEAR_UD_HISTORY;
            for (index = 0u; index < count; ++index) {
                const lib_u8 history_index = (lib_u8)(
                    (trace.near_ud_count - count + index) % VM_BYOB_NEAR_UD_HISTORY);
                const x86_core_cpu_execution_point *point =
                    &trace.near_ud_history[history_index];

                printf("BOOT-PROBE=pre-ud-%u-pc=%05X-bytes=%02X,%02X,%02X,%02X-flags=%08X-eax=%08X-ebx=%08X\n",
                    (unsigned int)index, (unsigned int)point->linear_pc,
                    (unsigned int)point->bytes[0u], (unsigned int)point->bytes[1u],
                    (unsigned int)point->bytes[2u], (unsigned int)point->bytes[3u],
                    (unsigned int)trace.near_ud_eflags[history_index],
                    (unsigned int)trace.near_ud_eax[history_index],
                    (unsigned int)trace.near_ud_ebx[history_index]);
            }
        }
        if (trace.real_286_high_flags_observed) {
            printf("BOOT-PROBE=real-286-high-flags-pc=%05X-flags=%08X\n",
                (unsigned int)trace.real_286_high_flags_point.linear_pc,
                (unsigned int)trace.real_286_high_flags_value);
        }
        if (trace.int15_calls != 0u) {
            printf("BOOT-PROBE=int15-calls=%llu-services=%02X-last-ah=%02X\n",
                (unsigned long long)trace.int15_calls,
                (unsigned int)trace.int15_ah_seen,
                (unsigned int)trace.last_int15_ah);
        }
        printf("BOOT-PROBE=final-executed=%llu-trace-retires=%llu-runs=%llu-last-reason=%u\n",
            (unsigned long long)executed_total,
            (unsigned long long)trace.cpu_retires,
            (unsigned long long)run_count, (unsigned int)last_reason);
        printf("BOOT-PROBE=final-pc=%05X-elapsed=%llu\n",
            (unsigned int)linear_pc,
            (unsigned long long)test_x86_nxvm_elapsed_ticks(session->x86_core_machine));
        if (x86_core_machine_memory_read(session->x86_core_machine, linear_pc,
                next_instruction_bytes, sizeof(next_instruction_bytes)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=next-bytes=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)next_instruction_bytes[0u],
                (unsigned int)next_instruction_bytes[1u],
                (unsigned int)next_instruction_bytes[2u],
                (unsigned int)next_instruction_bytes[3u],
                (unsigned int)next_instruction_bytes[4u],
                (unsigned int)next_instruction_bytes[5u],
                (unsigned int)next_instruction_bytes[6u],
                (unsigned int)next_instruction_bytes[7u]);
        }
        printf("BOOT-PROBE=final-cx=%04X-dx=%04X-di=%04X-ds=%04X-es=%04X-ax=%04X-bp=%04X\n",
            (unsigned int)(current_cpu.ecx & 0xffffu),
            (unsigned int)(current_cpu.edx & 0xffffu),
            (unsigned int)(current_cpu.edi & 0xffffu),
            (unsigned int)current_cpu.ds.selector,
            (unsigned int)current_cpu.es.selector,
            (unsigned int)(current_cpu.eax & 0xffffu),
            (unsigned int)(current_cpu.ebp & 0xffffu));
        printf("PIT:out0=%u:out1=%u\n",
            (unsigned int)test_board_boot_pit_output(session->board, 0u),
            (unsigned int)test_board_boot_pit_output(session->board, 1u));
        x86_fdc_observation fdc_observation;
        if (test_board_fdc_capture(session->board, &fdc_observation) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=fdc-phase=%u-dor=%02X-msr=%02X-st=%02X/%02X/%02X-reset=%u/%u-seek=%u-cylinder=%u\n",
                (unsigned int)fdc_observation.phase,
                (unsigned int)test_board_boot_fdc_dor(session->board),
                (unsigned int)fdc_observation.msr,
                (unsigned int)fdc_observation.st0,
                (unsigned int)fdc_observation.st1,
                (unsigned int)fdc_observation.st2,
                (unsigned int)fdc_observation.reset_pending,
                (unsigned int)fdc_observation.reset_sense_mask,
                (unsigned int)fdc_observation.seek_result_count,
                (unsigned int)fdc_observation.cylinder);
            printf("BOOT-PROBE=fdc-result=%02X-length=%u-index=%u-st3=%02X\n",
                (unsigned int)fdc_observation.result[0u],
                (unsigned int)fdc_observation.result_length,
                (unsigned int)fdc_observation.result_index,
                (unsigned int)fdc_observation.st3);
        }
        printf("BOOT-PROBE=last-fdc-command=%02X-phase=%u-st=%02X/%02X/%02X\n",
            (unsigned int)last_fdc_command, (unsigned int)last_fdc_phase,
            (unsigned int)last_fdc_result[0u], (unsigned int)last_fdc_result[1u],
            (unsigned int)last_fdc_result[2u]);
        printf("BOOT-PROBE=last-fdc-bytes=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
            (unsigned int)last_fdc_bytes[0u], (unsigned int)last_fdc_bytes[1u],
            (unsigned int)last_fdc_bytes[2u], (unsigned int)last_fdc_bytes[3u],
            (unsigned int)last_fdc_bytes[4u], (unsigned int)last_fdc_bytes[5u],
            (unsigned int)last_fdc_bytes[6u], (unsigned int)last_fdc_bytes[7u],
            (unsigned int)last_fdc_bytes[8u]);
        printf("BOOT-PROBE=last-fdc-remaining=%u-dma-eligible=%02X-active=%u-enabled=%u\n",
            (unsigned int)last_fdc_remaining, (unsigned int)last_dma.requests,
            (unsigned int)last_dma.active_channel, (unsigned int)last_dma.enabled);
        printf("BOOT-PROBE=fdc-terminals=%llu-failed=%llu-last=%02X/%u/%02X,%02X,%02X\n",
            (unsigned long long)trace.fdc_terminal_count,
            (unsigned long long)trace.fdc_failed_terminal_count,
            (unsigned int)trace.last_fdc_terminal.command,
            (unsigned int)trace.last_fdc_terminal.drive,
            (unsigned int)trace.last_fdc_terminal.result[0u],
            (unsigned int)trace.last_fdc_terminal.result[1u],
            (unsigned int)trace.last_fdc_terminal.result[2u]);
        printf("BOOT-PROBE=model40-resume=%llu-resume-predecessor=%05X-resume-ax=%04X-post-setup=%llu-post-predecessor=%05X-video-clear=%llu-delay=%llu-delay-predecessor=%05X\n",
            (unsigned long long)trace.model40_resume_entries,
            (unsigned int)trace.model40_resume_predecessor,
            (unsigned int)trace.model40_resume_ax,
            (unsigned long long)trace.model40_post_setup_entries,
            (unsigned int)trace.model40_post_setup_predecessor,
            (unsigned long long)trace.model40_video_clear_entries,
            (unsigned long long)trace.model40_video_delay_entries,
            (unsigned int)trace.model40_video_delay_predecessor);
        mydeskpro386_d4_platform_observation d4 = {0};
        (void)model40_profile_d4_observe(session, &d4);
        printf("BOOT-PROBE=model40-d4-control=%02X-ram-setup=%04X\n",
            (unsigned int)d4.memory_control,
            (unsigned int)d4.memory_ram_setup);
        printf("BOOT-PROBE=model40-reset-vector-target=%llu-predecessor=%05X\n",
            (unsigned long long)trace.model40_reset_vector_target_entries,
            (unsigned int)trace.model40_reset_vector_target_predecessor);
        printf("BOOT-PROBE=model40-post-latch-writes=%llu-last=%05X-%02X\n",
            (unsigned long long)trace.model40_post_latch_writes,
            (unsigned int)trace.model40_post_latch_last_pc,
            (unsigned int)trace.model40_post_latch_last_value);
        printf("BOOT-PROBE=model40-post-latch-paths=FD41D:%llu/%05X-FD434:%llu/%05X-FD44C:%llu/%05X-FD461:%llu/%05X-FD49E:%llu/%05X\n",
            (unsigned long long)trace.model40_post_latch_path_entries[0u],
            (unsigned int)trace.model40_post_latch_path_predecessors[0u],
            (unsigned long long)trace.model40_post_latch_path_entries[1u],
            (unsigned int)trace.model40_post_latch_path_predecessors[1u],
            (unsigned long long)trace.model40_post_latch_path_entries[2u],
            (unsigned int)trace.model40_post_latch_path_predecessors[2u],
            (unsigned long long)trace.model40_post_latch_path_entries[3u],
            (unsigned int)trace.model40_post_latch_path_predecessors[3u],
            (unsigned long long)trace.model40_post_latch_path_entries[4u],
            (unsigned int)trace.model40_post_latch_path_predecessors[4u]);
        printf("BOOT-PROBE=model40-resume-prompt=%llu/%05X-wait=%llu/%05X\n",
            (unsigned long long)trace.model40_resume_prompt_entries,
            (unsigned int)trace.model40_resume_prompt_predecessor,
            (unsigned long long)trace.model40_resume_wait_entries,
            (unsigned int)trace.model40_resume_wait_predecessor);
        printf("BOOT-PROBE=model40-post-status-helper=%llu/%05X-value=%02X\n",
            (unsigned long long)trace.model40_post_status_helper_entries,
            (unsigned int)trace.model40_post_status_helper_predecessor,
            (unsigned int)trace.model40_post_status_value);
        printf("BOOT-PROBE=model40-memory-address-error=%llu/%05X-ds=%04X/%08X-status=%04X\n",
            (unsigned long long)trace.model40_memory_address_error_entries,
            (unsigned int)trace.model40_memory_address_error_predecessor,
            (unsigned int)trace.model40_memory_address_error_ds,
            (unsigned int)trace.model40_memory_address_error_ds_base,
            (unsigned int)trace.model40_memory_address_error_status);
        printf("BOOT-PROBE=model40-memory-address-test=%llu-flags=%08X-status=%04X\n",
            (unsigned long long)trace.model40_memory_address_test_entries,
            (unsigned int)trace.model40_memory_address_test_eflags,
            (unsigned int)trace.model40_memory_address_test_status);
        printf("BOOT-PROBE=model40-memory-pattern=%llu-es=%04X/%08X-after=%08X-eax=%08X-edi=%08X-value=%04X\n",
            (unsigned long long)trace.model40_memory_pattern_entries,
            (unsigned int)trace.model40_memory_pattern_es_selector,
            (unsigned int)trace.model40_memory_pattern_es_base,
            (unsigned int)trace.model40_memory_pattern_after_es_base,
            (unsigned int)trace.model40_memory_pattern_after_eax,
            (unsigned int)trace.model40_memory_pattern_after_edi,
            (unsigned int)trace.model40_memory_pattern_after_value);
        printf("BOOT-PROBE=model40-ram-post=entry:%llu-return:%llu-failure:%llu\n",
            (unsigned long long)trace.model40_ram_post_entries,
            (unsigned long long)trace.model40_ram_post_returns,
            (unsigned long long)trace.model40_ram_post_failures);
        if (trace.model40_memory_pattern_entries != 0u ||
            trace.model40_memory_compare_failures != 0u) {
            lib_size index;

            printf("BOOT-PROBE=model40-memory-bases=");
            for (index = 0u; index < VM_BYOB_MODEL40_MEMORY_BASE_HISTORY; ++index)
                printf("%08X/%08X%s",
                    (unsigned int)trace.model40_memory_pattern_bases[index],
                    (unsigned int)trace.model40_memory_compare_bases[index],
                    index + 1u == VM_BYOB_MODEL40_MEMORY_BASE_HISTORY ? "\n" : ",");
        }
        printf("BOOT-PROBE=model40-memory-1e-writes=%llu-pc=%05X-value=%02X\n",
            (unsigned long long)trace.model40_memory_1e_writes,
            (unsigned int)trace.model40_memory_1e_last_pc,
            (unsigned int)trace.model40_memory_1e_last_value);
    printf("BOOT-PROBE=model40-memory-high-write-cycles=%llu-first=%05X/%02X-last=%05X/%05X/%02X\n",
            (unsigned long long)trace.model40_memory_high_writes,
            (unsigned int)trace.model40_memory_high_first_address,
            (unsigned int)trace.model40_memory_high_first_value,
            (unsigned int)trace.model40_memory_high_last_address,
            (unsigned int)trace.model40_memory_high_last_pc,
            (unsigned int)trace.model40_memory_high_last_value);
        printf("BOOT-PROBE=model40-memory-b-window-writes=%llu-first=%05X-last=%05X-at-mismatch=%llu/%05X\n",
            (unsigned long long)trace.model40_memory_b_window_writes,
            (unsigned int)trace.model40_memory_b_window_first_pc,
            (unsigned int)trace.model40_memory_b_window_last_pc,
            (unsigned long long)trace.model40_memory_b_window_writes_at_mismatch,
            (unsigned int)trace.model40_memory_b_window_last_pc_at_mismatch);
        printf("BOOT-PROBE=model40-memory-b-first-word-writes=%llu-last=%05X/%04X-retirements=%llu-video-disabled=%u-gdc6=%02X-seq0=%02X\n",
            (unsigned long long)trace.model40_memory_b_first_word_writes,
            (unsigned int)trace.model40_memory_b_first_word_last_pc,
            (unsigned int)trace.model40_memory_b_first_word_last_value,
            (unsigned long long)trace.model40_memory_b_first_word_retirements,
            (unsigned int)trace.model40_memory_b_first_word_video_memory_disabled,
            (unsigned int)trace.model40_memory_b_first_word_graphics_6,
            (unsigned int)trace.model40_memory_b_first_word_sequencer_0);
        printf("BOOT-PROBE=model40-memory-fb-page-writes=%llu-first=%05X-last=%05X\n",
            (unsigned long long)trace.model40_memory_fb_page_writes,
            (unsigned int)trace.model40_memory_fb_page_first_pc,
            (unsigned int)trace.model40_memory_fb_page_last_pc);
        printf("BOOT-PROBE=model40-memory-fb-first-word-writes=%llu-last=%05X/%04X-retirements=%llu\n",
            (unsigned long long)trace.model40_memory_fb_first_word_writes,
            (unsigned int)trace.model40_memory_fb_first_word_last_pc,
            (unsigned int)trace.model40_memory_fb_first_word_last_value,
            (unsigned long long)trace.model40_memory_fb_first_word_retirements);
        {
            const lib_size count = trace.model40_es_change_count <
                VM_BYOB_MODEL40_ES_HISTORY ?
                (lib_size)trace.model40_es_change_count : VM_BYOB_MODEL40_ES_HISTORY;
            const lib_size first = trace.model40_es_change_count > count ?
                (lib_size)(trace.model40_es_change_count % VM_BYOB_MODEL40_ES_HISTORY) : 0u;
            lib_size index;

            for (index = 0u; index < count; ++index) {
                const lib_size slot = (first + index) % VM_BYOB_MODEL40_ES_HISTORY;

                printf("BOOT-PROBE=model40-es-change-%u=%05X-%04X/%08X-cr0=%08X\n",
                    (unsigned int)index,
                    (unsigned int)trace.model40_es_change_pcs[slot],
                    (unsigned int)trace.model40_es_change_selectors[slot],
                    (unsigned int)trace.model40_es_change_bases[slot],
                    (unsigned int)trace.model40_es_change_cr0[slot]);
            }
        }
        printf("BOOT-PROBE=model40-memory-pattern-writes=%llu-first=%05X-last=%05X\n",
            (unsigned long long)trace.model40_memory_pattern_write_count,
            (unsigned int)trace.model40_memory_pattern_write_first_address,
            (unsigned int)trace.model40_memory_pattern_write_last_address);
        printf("BOOT-PROBE=model40-memory-compare-failures=%llu-branches=%llu-eax=%08X-edi=%08X-es=%04X/%08X-cr0=%08X-gdtr=%08X/%08X-desc=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X-value=%04X\n",
            (unsigned long long)trace.model40_memory_compare_failures,
            (unsigned long long)trace.model40_memory_compare_branch_taken,
            (unsigned int)trace.model40_memory_compare_eax,
            (unsigned int)trace.model40_memory_compare_edi,
            (unsigned int)trace.model40_memory_compare_es_selector,
            (unsigned int)trace.model40_memory_compare_es_base,
            (unsigned int)trace.model40_memory_compare_cr0,
            (unsigned int)trace.model40_memory_compare_gdtr_base,
            (unsigned int)trace.model40_memory_compare_gdtr_limit,
            (unsigned int)trace.model40_memory_compare_descriptor[0u],
            (unsigned int)trace.model40_memory_compare_descriptor[1u],
            (unsigned int)trace.model40_memory_compare_descriptor[2u],
            (unsigned int)trace.model40_memory_compare_descriptor[3u],
            (unsigned int)trace.model40_memory_compare_descriptor[4u],
            (unsigned int)trace.model40_memory_compare_descriptor[5u],
            (unsigned int)trace.model40_memory_compare_descriptor[6u],
            (unsigned int)trace.model40_memory_compare_descriptor[7u],
            (unsigned int)trace.model40_memory_compare_value);
        printf("BOOT-PROBE=model40-memory-address-failures=%llu-ds=%04X-si=%04X-eax=%08X-ebx=%08X-ebp=%08X-flags=%08X\n",
            (unsigned long long)trace.model40_memory_address_failures,
            (unsigned int)trace.model40_memory_address_failure_ds,
            (unsigned int)trace.model40_memory_address_failure_si,
            (unsigned int)trace.model40_memory_address_failure_eax,
            (unsigned int)trace.model40_memory_address_failure_ebx,
            (unsigned int)trace.model40_memory_address_failure_ebp,
            (unsigned int)trace.model40_memory_address_failure_eflags);
        printf("BOOT-PROBE=model40-memory-scas=%llu-ax=%04X-di=%04X-es=%04X/%08X-flags=%08X\n",
            (unsigned long long)trace.model40_memory_scas_entries,
            (unsigned int)trace.model40_memory_scas_ax,
            (unsigned int)trace.model40_memory_scas_di,
            (unsigned int)trace.model40_memory_scas_es,
            (unsigned int)trace.model40_memory_scas_es_base,
            (unsigned int)trace.model40_memory_scas_eflags);
        printf("BOOT-PROBE=model40-memory-mismatch=%llu-ax=%04X-di=%04X-es=%04X/%08X-value=%04X\n",
            (unsigned long long)trace.model40_memory_mismatch_entries,
            (unsigned int)trace.model40_memory_mismatch_ax,
            (unsigned int)trace.model40_memory_mismatch_di,
            (unsigned int)trace.model40_memory_mismatch_es,
            (unsigned int)trace.model40_memory_mismatch_es_base,
            (unsigned int)trace.model40_memory_mismatch_value);
        printf("BOOT-PROBE=model40-memory-test-return=%llu-ax=%04X\n",
            (unsigned long long)trace.model40_memory_test_return_entries,
            (unsigned int)trace.model40_memory_test_return_ax);
        printf("BOOT-PROBE=model40-memory-test-entry=%llu-dx=%04X-ax=%04X\n",
            (unsigned long long)trace.model40_memory_test_entries,
            (unsigned int)trace.model40_memory_test_dx,
            (unsigned int)trace.model40_memory_test_ax_entry);
        printf("BOOT-PROBE=model40-memory-status-test=ax=%04X-mismatches=%llu-expected=%04X-actual=%04X-offset=%04X-es=%04X/%08X-cr0=%08X-gdtr=%08X/%04X-desc=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X-video-disabled=%u-gdc6=%02X-seq0=%02X\n",
            (unsigned int)trace.model40_memory_status_test_ax_entry,
            (unsigned long long)trace.model40_memory_status_test_mismatches,
            (unsigned int)trace.model40_memory_status_test_expected,
            (unsigned int)trace.model40_memory_status_test_actual,
            (unsigned int)trace.model40_memory_status_test_offset,
            (unsigned int)trace.model40_memory_status_test_es,
            (unsigned int)trace.model40_memory_status_test_es_base,
            (unsigned int)trace.model40_memory_status_test_cr0,
            (unsigned int)trace.model40_memory_status_test_gdtr_base,
            (unsigned int)trace.model40_memory_status_test_gdtr_limit,
            (unsigned int)trace.model40_memory_status_test_descriptor[0u],
            (unsigned int)trace.model40_memory_status_test_descriptor[1u],
            (unsigned int)trace.model40_memory_status_test_descriptor[2u],
            (unsigned int)trace.model40_memory_status_test_descriptor[3u],
            (unsigned int)trace.model40_memory_status_test_descriptor[4u],
            (unsigned int)trace.model40_memory_status_test_descriptor[5u],
            (unsigned int)trace.model40_memory_status_test_descriptor[6u],
            (unsigned int)trace.model40_memory_status_test_descriptor[7u],
            (unsigned int)trace.model40_memory_status_test_video_memory_disabled,
            (unsigned int)trace.model40_memory_status_test_graphics_6,
            (unsigned int)trace.model40_memory_status_test_sequencer_0);
        printf("BOOT-PROBE=model40-memory-status-high-b=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X-writes=%llu/%05X/%05X\n",
            (unsigned int)trace.model40_memory_status_test_high_b_page[0u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[1u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[2u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[3u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[4u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[5u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[6u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[7u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[8u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[9u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[10u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[11u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[12u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[13u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[14u],
            (unsigned int)trace.model40_memory_status_test_high_b_page[15u],
            (unsigned long long)trace.model40_memory_high_b_page_writes,
            (unsigned int)trace.model40_memory_high_b_page_first_pc,
            (unsigned int)trace.model40_memory_high_b_page_last_pc);
        printf("BOOT-PROBE=model40-memory-pattern-producer=entries:%llu-high-b-writes:%llu\n",
            (unsigned long long)trace.model40_memory_pattern_producer_entries,
            (unsigned long long)trace.model40_memory_pattern_producer_high_b_writes);
        {
            const lib_size count = trace.model40_memory_high_b_page_writes <
                VM_BYOB_MODEL40_HIGH_B_WRITE_HISTORY ?
                (lib_size)trace.model40_memory_high_b_page_writes :
                VM_BYOB_MODEL40_HIGH_B_WRITE_HISTORY;
            lib_size index;

            for (index = 0u; index < count; ++index) {
                printf("BOOT-PROBE=model40-high-b-write-%u=%05X-producer=%u-page=%02X,%02X,%02X,%02X\n",
                    (unsigned int)index,
                    (unsigned int)trace.model40_memory_high_b_write_pcs[index],
                    (unsigned int)trace.model40_memory_high_b_write_producer[index],
                    (unsigned int)trace.model40_memory_high_b_write_pages[index][0u],
                    (unsigned int)trace.model40_memory_high_b_write_pages[index][1u],
                    (unsigned int)trace.model40_memory_high_b_write_pages[index][2u],
                    (unsigned int)trace.model40_memory_high_b_write_pages[index][3u]);
            }
        }
        printf("BOOT-PROBE=model40-post-status-58-writes=%llu-last=%05X-value=%04X\n",
            (unsigned long long)trace.model40_post_status_58_writes,
            (unsigned int)trace.model40_post_status_58_last_pc,
            (unsigned int)trace.model40_post_status_58_last_value);
        printf("BOOT-PROBE=model40-post-status-58-observer=%llu-last=%05X-value=%02X\n",
            (unsigned long long)trace.model40_post_status_58_observer_writes,
            (unsigned int)trace.model40_post_status_58_observer_last_pc,
            (unsigned int)trace.model40_post_status_58_observer_last_value);
        printf("BOOT-PROBE=model40-post-private-status=%llu-last=%05X-value=%04X\n",
            (unsigned long long)trace.model40_post_private_status_writes,
            (unsigned int)trace.model40_post_private_status_last_pc,
            (unsigned int)trace.model40_post_private_status_last_value);
        {
            const lib_size count = trace.model40_post_private_status_writes <
                VM_BYOB_MODEL40_POST_PRIVATE_STATUS_HISTORY ?
                (lib_size)trace.model40_post_private_status_writes :
                VM_BYOB_MODEL40_POST_PRIVATE_STATUS_HISTORY;
            lib_size index;

            for (index = 0u; index < count; ++index) {
                printf("BOOT-PROBE=model40-post-private-status-write-%u=%05X/%04X\n",
                    (unsigned int)index,
                    (unsigned int)trace.model40_post_private_status_pcs[index],
                    (unsigned int)trace.model40_post_private_status_values[index]);
            }
        }
        {
            const lib_size count = trace.model40_post_status_58_observer_writes <
                VM_BYOB_MODEL40_POST_STATUS_58_HISTORY ?
                (lib_size)trace.model40_post_status_58_observer_writes :
                VM_BYOB_MODEL40_POST_STATUS_58_HISTORY;
            lib_size index;

            for (index = 0u; index < count; ++index) {
                printf("BOOT-PROBE=model40-post-status-58-write-%u=%05X/%02X\n",
                    (unsigned int)index,
                    (unsigned int)trace.model40_post_status_58_observer_pcs[index],
                    (unsigned int)trace.model40_post_status_58_observer_values[index]);
            }
        }
        printf("BOOT-PROBE=model40-port61-reads=%llu-refresh-low=%llu-wait-low=%llu-last=%05X/%02X\n",
            (unsigned long long)trace.model40_port61_reads,
            (unsigned long long)trace.model40_port61_refresh_low_reads,
            (unsigned long long)trace.model40_port61_refresh_low_wait_reads,
            (unsigned int)trace.model40_port61_last_pc,
            (unsigned int)trace.model40_port61_last_value);
        printf("BOOT-PROBE=ibm5170-refresh-test=reads:%llu-low:%llu-in-ticks:%llu-test-ticks:%llu-loop-ticks:%llu-loop-taken:%llu-loop-not-taken:%llu-count:%04X-valid:%u-error:%llu\n",
            (unsigned long long)trace.ibm5170_refresh_diagnostic_reads,
            (unsigned long long)trace.ibm5170_refresh_diagnostic_low_reads,
            (unsigned long long)trace.ibm5170_refresh_diagnostic_in_ticks,
            (unsigned long long)trace.ibm5170_refresh_diagnostic_test_ticks,
            (unsigned long long)trace.ibm5170_refresh_diagnostic_loop_ticks,
            (unsigned long long)trace.ibm5170_refresh_diagnostic_loop_taken,
            (unsigned long long)trace.ibm5170_refresh_diagnostic_loop_not_taken,
            (unsigned int)trace.ibm5170_refresh_diagnostic_count,
            (unsigned int)trace.ibm5170_refresh_diagnostic_count_valid,
            (unsigned long long)trace.ibm5170_refresh_diagnostic_error_branch_taken);
        printf("BOOT-PROBE=model40-memory-test-error-branches=compare:%llu-parity:%llu-port61:%llu/%02X\n",
            (unsigned long long)trace.model40_memory_compare_error_branches,
            (unsigned long long)trace.model40_memory_parity_error_branches,
            (unsigned long long)trace.model40_memory_parity_test_reads,
            (unsigned int)trace.model40_memory_parity_test_last_value);
        printf("BOOT-PROBE=model40-memory-error-exit=%llu-predecessor=%05X-es=%04X-di=%04X-ax=%04X\n",
            (unsigned long long)trace.model40_memory_error_exit_entries,
            (unsigned int)trace.model40_memory_error_exit_predecessor,
            (unsigned int)trace.model40_memory_error_es,
            (unsigned int)trace.model40_memory_error_di,
            (unsigned int)trace.model40_memory_error_ax);
        {
            lib_size helper_index;
            const lib_size helper_count = trace.model40_post_status_helper_entries <
                VM_BYOB_MODEL40_POST_STATUS_HELPER_HISTORY ?
                (lib_size)trace.model40_post_status_helper_entries :
                VM_BYOB_MODEL40_POST_STATUS_HELPER_HISTORY;

            for (helper_index = 0u; helper_index < helper_count; ++helper_index) {
                printf("BOOT-PROBE=model40-post-status-helper-caller-%u=%05X\n",
                    (unsigned int)helper_index,
                    (unsigned int)trace.model40_post_status_helper_predecessors[helper_index]);
            }
        }
        {
            static const lib_u32 writer_pcs[VM_BYOB_MODEL40_POST_STATUS_WRITERS] = {
                0x000f8324u, 0x000fbbd1u, 0x000fc801u, 0x000fd30cu,
                0x000fd323u, 0x000fd41du, 0x000fd434u, 0x000fd44cu,
                0x000fd461u, 0x000fd49eu, 0x000ff4e2u, 0x000ff54du
            };
            lib_size writer_index;

            for (writer_index = 0u;
                    writer_index < VM_BYOB_MODEL40_POST_STATUS_WRITERS;
                    ++writer_index) {
                if (trace.model40_post_status_writer_entries[writer_index] == 0u) continue;
                printf("BOOT-PROBE=model40-post-status-writer=%05X:%llu/%05X\n",
                    (unsigned int)writer_pcs[writer_index],
                    (unsigned long long)trace.model40_post_status_writer_entries[writer_index],
                    (unsigned int)trace.model40_post_status_writer_predecessors[writer_index]);
            }
        }
        if (trace.model40_shutdown_diagnostic_valid) {
            lib_size shutdown_index;

            printf("BOOT-PROBE=model40-shutdown-exceptions=%llu-first=%u/%u-last=%u/%u\n",
                (unsigned long long)trace.model40_shutdown_diagnostic.delivered_exception_count,
                (unsigned int)trace.model40_shutdown_diagnostic.first_delivered_exception.exception_mask,
                (unsigned int)trace.model40_shutdown_diagnostic.first_delivered_exception.exception_code,
                (unsigned int)trace.model40_shutdown_diagnostic.last_delivered_exception.exception_mask,
                (unsigned int)trace.model40_shutdown_diagnostic.last_delivered_exception.exception_code);
            for (shutdown_index = 0u;
                    shutdown_index < trace.model40_shutdown_diagnostic.recent_count;
                    ++shutdown_index) {
                const x86_core_cpu_execution_point *point =
                    &trace.model40_shutdown_diagnostic.recent[shutdown_index];

                printf("BOOT-PROBE=model40-shutdown-recent-%u=%05X-%02X,%02X,%02X,%02X\n",
                    (unsigned int)shutdown_index, (unsigned int)point->linear_pc,
                    (unsigned int)point->bytes[0u], (unsigned int)point->bytes[1u],
                    (unsigned int)point->bytes[2u], (unsigned int)point->bytes[3u]);
            }
        }
        if (trace.model40_protected_transition_observed) {
            printf("BOOT-PROBE=model40-gdtr-pointer=%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)trace.model40_gdtr_pointer[0u],
                (unsigned int)trace.model40_gdtr_pointer[1u],
                (unsigned int)trace.model40_gdtr_pointer[2u],
                (unsigned int)trace.model40_gdtr_pointer[3u],
                (unsigned int)trace.model40_gdtr_pointer[4u],
                (unsigned int)trace.model40_gdtr_pointer[5u]);
            printf("BOOT-PROBE=model40-gdt=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)trace.model40_gdt[0u], (unsigned int)trace.model40_gdt[1u],
                (unsigned int)trace.model40_gdt[2u], (unsigned int)trace.model40_gdt[3u],
                (unsigned int)trace.model40_gdt[4u], (unsigned int)trace.model40_gdt[5u],
                (unsigned int)trace.model40_gdt[6u], (unsigned int)trace.model40_gdt[7u],
                (unsigned int)trace.model40_gdt[8u], (unsigned int)trace.model40_gdt[9u],
                (unsigned int)trace.model40_gdt[10u], (unsigned int)trace.model40_gdt[11u],
                (unsigned int)trace.model40_gdt[12u], (unsigned int)trace.model40_gdt[13u],
                (unsigned int)trace.model40_gdt[14u], (unsigned int)trace.model40_gdt[15u],
                (unsigned int)trace.model40_gdt[16u], (unsigned int)trace.model40_gdt[17u],
                (unsigned int)trace.model40_gdt[18u], (unsigned int)trace.model40_gdt[19u],
                (unsigned int)trace.model40_gdt[20u], (unsigned int)trace.model40_gdt[21u],
                (unsigned int)trace.model40_gdt[22u], (unsigned int)trace.model40_gdt[23u],
                (unsigned int)trace.model40_gdt[24u], (unsigned int)trace.model40_gdt[25u],
                (unsigned int)trace.model40_gdt[26u], (unsigned int)trace.model40_gdt[27u],
                (unsigned int)trace.model40_gdt[28u], (unsigned int)trace.model40_gdt[29u],
                (unsigned int)trace.model40_gdt[30u], (unsigned int)trace.model40_gdt[31u]);
        }
        printf("BOOT-PROBE=kbc-ports=%llu-last=%05X-%04X-%02X\n",
            (unsigned long long)trace.kbc_port_accesses,
            (unsigned int)trace.kbc_last_pc,
            (unsigned int)trace.kbc_last_port,
            (unsigned int)trace.kbc_last_value);
        {
            lib_u64 index;
            const lib_u64 first = trace.kbc_port_accesses >
                VM_BYOB_KBC_WRITE_HISTORY ? trace.kbc_port_accesses -
                VM_BYOB_KBC_WRITE_HISTORY : 0u;

            for (index = first; index < trace.kbc_port_accesses; ++index) {
                const vm_byob_fdc_port_event *access = &trace.kbc_port_history[
                    index % VM_BYOB_KBC_WRITE_HISTORY];

                printf("BOOT-PROBE=kbc-port-%llu=%c-%05X-%04X-%02X\n",
                    (unsigned long long)index, access->write ? 'W' : 'R',
                    (unsigned int)access->linear_pc, (unsigned int)access->port,
                    (unsigned int)access->value);
            }
        }
        {
            lib_u64 index;
            const lib_u64 first = trace.kbc_write_count >
                VM_BYOB_KBC_WRITE_HISTORY ? trace.kbc_write_count -
                VM_BYOB_KBC_WRITE_HISTORY : 0u;

            for (index = first; index < trace.kbc_write_count; ++index) {
                const vm_byob_fdc_port_event *access = &trace.kbc_write_history[
                    index % VM_BYOB_KBC_WRITE_HISTORY];

                printf("BOOT-PROBE=kbc-write-%llu=%05X-%04X-%02X\n",
                    (unsigned long long)index, (unsigned int)access->linear_pc,
                    (unsigned int)access->port, (unsigned int)access->value);
            }
        }
        printf("BOOT-PROBE=a20-port-writes=%llu-last=%05X-%02X-a20=%u\n",
            (unsigned long long)trace.a20_port_write_count,
            (unsigned int)trace.a20_port_last_pc,
            (unsigned int)trace.a20_port_last_value,
            (unsigned int)test_x86_nxvm_a20_is_enabled(session->x86_core_machine));
        {
            lib_u64 ticks = 0u;
            const lib_status status = test_board_kbc_ticks_until_event(session->board, &ticks);
            printf("BOOT-PROBE=kbc-deadline-status=%u-ticks=%llu\n",
                (unsigned int)status, (unsigned long long)ticks);
        }
        printf("BOOT-PROBE=kbc-data4d-write=%llu/%05X-bat:%u-irq-asserted:%u\n",
            (unsigned long long)trace.kbc_data4d_writes,
            (unsigned int)trace.kbc_data4d_pc,
            (unsigned int)trace.kbc_data4d_bat_pending,
            (unsigned int)trace.kbc_data4d_irq_asserted);
        printf("BOOT-PROBE=kbc-self-test-first-status=%02X\n",
            (unsigned int)trace.kbc_first_self_test_status);
        printf("BOOT-PROBE=kbc-self-test-cpu=input:%04X/%08X-compare:%04X/%08X\n",
            (unsigned int)trace.kbc_self_test_after_input_ax,
            (unsigned int)trace.kbc_self_test_after_input_flags,
            (unsigned int)trace.kbc_self_test_after_compare_ax,
            (unsigned int)trace.kbc_self_test_after_compare_flags);
        printf("BOOT-PROBE=kbc-self-test-flow=input:%u/%02X,%02X,%02X,%02X-jne:%u/%u,%u,%u,%u\n",
            (unsigned int)trace.kbc_self_test_input_count,
            (unsigned int)trace.kbc_self_test_input_values[0u],
            (unsigned int)trace.kbc_self_test_input_values[1u],
            (unsigned int)trace.kbc_self_test_input_values[2u],
            (unsigned int)trace.kbc_self_test_input_values[3u],
            (unsigned int)trace.kbc_self_test_jne_count,
            (unsigned int)trace.kbc_self_test_jne_outcomes[0u],
            (unsigned int)trace.kbc_self_test_jne_outcomes[1u],
            (unsigned int)trace.kbc_self_test_jne_outcomes[2u],
            (unsigned int)trace.kbc_self_test_jne_outcomes[3u]);
        printf("BOOT-PROBE=kbc-reset=seen:%u-reads:%u/%04X:%02X,%04X:%02X,%04X:%02X,%04X:%02X\n",
            (unsigned int)trace.kbc_keyboard_reset_seen,
            (unsigned int)trace.kbc_keyboard_reset_read_count,
            (unsigned int)trace.kbc_keyboard_reset_reads[0u].linear_pc,
            (unsigned int)trace.kbc_keyboard_reset_reads[0u].value,
            (unsigned int)trace.kbc_keyboard_reset_reads[1u].linear_pc,
            (unsigned int)trace.kbc_keyboard_reset_reads[1u].value,
            (unsigned int)trace.kbc_keyboard_reset_reads[2u].linear_pc,
            (unsigned int)trace.kbc_keyboard_reset_reads[2u].value,
            (unsigned int)trace.kbc_keyboard_reset_reads[3u].linear_pc,
            (unsigned int)trace.kbc_keyboard_reset_reads[3u].value);
        printf("BOOT-PROBE=kbc-reset-xmit=status:%u/%02X,%02X,%02X,%02X\n",
            (unsigned int)trace.kbc_reset_xmit_status_count,
            (unsigned int)trace.kbc_reset_xmit_status_values[0u],
            (unsigned int)trace.kbc_reset_xmit_status_values[1u],
            (unsigned int)trace.kbc_reset_xmit_status_values[2u],
            (unsigned int)trace.kbc_reset_xmit_status_values[3u]);
        printf("BOOT-PROBE=kbc-reset-flow=loop:%04X/%u-jcxz:%04X/%u\n",
            (unsigned int)trace.kbc_reset_loop_cx,
            (unsigned int)trace.kbc_reset_loop_outcome,
            (unsigned int)trace.kbc_reset_jcxz_cx,
            (unsigned int)trace.kbc_reset_jcxz_outcome);
        printf("BOOT-PROBE=kbc-reset-out=%u/%02X\n",
            (unsigned int)trace.kbc_reset_xmit_output_seen,
            (unsigned int)trace.kbc_reset_xmit_output);
        printf("BOOT-PROBE=kbc-reset-path=%u/%05X,%05X,%05X,%05X,%05X,%05X,%05X,%05X\n",
            (unsigned int)trace.kbc_reset_xmit_path_count,
            (unsigned int)trace.kbc_reset_xmit_path[0u],
            (unsigned int)trace.kbc_reset_xmit_path[1u],
            (unsigned int)trace.kbc_reset_xmit_path[2u],
            (unsigned int)trace.kbc_reset_xmit_path[3u],
            (unsigned int)trace.kbc_reset_xmit_path[4u],
            (unsigned int)trace.kbc_reset_xmit_path[5u],
            (unsigned int)trace.kbc_reset_xmit_path[6u],
            (unsigned int)trace.kbc_reset_xmit_path[7u]);
        printf("BOOT-PROBE=kbc-reset-transactions=%u/%u-%05X-%04X-%02X,%u-%05X-%04X-%02X,%u-%05X-%04X-%02X,%u-%05X-%04X-%02X\n",
            (unsigned int)trace.kbc_reset_xmit_transaction_count,
            (unsigned int)trace.kbc_reset_xmit_transactions[0u].type,
            (unsigned int)trace.kbc_reset_xmit_transactions[0u].linear_pc,
            (unsigned int)trace.kbc_reset_xmit_transactions[0u].address,
            (unsigned int)trace.kbc_reset_xmit_transactions[0u].value,
            (unsigned int)trace.kbc_reset_xmit_transactions[1u].type,
            (unsigned int)trace.kbc_reset_xmit_transactions[1u].linear_pc,
            (unsigned int)trace.kbc_reset_xmit_transactions[1u].address,
            (unsigned int)trace.kbc_reset_xmit_transactions[1u].value,
            (unsigned int)trace.kbc_reset_xmit_transactions[2u].type,
            (unsigned int)trace.kbc_reset_xmit_transactions[2u].linear_pc,
            (unsigned int)trace.kbc_reset_xmit_transactions[2u].address,
            (unsigned int)trace.kbc_reset_xmit_transactions[2u].value,
            (unsigned int)trace.kbc_reset_xmit_transactions[3u].type,
            (unsigned int)trace.kbc_reset_xmit_transactions[3u].linear_pc,
            (unsigned int)trace.kbc_reset_xmit_transactions[3u].address,
            (unsigned int)trace.kbc_reset_xmit_transactions[3u].value);
        printf("BOOT-PROBE=hdc-phase=%u-status=%02X-error=%02X-command=%02X-count=%u-sector=%u-cylinder=%02X%02X-drive-head=%02X\n",
            (unsigned int)test_board_hdc_observe(session->board).phase,
            (unsigned int)test_board_hdc_observe(session->board).status,
            (unsigned int)test_board_hdc_observe(session->board).error,
            (unsigned int)test_board_hdc_observe(session->board).last_command,
            (unsigned int)test_board_hdc_observe(session->board).command_count,
            (unsigned int)test_board_hdc_observe(session->board).sector_number,
            (unsigned int)test_board_hdc_observe(session->board).cylinder_high,
            (unsigned int)test_board_hdc_observe(session->board).cylinder_low,
            (unsigned int)test_board_hdc_observe(session->board).drive_head);
        if (trace.fdc_port_accesses != 0u) {
            const lib_u64 history = trace.fdc_port_accesses <
                VM_BYOB_FDC_PORT_HISTORY ? trace.fdc_port_accesses :
                VM_BYOB_FDC_PORT_HISTORY;
            lib_u64 entry;

            for (entry = 0u; entry < history; ++entry) {
                const lib_size index = (lib_size)((trace.fdc_port_accesses - history +
                    entry) % VM_BYOB_FDC_PORT_HISTORY);
                const vm_byob_fdc_port_event *record = &trace.fdc_port_history[index];

                printf("BOOT-PROBE=fdc-port-%05X-%c-%04X-%02X\n",
                    (unsigned int)record->linear_pc, record->write ? 'w' : 'r',
                    (unsigned int)record->port,
                    (unsigned int)record->value);
            }
        }
        if (trace.hdc_port_accesses != 0u) {
            const lib_u64 history = trace.hdc_port_accesses <
                VM_BYOB_HDC_PORT_HISTORY ? trace.hdc_port_accesses :
                VM_BYOB_HDC_PORT_HISTORY;
            lib_u64 entry;

            for (entry = 0u; entry < history; ++entry) {
                const lib_size index = (lib_size)((trace.hdc_port_accesses - history +
                    entry) % VM_BYOB_HDC_PORT_HISTORY);
                const vm_byob_fdc_port_event *record = &trace.hdc_port_history[index];

                printf("BOOT-PROBE=hdc-port-%05X-%c-%04X-%02X\n",
                    (unsigned int)record->linear_pc, record->write ? 'w' : 'r',
                    (unsigned int)record->port, (unsigned int)record->value);
            }
        }
        {
            lib_u8 index;

            for (index = 0u; index < X86_NXVM_MACHINE_CMOS_SEED_BYTES; ++index) {
                if (trace.cmos_reads[index] != 0u || trace.cmos_writes[index] != 0u) {
                    printf("BOOT-PROBE=cmos-%02X-r=%llu-w=%llu-last=%02X-write-pc=%05X\n",
                        (unsigned int)index,
                        (unsigned long long)trace.cmos_reads[index],
                        (unsigned long long)trace.cmos_writes[index],
                        (unsigned int)trace.cmos_last_values[index],
                        (unsigned int)trace.cmos_last_write_pc[index]);
                }
            }
        }
        printf("BOOT-PROBE=pic-pending=%u-fdc-irq=%u\n",
            (unsigned int)test_board_controller_scan_interrupt(session->board),
            (unsigned int)test_board_fdc_irq_source_is_asserted(session->board));
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0410u,
                &bda_equipment, sizeof(bda_equipment)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x0415u,
                &bda_post_status, sizeof(bda_post_status)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x041au,
                &bda_keyboard_head, sizeof(bda_keyboard_head)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x041cu,
                &bda_keyboard_tail, sizeof(bda_keyboard_tail)) == LIB_STATUS_OK) {
        (void)x86_core_machine_memory_read(session->x86_core_machine, 0x0012u,
            &low_memory_12, sizeof(low_memory_12));
        printf("BOOT-PROBE=bda-equipment=%04X-post-status=%02X-low12=%02X-kbd-head=%04X-kbd-tail=%04X\n",
            (unsigned int)bda_equipment, (unsigned int)bda_post_status,
            (unsigned int)low_memory_12,
            (unsigned int)bda_keyboard_head, (unsigned int)bda_keyboard_tail);
        (void)x86_core_machine_memory_read(session->x86_core_machine, 0x0441u,
            &bda_diskette_status, sizeof(bda_diskette_status));
        (void)x86_core_machine_memory_read(session->x86_core_machine, 0x043eu,
            &bda_motor_wait, sizeof(bda_motor_wait));
        (void)x86_core_machine_memory_read(session->x86_core_machine, 0x043fu,
            &bda_motor_status, sizeof(bda_motor_status));
        printf("BOOT-PROBE=bda-diskette-status=%02X-motor-wait=%02X-motor-status=%02X\n",
            (unsigned int)bda_diskette_status, (unsigned int)bda_motor_wait,
            (unsigned int)bda_motor_status);
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0480u,
                bda_wait_state, sizeof(bda_wait_state)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=bda-80=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,"
                "%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)bda_wait_state[0u], (unsigned int)bda_wait_state[1u],
                (unsigned int)bda_wait_state[2u], (unsigned int)bda_wait_state[3u],
                (unsigned int)bda_wait_state[4u], (unsigned int)bda_wait_state[5u],
                (unsigned int)bda_wait_state[6u], (unsigned int)bda_wait_state[7u],
                (unsigned int)bda_wait_state[8u], (unsigned int)bda_wait_state[9u],
                (unsigned int)bda_wait_state[10u], (unsigned int)bda_wait_state[11u],
                (unsigned int)bda_wait_state[12u], (unsigned int)bda_wait_state[13u],
                (unsigned int)bda_wait_state[14u], (unsigned int)bda_wait_state[15u]);
        }
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0490u,
                bda_wait_state, 4u) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=bda-fdc-post=%02X,%02X,%02X,%02X\n",
                (unsigned int)bda_wait_state[0u], (unsigned int)bda_wait_state[1u],
                (unsigned int)bda_wait_state[2u], (unsigned int)bda_wait_state[3u]);
        }
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x004cu, &int13_offset,
                sizeof(int13_offset)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x004eu, &int13_segment,
                sizeof(int13_segment)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=int13-vector=%04X:%04X\n",
                (unsigned int)int13_segment, (unsigned int)int13_offset);
        }
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0413u, &bda_memory_kib,
                sizeof(bda_memory_kib)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=bda-memory-kib=%u\n", (unsigned int)bda_memory_kib);
        }
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0078u, &int1e_offset,
                sizeof(int1e_offset)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x007au, &int1e_segment,
                sizeof(int1e_segment)) == LIB_STATUS_OK) {
            lib_u8 int1e_bytes[4] = {0u};

            (void)x86_core_machine_memory_read(session->x86_core_machine,
                (lib_u32)int1e_segment * 16u + int1e_offset,
                int1e_bytes, sizeof(int1e_bytes));
            printf("BOOT-PROBE=int1e-vector=%04X:%04X-bytes=%02X,%02X,%02X,%02X\n",
                (unsigned int)int1e_segment, (unsigned int)int1e_offset,
                (unsigned int)int1e_bytes[0u], (unsigned int)int1e_bytes[1u],
                (unsigned int)int1e_bytes[2u], (unsigned int)int1e_bytes[3u]);
        }
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0038u, &irq6_offset,
                sizeof(irq6_offset)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x003au, &irq6_segment,
                sizeof(irq6_segment)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=irq6-vector=%04X:%04X\n",
                (unsigned int)irq6_segment, (unsigned int)irq6_offset);
        }
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0054u, &int15_offset,
                sizeof(int15_offset)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x0056u, &int15_segment,
                sizeof(int15_segment)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=int15-vector=%04X:%04X\n",
                (unsigned int)int15_segment, (unsigned int)int15_offset);
        }
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x0018u, &int6_offset,
                sizeof(int6_offset)) == LIB_STATUS_OK &&
            x86_core_machine_memory_read(session->x86_core_machine, 0x001au, &int6_segment,
                sizeof(int6_segment)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=int6-vector=%04X:%04X\n",
                (unsigned int)int6_segment, (unsigned int)int6_offset);
        }
        if (x86_core_machine_memory_read(session->x86_core_machine, 0x003eu, int13_state,
                sizeof(int13_state)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=int13-state=%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)int13_state[0u], (unsigned int)int13_state[1u],
                (unsigned int)int13_state[2u], (unsigned int)int13_state[3u],
                (unsigned int)int13_state[4u]);
        }
        }
        if (x86_core_machine_memory_read(session->x86_core_machine,
                current_cpu.ss.base +
                    (current_cpu.esp & 0xffffu),
                stack_words, sizeof(stack_words)) == LIB_STATUS_OK) {
            printf("BOOT-PROBE=stack-ss=%04X-sp=%04X-words=%04X,%04X,%04X,%04X,%04X,%04X,%04X,%04X\n",
                (unsigned int)current_cpu.ss.selector,
                (unsigned int)(current_cpu.esp & 0xffffu),
                (unsigned int)stack_words[0u], (unsigned int)stack_words[1u],
                (unsigned int)stack_words[2u], (unsigned int)stack_words[3u],
                (unsigned int)stack_words[4u], (unsigned int)stack_words[5u],
                (unsigned int)stack_words[6u], (unsigned int)stack_words[7u]);
        }
        if (waiting_for_interrupt) {
            printf("BOOT-PROBE=waiting-deadline=%u-if=%u-advanced=%u-pc=%05X\n",
                (unsigned int)waiting_with_deadline,
                (unsigned int)waiting_interrupts_enabled,
                (unsigned int)last_wait_advanced,
                (unsigned int)waiting_linear_pc);
            if (test_board_fdc_capture(session->board, &fdc_observation) == LIB_STATUS_OK) {
                printf("BOOT-PROBE=waiting-fdc-phase=%u-hdc-phase=%u-dma-pending=%u\n",
                    (unsigned int)fdc_observation.phase,
                    (unsigned int)test_board_hdc_observe(session->board).phase,
                    (unsigned int)test_board_dma_has_pending_request(session->board));
            }
            {
                lib_u64 ticks = 0u;
                const lib_status status = test_board_boot_keyboard_repeat(session->board, &ticks);
                printf("BOOT-PROBE=waiting-keyboard-repeat-status=%u-ticks=%llu\n",
                    (unsigned int)status, (unsigned long long)ticks);
            }
            {
                lib_u64 ticks = 0u;
                const lib_status status = test_board_kbc_ticks_until_event(session->board, &ticks);
                printf("BOOT-PROBE=waiting-kbc-deadline-status=%u-ticks=%llu-pit-rule=%u\n",
                    (unsigned int)status, (unsigned long long)ticks,
                    (unsigned int)test_board_boot_pit_rule(session->board));
            }
        }
        if (post_resume_required) printf("BOOT-PROBE=post-resume-required\n");
        if (post_memory_failure) printf("BOOT-PROBE=post-memory-failure\n");
        if (post_keyboard_failure) printf("BOOT-PROBE=post-keyboard-failure\n");
        if (post_floppy_failure) printf("BOOT-PROBE=post-floppy-failure\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "101"))
            printf("BOOT-PROBE=text-system-board-error\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "201"))
            printf("BOOT-PROBE=text-memory-error\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "301"))
            printf("BOOT-PROBE=text-keyboard-error\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "601"))
            printf("BOOT-PROBE=text-diskette-error\n");
        vm_byob_print_text_rows(session->x86_core_machine);
        if (vm_byob_text_memory_has(session->x86_core_machine, "RESUME"))
            printf("BOOT-PROBE=text-resume-required\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "MS-DOS"))
            printf("BOOT-PROBE=text-msdos\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "Starting MS-DOS"))
            printf("BOOT-PROBE=text-starting-msdos\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "Non-System disk"))
            printf("BOOT-PROBE=text-non-system-disk\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "Replace and press"))
            printf("BOOT-PROBE=text-replace-media\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "Current date"))
            printf("BOOT-PROBE=text-date-input\n");
        if (vm_byob_text_memory_has(session->x86_core_machine, "A:\\>"))
            printf("BOOT-PROBE=text-dos-prompt\n");
        if (vm_byob_memory_has(session->x86_core_machine, 0x0500u, 11u, "IO      SYS"))
            printf("BOOT-PROBE=root-first-is-io-sys\n");
        if (vm_byob_memory_has(session->x86_core_machine, 0x0520u, 11u, "MSDOS   SYS"))
            printf("BOOT-PROBE=root-second-is-msdos-sys\n");
        if (vm_byob_memory_equal(session->x86_core_machine, 0x0500u, 0x7de6u, 11u))
            printf("BOOT-PROBE=root-first-name-equals-loader\n");
        if (vm_byob_memory_equal(session->x86_core_machine, 0x0520u, 0x7df1u, 11u))
            printf("BOOT-PROBE=root-second-name-equals-loader\n");
        if (trace.boot_loader_jz_observed) {
            printf("BOOT-PROBE=boot-loader-jz-outcome=%u\n",
                (unsigned int)trace.boot_loader_jz_outcome);
        }
        if (trace.boot_loader_read_return_observed) {
            printf("BOOT-PROBE=boot-loader-read-return-flags=%04X-int13-state=%02X,%02X,%02X,%02X,%02X\n",
                (unsigned int)trace.boot_loader_read_return_flags,
                (unsigned int)trace.boot_loader_int13_state[0u],
                (unsigned int)trace.boot_loader_int13_state[1u],
                (unsigned int)trace.boot_loader_int13_state[2u],
                (unsigned int)trace.boot_loader_int13_state[3u],
                (unsigned int)trace.boot_loader_int13_state[4u]);
        }
        if (trace.boot_loader_jz_observed) {
            printf("BOOT-PROBE=boot-loader-compare-ds=%04X-es=%04X-si=%04X-di=%04X-cx=%04X-flags=%04X-left=%02X,%02X,%02X,%02X-right=%02X,%02X,%02X,%02X\n",
                (unsigned int)trace.boot_loader_ds, (unsigned int)trace.boot_loader_es,
                (unsigned int)trace.boot_loader_si, (unsigned int)trace.boot_loader_di,
                (unsigned int)trace.boot_loader_cx, (unsigned int)trace.boot_loader_flags,
                (unsigned int)trace.boot_loader_left[0u],
                (unsigned int)trace.boot_loader_left[1u],
                (unsigned int)trace.boot_loader_left[2u],
                (unsigned int)trace.boot_loader_left[3u],
                (unsigned int)trace.boot_loader_right[0u],
                (unsigned int)trace.boot_loader_right[1u],
                (unsigned int)trace.boot_loader_right[2u],
                (unsigned int)trace.boot_loader_right[3u]);
        }
        if (trace.boot_loader_error_observed) {
            printf("BOOT-PROBE=boot-loader-error-predecessor=%05X\n",
                (unsigned int)trace.boot_loader_previous_pc);
        }
        if (diagnostic.last_delivered_exception.valid) {
            printf("BOOT-PROBE=delivered-exceptions=%u-last-mask=%08X-last-code=%08X\n",
                (unsigned int)diagnostic.delivered_exception_count,
                (unsigned int)diagnostic.last_delivered_exception.exception_mask,
                (unsigned int)diagnostic.last_delivered_exception.exception_code);
            printf("BOOT-PROBE=first-exception-pc=%05X-last-exception-pc=%05X\n",
                (unsigned int)diagnostic.first_delivered_exception.point.linear_pc,
                (unsigned int)diagnostic.last_delivered_exception.point.linear_pc);
            printf("BOOT-PROBE=first-exception-ss=%04X/%08X-esp=%08X-eax=%08X-eflags=%08X\n",
                (unsigned int)diagnostic.first_delivered_exception.ss,
                (unsigned int)diagnostic.first_delivered_exception.ss_base,
                (unsigned int)diagnostic.first_delivered_exception.esp,
                (unsigned int)diagnostic.first_delivered_exception.eax,
                (unsigned int)diagnostic.first_delivered_exception.eflags);
        }
        printf("BOOT-PROBE=last-retired-pc=%05X\n",
            (unsigned int)trace.last_linear_pc);
        if (x86_core_machine_bus_read(session->x86_core_machine, 0x0061u, &port_61) ==
                LIB_STATUS_OK &&
            x86_core_machine_bus_read(session->x86_core_machine, 0x0087u, &port_87) ==
                LIB_STATUS_OK) {
            printf("BOOT-PROBE=post-port-61=%02X-87=%02X\n",
                (unsigned int)port_61, (unsigned int)port_87);
        }
    }
cleanup:
    if (session != LIB_NULL && session->x86_core_machine != LIB_NULL) {
        (void)x86_core_machine_set_trace_provider(session->x86_core_machine, LIB_NULL);
    }
    integration_ini_session_close(&ini_session);
    return exit_code;
}
