#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/kvm-console/console.h"
#include "lib/base/input_adapter_interface.h"
#include "lib/kvm-base/input_interface.h"

#include "../../fixtures/keyboard_capture_interface.h"

static void console_record(kvm_console *console, lib_u32 key, lib_u32 scan,
    lib_u32 scalar, lib_bool down, lib_u32 repeat)
{
    lib_console_event e = { .kind = LIB_CONSOLE_EVENT_RAW_KEY };
    e.value.raw_key=(base_key_input){.key=key,.scan_code=(lib_u16)scan,
        .scalar=key?0:scalar,.pressed=down,.repeat_count=(lib_u16)repeat};
    kvm_console_receive_event(console,&e);
}
static void adapter_lifetime(lib_u32 scan)
{

    static kvm_console console;
    lib_memory_set(&console, 0, sizeof(console));
    capture c = {0};
    kvm_component_options options = { .input_sink = capture_event, .failure_sink = no_failure };
    options.input_context = &c;
    lib_test_assert(kvm_component_initialize(&console.base, &options, no_join, no_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&console.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    console.worker_state = &console;
    /* New source: the previous cooked reader consumed the make. */
    console_record(&console, 'A', scan, 'a', LIB_FALSE, 0);
    lib_test_assert(c.attempts == 0);
    /* Reset revokes the old make; its late break belongs to neither source. */
    console_record(&console, 'A', scan, 'a', LIB_TRUE, 0);
    lib_test_assert(kvm_component_reset_input(&console.base));
    lib_test_assert(c.count == 2);
    lib_test_assert(c.events[1].type == KVM_EVENT_INPUT_RESET);
    console_record(&console, 'A', scan, 'a', LIB_FALSE, 0);
    lib_test_assert(c.attempts == 2);
    c.count = c.attempts = 0;
    console_record(&console, 'A', scan, 'a', 1, 0);
    console_record(&console, 'A', scan, 'a', 0, 0);
    lib_test_assert(c.count == 2);
    key_sequence(&c, "AA", 1u);
    /* Neutral physical keys interleaved with releases emit no extra text.
     * Native scan recovery is verified by Base, before Console receives input. */
    console_record(&console, 'A', 0x1e, 'a', 1, 0);
    console_record(&console, 'B', 0x30, 'b', 1, 0);
    console_record(&console, 'B', 0x30, 'b', 0, 0);
    console_record(&console, 'A', 0x1e, 'a', 0, 0);
    key_sequence(&c, "AAABBA", 13u);
    lib_test_assert(c.count == 6);
    c.count = c.attempts = 0;
    console_record(&console,0,0,0x1f600,1,1);
    lib_test_assert(c.count==1 && c.events[0].type==KVM_EVENT_TEXT);
    /* Console receives complete scalars. Base owns UTF-16 decoding. */
    c.count=c.attempts=0;
    console_record(&console,'A',0x1e,0,1,4);
    console_record(&console,'A',0x1e,0,0,1);
    key_sequence(&c,"AAAAA",15u);
    for(lib_u32 repeat=1;repeat<=3;++repeat) {
        c.count=c.attempts=0;
        console_record(&console,0,0,0x4e00,1,repeat);
        lib_test_assert(c.count==repeat);
        for(lib_u32 i=0;i<c.count;++i)
            lib_test_assert(c.events[i].type==KVM_EVENT_TEXT && c.events[i].data.text.scalar==0x4e00);
    }
    c.count=c.attempts=0;
    console_record(&console,0,0,'a',1,2);
    key_sequence(&c,"AAAA",5u);
    c.count=c.attempts=0;
    c.reject_at=3;
    console_record(&console,0,0,0x1f600,1,4);
    lib_test_assert(console.base.stopping && c.attempts==3 && c.count==2);
    console_record(&console,'B',0x30,0,1,1);
    lib_test_assert(c.attempts==3);
    lib_test_assert(kvm_component_destroy(&console.base)==LIB_STATUS_OK);
}
int main(void)
{
    adapter_lifetime(0x1e);
    return 0;
}
