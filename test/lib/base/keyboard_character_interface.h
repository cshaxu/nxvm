#ifndef BASE_TEST_KEYBOARD_CHARACTER_INTERFACE_H
#define BASE_TEST_KEYBOARD_CHARACTER_INTERFACE_H

#include "lib/types/test_interface.h"
#include "lib/base/input_adapter_interface.h"

static void check_keyboard_characters(base_keyboard_decoder decoder)
{
    lib_key_event input;
    base_keyboard_record record = { .kind = BASE_KEYBOARD_CHARACTER, .utf16 = 0xd83d, .repeat_count = 1 };
    lib_test_assert(base_keyboard_decode(&decoder,&record,&input)==BASE_KEYBOARD_CONSUMED);
    lib_test_assert(!input.scalar);
    record.utf16=0xde00;
    lib_test_assert(base_keyboard_decode(&decoder,&record,&input)==BASE_KEYBOARD_EMITTED);
    lib_test_assert(input.scalar==0x1f600);
    record.utf16=0xdc00;
    lib_test_assert(base_keyboard_decode(&decoder,&record,&input)==BASE_KEYBOARD_REJECTED);
    record.utf16=0xd800;
    for (lib_u32 i=0;i<3;++i) {
        lib_test_assert(base_keyboard_decode(&decoder,&record,&input)==BASE_KEYBOARD_CONSUMED);
        lib_test_assert(decoder.pending_high_surrogate==0xd800 && !input.scalar);
    }
    record.utf16='a';
    lib_test_assert(base_keyboard_decode(&decoder,&record,&input)==BASE_KEYBOARD_EMITTED);
    lib_test_assert(input.scalar=='a');
    record.utf16=0x4e00;
    lib_test_assert(base_keyboard_decode(&decoder,&record,&input)==BASE_KEYBOARD_EMITTED);
    lib_test_assert(input.scalar==0x4e00);
    lib_test_assert(decoder.pending_high_surrogate==0);
    /* Repetition belongs to the complete scalar, not individual UTF-16 units. */
    static const struct {
        lib_u16 units[4], repeats[4];
        lib_u32 length, characters, repeats_total, scalar;
    } cases[] = {
        {{'a'},{1},1,1,1,'a'},
        {{0xd83d,0xde00},{2,2},2,1,2,0x1f600},
        {{0xd83d,0xde00,0xd83d,0xde00},{1,1,1,1},4,2,2,0x1f600},
        {{0xd800,0xd83d,0xde00},{1,3,3},3,1,3,0x1f600},
        {{0xdc00,0xd83d,0xde00},{1,2,2},3,1,2,0x1f600},
        {{0xd83d,0xde00,0xd83d,0xde00},{2,1,1,1},4,1,1,0x1f600},
        {{0xd83d,0xde00},{0,0},2,1,1,0x1f600},
        {{0xd800,'a'},{2,2},2,1,2,'a'}
    };
    for(lib_size n=0;n<sizeof(cases)/sizeof(cases[0]);++n) {
        decoder=(base_keyboard_decoder){0};
        lib_u32 characters=0, repeats=0;
        for(lib_u32 i=0;i<cases[n].length;++i) {
            record=(base_keyboard_record){.kind=BASE_KEYBOARD_CHARACTER,
                .utf16=cases[n].units[i],.repeat_count=cases[n].repeats[i]};
            base_keyboard_result result=base_keyboard_decode(&decoder,&record,&input);
            if(result==BASE_KEYBOARD_EMITTED) {
                lib_test_assert(input.scalar==cases[n].scalar);
                ++characters; repeats+=input.repeat_count ? input.repeat_count : 1u;
            }
        }
        lib_test_assert(characters==cases[n].characters && repeats==cases[n].repeats_total);
        lib_test_assert(decoder.pending_high_surrogate==0);
    }
}

#endif
