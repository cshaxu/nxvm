#ifndef X86_CORE_WHP_MANAGEMENT_H
#define X86_CORE_WHP_MANAGEMENT_H

#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/attachment_interface.h"
#include <winhvplatform.h>

struct x86_core_base_smi_input {
    const x86_core_base_machine_attachment *attachment;
    struct x86_core_base_machine_transaction_state *transaction;
    /* SX uses ordinary CPU physical memory under the board's active
     * decode. SXLV instead uses the dedicated SMIADS callbacks. */
    void *owner;
    lib_status (*physical)(void *, lib_u32, lib_u8, lib_bool, lib_u8 *);
    lib_bool asserted;
    lib_bool pending;
};

typedef struct x86_core_whp_management {
    x86_core_base_smi_input *input;
    lib_bool active;
    lib_u32 smbase;
    lib_u32 tr6, tr7;
    lib_bool io_valid;
    lib_u32 io_eip, io_esi, io_ecx, io_edi;
    lib_u64 cr4;
    lib_u16 attributes[8];
    x86_core_base_region window;
} x86_core_whp_management;

enum {
    X86_CORE_WHP_FIRST_SEGMENT = 13, X86_CORE_WHP_FIRST_TABLE = 21, X86_CORE_WHP_FIRST_EXTENDED = 23,
    X86_CORE_WHP_CONTROL_4 = 29, X86_CORE_WHP_INTERRUPT_STATE = 30, X86_CORE_WHP_PENDING = 31,
    X86_CORE_WHP_REGISTER_COUNT = X86_CORE_WHP_PENDING + 1
};

lib_status x86_core_whp_sx_save(x86_core_whp_management *state, const WHV_REGISTER_VALUE *v, lib_bool halted);
lib_status x86_core_whp_sx_restore(x86_core_whp_management *state, WHV_REGISTER_VALUE *v);

lib_status x86_core_whp_management_setup(x86_core_whp_management *state, WHV_PARTITION_HANDLE partition,
    x86_core_base_smi_input *input);
void x86_core_whp_management_release(x86_core_whp_management *state);
lib_status x86_core_whp_management_enter(x86_core_whp_management *state, WHV_PARTITION_HANDLE partition,
    lib_bool halted);
lib_status x86_core_whp_management_return(x86_core_whp_management *state, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_base_exit *reason);
lib_status x86_core_whp_management_window(x86_core_whp_management *state, lib_bool *changed);

#endif
