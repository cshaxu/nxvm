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

typedef struct whp_management {
    x86_core_base_smi_input *input;
    lib_bool active;
    lib_u32 smbase;
    lib_u32 tr6, tr7;
    lib_bool io_valid;
    lib_u32 io_eip, io_esi, io_ecx, io_edi;
    lib_u64 cr4;
    lib_u16 attributes[8];
    x86_core_base_region window;
} whp_management;

enum {
    FIRST_SEGMENT = 13, FIRST_TABLE = 21, FIRST_EXTENDED = 23,
    CONTROL_4 = 29, INTERRUPT_STATE = 30, PENDING = 31,
    REGISTER_COUNT = PENDING + 1
};

lib_status whp_sx_save(whp_management *state, const WHV_REGISTER_VALUE *v, lib_bool halted);
lib_status whp_sx_restore(whp_management *state, WHV_REGISTER_VALUE *v);

lib_status whp_management_setup(whp_management *state, WHV_PARTITION_HANDLE partition,
    x86_core_base_smi_input *input);
void whp_management_release(whp_management *state);
lib_status whp_management_enter(whp_management *state, WHV_PARTITION_HANDLE partition,
    lib_bool halted);
lib_status whp_management_return(whp_management *state, WHV_PARTITION_HANDLE partition,
    const WHV_RUN_VP_EXIT_CONTEXT *event, x86_core_base_exit *reason);
lib_status whp_management_window(whp_management *state, lib_bool *changed);

#endif
