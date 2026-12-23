#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/input_interface.h"

#include "kvm/base/hotkey_interface.h"

static kvm_input_event events[16];
static lib_u32 count;
static lib_bool capture(void *context, const kvm_input_event *event)
{
    (void)context;
    if (count == 16u) return LIB_FALSE;
    events[count++] = *event;
    return LIB_TRUE;
}
static lib_bool match(void *context, const kvm_input_event *event)
{ return kvm_hotkey_matcher_submit(context,event,capture,LIB_NULL,LIB_TRUE); }

int main(void)
{
    base_keyboard_decoder decoder = {0};
    base_keyboard_record record = {.kind=BASE_KEYBOARD_CHARACTER,
        .utf16=0xd83d, .pressed=LIB_TRUE, .repeat_count=1};
    lib_test_assert(kvm_keyboard_submit_record(&decoder, &record, LIB_NULL, LIB_NULL) == BASE_KEYBOARD_REJECTED);
    count=0;
    lib_test_assert(kvm_keyboard_submit_record(&decoder, &record, capture,
        LIB_NULL)==BASE_KEYBOARD_CONSUMED);
    lib_test_assert(count==0);
    record.utf16=0x4e00;
    lib_test_assert(kvm_keyboard_submit_record(&decoder, &record, capture,
        LIB_NULL)==BASE_KEYBOARD_EMITTED);
    lib_test_assert(count==1 && events[0].data.key.scalar==0x4e00);
    count=16;
    lib_test_assert(kvm_keyboard_submit_record(&decoder, &record, capture,
        LIB_NULL)==BASE_KEYBOARD_REJECTED);
    record=(base_keyboard_record){.kind=BASE_KEYBOARD_TRANSITION,
        .key=0xffff, .pressed=LIB_TRUE};
    count=0;
    lib_test_assert(kvm_keyboard_submit_record(&decoder, &record, capture,
        LIB_NULL)==BASE_KEYBOARD_UNMAPPED);
    lib_test_assert(count==0);
    const struct {lib_key key; lib_u16 scan; lib_bool extended;} physical[] = {
        {'A',0x1e,0}, {LIB_KEY_ESCAPE,1,0}, {LIB_KEY_ENTER,0x1c,0},
        {LIB_KEY_RIGHT,0x4d,1}, {LIB_KEY_UP,0,0}
    };
    for (lib_size i=0;i<sizeof(physical)/sizeof(physical[0]);++i) {
        kvm_input_event input = { .type = KVM_EVENT_KEY, .data.key = {
            .key=physical[i].key, .scan_code=physical[i].scan,
            .flags=physical[i].extended?LIB_KEY_FLAG_EXTENDED:0, .pressed=LIB_TRUE,
            .modifiers=LIB_KEY_MODIFIER_CONTROL|LIB_KEY_MODIFIER_ALT, .repeat_count=3 } };
        kvm_hotkey_matcher matcher = {0};
        count=0;
        lib_test_assert(match(&matcher, &input));
        input.data.key.pressed=LIB_FALSE;
        lib_test_assert(match(&matcher, &input));
        kvm_hotkey_matcher_discard(&matcher);
        lib_test_assert(count==2);
        for(lib_u32 j=0;j<count;++j) {
            lib_test_assert(events[j].type==KVM_EVENT_KEY);
            lib_test_assert(events[j].data.key.key==input.data.key.key &&
                events[j].data.key.scan_code==input.data.key.scan_code);
            lib_test_assert(events[j].data.key.pressed==(j==0));
            lib_test_assert(events[j].data.key.modifiers==input.data.key.modifiers);
            lib_test_assert(events[j].data.key.flags==input.data.key.flags && events[j].data.key.repeat_count==3);
        }
    }
    const lib_key triggers[]={'P','D','F'};
    for(lib_size i=0;i<sizeof(triggers)/sizeof(triggers[0]);++i) {
        kvm_hotkey_registry registry;
        kvm_hotkey_matcher matcher;
        kvm_hotkey_registry_initialize(&registry);
        lib_test_assert(kvm_hotkey_registry_register(&registry,
            &(kvm_hotkey_registration){ triggers[i],
                LIB_KEY_MODIFIER_CONTROL|LIB_KEY_MODIFIER_ALT, "action", LIB_FALSE }) == LIB_STATUS_OK);
        kvm_hotkey_matcher_initialize(&matcher,&registry);
        const lib_key keys[]={LIB_KEY_CONTROL,LIB_KEY_ALT,triggers[i]};
        count=0;
        for(lib_u32 j=0;j<3;++j)
            lib_test_assert(match(&matcher, &(kvm_input_event){ .type=KVM_EVENT_KEY,
                .data.key={ .key=keys[j], .pressed=LIB_TRUE,
                .modifiers=j==0?LIB_KEY_MODIFIER_CONTROL:LIB_KEY_MODIFIER_CONTROL|LIB_KEY_MODIFIER_ALT } }));
        for(lib_u32 j=3;j>0;--j)
            lib_test_assert(match(&matcher, &(kvm_input_event){ .type=KVM_EVENT_KEY,
                .data.key={ .key=keys[j-1], .pressed=LIB_FALSE } }));
        lib_test_assert(count==1 && events[0].type==KVM_EVENT_HOTKEY);
        lib_test_assert(lib_text_compare((const char *)events[0].data.hotkey.identifier,"action")==0);
        kvm_hotkey_matcher_discard(&matcher);
    }
    return 0;
}
