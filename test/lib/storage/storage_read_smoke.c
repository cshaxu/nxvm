#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/storage/file.h"

static lib_c_file lib_storage_test_stream;
static const lib_u8 *lib_storage_test_bytes;
static lib_size lib_storage_test_length, lib_storage_test_position, lib_storage_test_reads;

static lib_status lib_storage_test_seek(const lib_storage_file *file, lib_i64 offset, lib_i32 origin)
{
    lib_test_assert(file->stream == &lib_storage_test_stream && origin == LIB_SEEK_SET);
    lib_test_assert(offset >= 0 && (lib_u64)offset <= lib_storage_test_length);
    lib_storage_test_position = (lib_size)offset;
    return LIB_STATUS_OK;
}

static lib_status lib_storage_test_counted_read(const lib_storage_file *file, lib_size size, void *bytes)
{
    ++lib_storage_test_reads;
    lib_test_assert(file->stream == &lib_storage_test_stream);
    lib_test_assert(size <= lib_storage_test_length - lib_storage_test_position);
    lib_memory_copy(bytes, lib_storage_test_bytes + lib_storage_test_position, size);
    lib_storage_test_position += size;
    return LIB_STATUS_OK;
}

#define lib_storage_file_platform_seek lib_storage_test_seek
#define lib_storage_file_read_exact lib_storage_test_counted_read
#include "lib/storage/medium.c"

static lib_status lib_storage_test_changed(void *context, lib_size offset, const lib_u8 *bytes, lib_size count)
{
    if (!context) { lib_test_assert(offset == 2 * LIB_STORAGE_MEDIUM_PAGE_BYTES); return LIB_STATUS_NO_MEMORY; }
    lib_size *pages = context;
    lib_test_assert(offset == (2 + *pages) * 4096 && count == 4096);
    lib_test_assert(bytes[*pages ? 0 : 4095] == 0xac);
    ++*pages;
    return LIB_STATUS_OK;
}

static lib_status lib_storage_test_tail(void *context, lib_size offset, const lib_u8 *bytes, lib_size count)
{
    lib_size *pages = context;
    lib_test_assert(offset == 16 * LIB_STORAGE_MEDIUM_PAGE_BYTES && count == 7);
    lib_test_assert(!lib_memory_compare(bytes, (lib_u8[]){0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31}, count));
    ++*pages;
    return LIB_STATUS_OK;
}

int main(void)
{
    enum { page = LIB_STORAGE_MEDIUM_PAGE_BYTES, length = 16 * page + 7 };
    static lib_u8 expected[length], actual[length];
    lib_storage_medium *medium;
    for (lib_size i = 0; i < length; ++i) expected[i] = (lib_u8)(i / page + i);
    lib_test_assert(lib_storage_medium_create_zero_overlay(length, &medium) == LIB_STATUS_OK);
    static lib_u8 base[length];
    lib_memory_copy(base, expected, length);
    lib_storage_test_bytes = base;
    lib_storage_test_length = length;
    medium->file.stream = &lib_storage_test_stream;

    lib_test_assert(lib_storage_medium_read_at(medium, 0, 16 * page, actual) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_reads == 1 && !lib_memory_compare(actual, expected, 16 * page));

    lib_memory_set(expected + 3 * page - 5, 0xac, 10);
    lib_test_assert(lib_storage_medium_write_at(medium, 3 * page - 5,
        expected + 3 * page - 5, 10) == LIB_STATUS_OK);
    lib_storage_test_reads = 0;
    lib_memory_set(actual, 0, length);
    lib_test_assert(lib_storage_medium_read_at(medium, 11, length - 11, actual + 11) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_reads == 2 && !lib_memory_compare(actual + 11, expected + 11, length - 11));
    lib_test_assert(actual[10] == 0);
    lib_u8 digest[LIB_BASE_SHA256_BYTES], reference[LIB_BASE_SHA256_BYTES];
    lib_base_sha256 *hash;
    lib_storage_test_reads = 0;
    lib_test_assert(lib_storage_medium_base_sha256(medium, lib_storage_test_changed, LIB_NULL,
        digest) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(lib_storage_test_reads == 1);
    lib_storage_test_reads = 0;
    lib_size pages = 0;
    lib_test_assert(lib_storage_medium_base_sha256(medium, lib_storage_test_changed, &pages,
        digest) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_reads == 2 && pages == 2);
    for (lib_size i = 0; i < length; ++i) expected[i] = (lib_u8)(i / page + i);
    lib_test_assert(lib_base_sha256_create(&hash) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_update(hash, expected, length) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sha256_finish(hash, reference) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(digest, reference, sizeof(digest)));
    /* Partial edges keep their old bytes. Complete pages and the short
       last page have no dependency on the old contents. */
    lib_storage_test_reads = 0;
    lib_test_assert(lib_storage_medium_write_at(medium, 6 * page - 1,
        expected, page + 2) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_reads == 2);
    lib_test_assert(lib_storage_medium_fill_at(medium, 9 * page - 1,
        page + 2, 0x31) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_reads == 4);
    lib_test_assert(lib_storage_medium_fill_at(medium, 16 * page, 7, 0x31) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_reads == 4);
    lib_memory_copy(expected + 6 * page - 1, expected, page + 2);
    lib_memory_set(expected + 9 * page - 1, 0x31, page + 2);
    lib_memory_set(expected + 16 * page, 0x31, 7);
    lib_memory_set(expected + 3 * page - 5, 0xac, 10);
    lib_test_assert(lib_storage_medium_read_at(medium, 0, length, actual) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(actual, expected, length));
    /* Restore all complete pages. Only the seven-byte tail still differs. */
    lib_memory_copy(expected, base, 16 * page);
    lib_test_assert(lib_storage_medium_write_at(medium, 0, expected, 16 * page) == LIB_STATUS_OK);
    pages = 0;
    lib_test_assert(lib_storage_medium_base_sha256(medium, lib_storage_test_tail, &pages, digest) == LIB_STATUS_OK);
    lib_test_assert(pages == 1 && !lib_memory_compare(digest, reference, sizeof(digest)));
    medium->file.stream = LIB_NULL;
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK);
    return 0;
}
