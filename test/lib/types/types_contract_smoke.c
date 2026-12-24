#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#ifdef LIB_ATOMIC_FLAG_INITIALIZER
#error "Types must not implicitly expose Atomic"
#endif
#include "lib/types/atomic_interface.h"
#include "lib/types/math_interface.h"

_Static_assert(sizeof(lib_i8) == 1u, "lib_i8 must remain one byte");
_Static_assert(sizeof(lib_u8) == 1u, "lib_u8 must remain one byte");
_Static_assert(_Generic((lib_bool)0, lib_u8: 1, default: 0),
    "lib_bool must use the unsigned byte contract");
_Static_assert(LIB_FALSE == 0 && LIB_TRUE == 1, "canonical boolean values");

#define LIB_TYPES_TEST_CHECK(expression) do { if (!(expression)) return __LINE__; } while (0)

int main(void)
{
    lib_atomic_flag lock = LIB_ATOMIC_FLAG_INITIALIZER;
    lib_atomic_i32 state;
    lib_atomic_u32 references;
    lib_atomic_u64 identity;
    lib_atomic_uptr token;
    lib_u64 expected;
    lib_uptr expected_token;
    char bytes[4];
    char *copy = lib_allocate_zero(4u, 1u);
    double (* volatile sine)(double) = lib_c_sin;
    double (* volatile cosine)(double) = lib_c_cos;
    double (* volatile arctangent)(double) = lib_c_atan;
    double (* volatile square_root)(double) = lib_c_sqrt;

    LIB_TYPES_TEST_CHECK(sine(0.0) == 0.0);
    LIB_TYPES_TEST_CHECK(cosine(0.0) == 1.0);
    LIB_TYPES_TEST_CHECK(arctangent(0.0) == 0.0);
    LIB_TYPES_TEST_CHECK(square_root(4.0) == 2.0);

    LIB_TYPES_TEST_CHECK(copy != LIB_NULL);
    lib_memory_copy(bytes, "abc", 4u);
    LIB_TYPES_TEST_CHECK(lib_memory_set(copy, 0, 4u) == copy);
    LIB_TYPES_TEST_CHECK(copy[0] == 0 && copy[3] == 0);
    LIB_TYPES_TEST_CHECK(lib_text_copy(copy, bytes) == copy);
    LIB_TYPES_TEST_CHECK(lib_text_compare(copy, bytes) == 0);
    LIB_TYPES_TEST_CHECK(lib_memory_copy(copy, bytes, 4u) == copy);
    LIB_TYPES_TEST_CHECK(lib_memory_compare(copy, bytes, 4u) == 0);
    LIB_TYPES_TEST_CHECK(lib_text_length(copy) == 3u);
    LIB_TYPES_TEST_CHECK(lib_memory_find(copy, 'b', 4u) == copy + 1);
    lib_release(copy);
    char overlap[] = "abcde";
    LIB_TYPES_TEST_CHECK(lib_memory_move(overlap + 1, overlap, 4u) == overlap + 1);
    LIB_TYPES_TEST_CHECK(lib_memory_compare(overlap, "aabcd", 6u) == 0);
    LIB_TYPES_TEST_CHECK(lib_memory_move(overlap, overlap + 1, 4u) == overlap);
    LIB_TYPES_TEST_CHECK(lib_memory_compare(overlap, "abcdd", 6u) == 0);
    LIB_TYPES_TEST_CHECK(lib_memory_compare("a", "z", 1u) == -1);
    LIB_TYPES_TEST_CHECK(lib_memory_compare("z", "a", 1u) == 1);
    LIB_TYPES_TEST_CHECK(lib_text_compare("a", "z") == -1);
    LIB_TYPES_TEST_CHECK(lib_text_compare("z", "a") == 1);
    LIB_TYPES_TEST_CHECK(lib_text_compare_n("abc", "abd", 2u) == 0);
    LIB_TYPES_TEST_CHECK(lib_text_compare_n("abc", "abd", 3u) == -1);
    LIB_TYPES_TEST_CHECK(lib_text_compare_n("abd", "abc", 3u) == 1);
    LIB_TYPES_TEST_CHECK(lib_text_compare_n("", "abc", 0u) == 0);
    LIB_TYPES_TEST_CHECK(lib_text_find_character(bytes, 'b') == bytes + 1);
    LIB_TYPES_TEST_CHECK(lib_text_find_character(bytes, 'z') == LIB_NULL);
    LIB_TYPES_TEST_CHECK(lib_text_find_character(bytes, 0) == bytes + 3);
    LIB_TYPES_TEST_CHECK(lib_text_find_substring(bytes, "bc") == bytes + 1);
    LIB_TYPES_TEST_CHECK(lib_text_find_substring(bytes, "") == bytes);
    LIB_TYPES_TEST_CHECK(lib_text_find_substring(bytes, "bd") == LIB_NULL);
    char tokens[] = ",a,,b;";
    LIB_TYPES_TEST_CHECK(lib_text_compare(lib_text_token(tokens, ",;"), "a") == 0);
    LIB_TYPES_TEST_CHECK(lib_text_compare(lib_text_token(LIB_NULL, ",;"), "b") == 0);
    LIB_TYPES_TEST_CHECK(lib_text_token(LIB_NULL, ",;") == LIB_NULL);
    LIB_TYPES_TEST_CHECK(lib_pointer_to_uptr(bytes) != 0u);
    LIB_TYPES_TEST_CHECK(lib_uptr_to_pointer(lib_pointer_to_uptr(bytes)) == bytes);
    const lib_status statuses[] = {
        LIB_STATUS_OK, LIB_STATUS_INVALID_ARGUMENT, LIB_STATUS_INVALID_STATE,
        LIB_STATUS_UNSUPPORTED, LIB_STATUS_NO_MEMORY, LIB_STATUS_IO_ERROR,
        LIB_STATUS_INTERNAL_ERROR, LIB_STATUS_LIMIT_EXCEEDED
    };
    for (lib_size i = 0; i < sizeof(statuses) / sizeof(statuses[0]); ++i)
        LIB_TYPES_TEST_CHECK(statuses[i] == (lib_status)i);

    LIB_TYPES_TEST_CHECK(!lib_atomic_flag_test_and_set_explicit(&lock, LIB_MEMORY_ORDER_ACQUIRE));
    LIB_TYPES_TEST_CHECK(lib_atomic_flag_test_and_set_explicit(&lock, LIB_MEMORY_ORDER_ACQUIRE));
    lib_atomic_flag_clear_explicit(&lock, LIB_MEMORY_ORDER_RELEASE);
    LIB_TYPES_TEST_CHECK(!lib_atomic_flag_test_and_set_explicit(&lock, LIB_MEMORY_ORDER_ACQUIRE));
    lib_atomic_i32_initialize(&state, -1);
    LIB_TYPES_TEST_CHECK(lib_atomic_i32_load_explicit(&state, LIB_MEMORY_ORDER_RELAXED) == -1);
    lib_atomic_i32_store_explicit(&state, 9, LIB_MEMORY_ORDER_RELEASE);
    LIB_TYPES_TEST_CHECK(lib_atomic_i32_load_explicit(&state, LIB_MEMORY_ORDER_ACQUIRE) == 9);
    lib_i32 expected_state = -1;
    LIB_TYPES_TEST_CHECK(!lib_atomic_i32_compare_exchange_strong_explicit(&state, &expected_state,
        0, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE));
    LIB_TYPES_TEST_CHECK(expected_state == 9);
    LIB_TYPES_TEST_CHECK(lib_atomic_i32_compare_exchange_strong_explicit(&state, &expected_state,
        0, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE));
    LIB_TYPES_TEST_CHECK(lib_atomic_i32_fetch_add_explicit(&state, 3, LIB_MEMORY_ORDER_SEQ_CST) == 0);
    LIB_TYPES_TEST_CHECK(lib_atomic_i32_exchange_explicit(&state, 7, LIB_MEMORY_ORDER_SEQ_CST) == 3);
    LIB_TYPES_TEST_CHECK(lib_atomic_i32_load_explicit(&state, LIB_MEMORY_ORDER_SEQ_CST) == 7);

    lib_atomic_u32_initialize(&references, 1u);
    LIB_TYPES_TEST_CHECK(lib_atomic_u32_load_explicit(&references, LIB_MEMORY_ORDER_RELAXED) == 1u);
    lib_atomic_u32_store_explicit(&references, LIB_UINT32_MAX,
        LIB_MEMORY_ORDER_RELEASE);
    LIB_TYPES_TEST_CHECK(lib_atomic_u32_fetch_add_explicit(&references, 2u, LIB_MEMORY_ORDER_RELAXED) == LIB_UINT32_MAX);
    LIB_TYPES_TEST_CHECK(lib_atomic_u32_fetch_sub_explicit(&references, 1u, LIB_MEMORY_ORDER_ACQ_REL) == 1u);
    LIB_TYPES_TEST_CHECK(lib_atomic_u32_fetch_sub_explicit(&references, 0x80000000u,
        LIB_MEMORY_ORDER_ACQ_REL) == 0u);
    LIB_TYPES_TEST_CHECK(lib_atomic_u32_load_explicit(&references, LIB_MEMORY_ORDER_ACQUIRE) ==
        0x80000000u);
    identity = 0x100000001ULL;
    expected = 0u;
    LIB_TYPES_TEST_CHECK(!lib_atomic_u64_compare_exchange_weak_explicit(&identity, &expected,
        7u, LIB_MEMORY_ORDER_RELAXED, LIB_MEMORY_ORDER_RELAXED));
    LIB_TYPES_TEST_CHECK(expected == 0x100000001ULL);
    while (!lib_atomic_u64_compare_exchange_weak_explicit(&identity, &expected,
            7u, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE)) { }
    LIB_TYPES_TEST_CHECK(lib_atomic_u64_load_explicit(&identity, LIB_MEMORY_ORDER_ACQUIRE) == 7u);
    lib_atomic_uptr_initialize(&token, 17u);
    expected_token = 0u;
    LIB_TYPES_TEST_CHECK(!lib_atomic_uptr_compare_exchange_strong_explicit(&token,
        &expected_token, 18u, LIB_MEMORY_ORDER_ACQ_REL,
        LIB_MEMORY_ORDER_ACQUIRE));
    LIB_TYPES_TEST_CHECK(expected_token == 17u);
    LIB_TYPES_TEST_CHECK(lib_atomic_uptr_compare_exchange_strong_explicit(&token,
        &expected_token, LIB_UPTR_MAX, LIB_MEMORY_ORDER_SEQ_CST,
        LIB_MEMORY_ORDER_SEQ_CST));
    LIB_TYPES_TEST_CHECK(lib_atomic_uptr_load_explicit(&token, LIB_MEMORY_ORDER_ACQUIRE) ==
        LIB_UPTR_MAX);

    return 0;
}
