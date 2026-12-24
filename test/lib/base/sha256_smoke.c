#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/base/sha256_interface.h"

int main(void)
{
    static const lib_u8 expected[32] = {
        0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,
        0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad
    };
    static const lib_u8 long_expected[32] = {
        0xcd,0xc7,0x6e,0x5c,0x99,0x14,0xfb,0x92,0x81,0xa1,0xc7,0xe2,0x84,0xd7,0x3e,0x67,
        0xf1,0x80,0x9a,0x48,0xa4,0x97,0x20,0x0e,0x04,0x6d,0x39,0xcc,0xc7,0x11,0x2c,0xd0
    };
    lib_base_sha256 *hash, *empty_stream;
    lib_u8 digest[LIB_BASE_SHA256_BYTES], block[1000];
    lib_test_assert(lib_base_sha256_create(&hash) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_update(hash, (const lib_u8 *)"a", 1) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_update(hash, LIB_NULL, 0) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_create(&empty_stream) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_update(hash, (const lib_u8 *)"bc", 2) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_finish(hash, digest) == LIB_STATUS_OK);
    lib_test_assert(lib_memory_compare(digest, expected, sizeof(digest)) == 0);
    lib_test_assert(lib_base_sha256_create(&hash) == LIB_STATUS_OK);
    lib_memory_set(block, 'a', sizeof(block));
    for (lib_size i = 0; i < 1000; ++i)
        lib_test_assert(lib_base_sha256_update(hash, block, sizeof(block)) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_finish(hash, digest) == LIB_STATUS_OK);
    lib_test_assert(lib_memory_compare(digest, long_expected, sizeof(digest)) == 0);
    static const lib_u8 empty[32] = {
        0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,
        0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55
    };
    lib_test_assert(lib_base_sha256_finish(empty_stream, digest) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(digest, empty, sizeof(digest)));
    lib_test_assert(lib_base_sha256_create(&hash) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_finish(hash, LIB_NULL) == LIB_STATUS_OK);
    return 0;
}
