#include "fault.h"
#include "lib/storage/file.c"
#include "lib/storage/medium.c"

static void lib_storage_test_medium_lock_modes(const char *path)
{
    for (lib_i32 first_mode = LIB_STORAGE_MEDIUM_DIRECT;
            first_mode <= LIB_STORAGE_MEDIUM_OVERLAY; ++first_mode) {
        lib_storage_medium *first = LIB_NULL;
        lib_test_assert(lib_storage_medium_open(path,
            (lib_storage_medium_mode)first_mode, &first) == LIB_STATUS_OK);
        for (lib_i32 next_mode = LIB_STORAGE_MEDIUM_DIRECT;
                next_mode <= LIB_STORAGE_MEDIUM_OVERLAY; ++next_mode) {
            lib_storage_medium *next = LIB_NULL;
            lib_bool shared = first_mode != LIB_STORAGE_MEDIUM_DIRECT &&
                next_mode != LIB_STORAGE_MEDIUM_DIRECT;
            lib_test_assert(lib_storage_medium_open(path,
                (lib_storage_medium_mode)next_mode, &next) ==
                (shared ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR));
            lib_test_assert((next != LIB_NULL) == shared);
            lib_test_assert(lib_storage_medium_destroy(&next) == LIB_STATUS_OK);
        }
        lib_test_assert(lib_storage_medium_destroy(&first) == LIB_STATUS_OK);
        /* Closing the owning handle releases the restriction, regardless of mode. */
        lib_test_assert(lib_storage_medium_open(path, LIB_STORAGE_MEDIUM_DIRECT,
            &first) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_medium_destroy(&first) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_test_live_allocations == 0u);
    }
}

static void lib_storage_test_medium_replace(const char *path)
{
    lib_test_assert(lib_storage_medium_byte_count(LIB_NULL) == 0u);
    lib_test_assert(lib_storage_medium_destroy(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    for (lib_i32 mode = LIB_STORAGE_MEDIUM_DIRECT; mode <= LIB_STORAGE_MEDIUM_OVERLAY; ++mode) {
        lib_storage_medium *lease = LIB_NULL, *replacement = LIB_NULL, *retired = LIB_NULL;
        lib_test_assert(lib_storage_medium_open(path, (lib_storage_medium_mode)mode, &lease) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_medium_byte_count(lease) == 4u);
        lib_test_assert(lib_storage_medium_create_zero_overlay(4097u, &replacement) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_medium_byte_count(replacement) == 4097u);
        lib_storage_medium *original = lease;
        lib_u32 closed = lib_storage_test_close_calls, live = lib_storage_test_live_allocations;

        /* Every rejected transfer leaves both leases and the output untouched. */
        lib_test_assert(lib_storage_medium_replace(LIB_NULL, replacement, &retired) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_storage_medium_replace(&lease, replacement, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_storage_medium_replace(&lease, replacement, &lease) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_storage_medium_replace(&lease, lease, &retired) == LIB_STATUS_INVALID_ARGUMENT);
        retired = replacement;
        lib_test_assert(lib_storage_medium_replace(&lease, replacement, &retired) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lease == original && retired == replacement);
        retired = LIB_NULL;
        lib_test_assert(lib_storage_test_close_calls == closed && lib_storage_test_live_allocations == live);
        lib_test_assert(lib_storage_medium_replace(&lease, replacement, &retired) == LIB_STATUS_OK);
        lib_test_assert(lease == replacement && retired == original);
        replacement = LIB_NULL; /* Ownership has moved; this is no second lease. */
        lib_test_assert(lib_storage_test_close_calls == closed && lib_storage_test_live_allocations == live);
        lib_test_assert(lib_storage_medium_byte_count(retired) == 4u &&
            retired->mode == (lib_storage_medium_mode)mode);
        lib_u8 byte = 0xffu;
        lib_test_assert(lib_storage_medium_read_at(lease, 4096u, 1u, &byte) == LIB_STATUS_OK && byte == 0u);
        lib_test_assert(lib_storage_medium_read_at(retired, 0u, 1u, &byte) == LIB_STATUS_OK && byte == 'A');
        lib_test_assert(lib_storage_medium_destroy(&retired) == LIB_STATUS_OK && retired == LIB_NULL);

        lib_test_assert(lib_storage_medium_replace(&lease, LIB_NULL, &retired) == LIB_STATUS_OK);
        lib_test_assert(lease == LIB_NULL && lib_storage_medium_byte_count(retired) == 4097u);
        lib_test_assert(lib_storage_medium_destroy(&retired) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_medium_replace(&lease, LIB_NULL, &retired) == LIB_STATUS_OK);
        lib_test_assert(lease == LIB_NULL && retired == LIB_NULL && lib_storage_test_live_allocations == 0u);
        lib_test_assert(lib_storage_medium_open(path, (lib_storage_medium_mode)mode, &replacement) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_medium_replace(&lease, replacement, &retired) == LIB_STATUS_OK);
        replacement = LIB_NULL;
        lib_test_assert(lease != LIB_NULL && retired == LIB_NULL);
        lib_test_assert(lib_storage_medium_destroy(&lease) == LIB_STATUS_OK && lease == LIB_NULL);
        lib_test_assert(lib_storage_test_live_allocations == 0u);
    }
}

static void lib_storage_test_medium_fill(void)
{
    lib_storage_medium medium = { .file = { lib_c_tmpfile() },
        .byte_count = 1024u * 1024u + 7u, .mode = LIB_STORAGE_MEDIUM_DIRECT };
    lib_u8 actual[8192];
    lib_test_assert(medium.file.stream != LIB_NULL);
    lib_storage_test_seek_calls = lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
    lib_test_assert(lib_storage_medium_fill_at(&medium, 0, medium.byte_count, 0x5a) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_seek_calls == 1u && lib_storage_test_write_calls == 2049u && lib_storage_test_flush_calls == 1u);
    lib_c_rewind(medium.file.stream);
    for (lib_size left = medium.byte_count; left != 0u;) {
        lib_size count = left > sizeof(actual) ? sizeof(actual) : left;
        lib_test_assert(lib_c_fread(actual, 1u, count, medium.file.stream) == count);
        for (lib_size i = 0; i < count; ++i) lib_test_assert(actual[i] == 0x5a);
        left -= count;
    }
    lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
    lib_test_assert(lib_storage_medium_fill_at(&medium, 3u, 1024u * 1024u, 0x6b) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_write_calls == 2048u && lib_storage_test_flush_calls == 1u);
    lib_test_assert(lib_storage_medium_read_at(&medium, 2u, 2u, actual) == LIB_STATUS_OK);
    lib_test_assert(actual[0] == 0x5a && actual[1] == 0x6b);
    lib_test_assert(lib_storage_medium_read_at(&medium, medium.byte_count - 5u, 5u, actual) == LIB_STATUS_OK);
    lib_test_assert(actual[0] == 0x6b);
    for (lib_u32 i = 1; i < 5; ++i) lib_test_assert(actual[i] == 0x5a);
    lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
    lib_test_assert(lib_storage_medium_fill_at(&medium, medium.byte_count, 0, 0) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_medium_fill_at(&medium, medium.byte_count, 1, 0) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_medium_fill_at(&medium, (lib_size)-1, 1, 0) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_medium_fill_at(LIB_NULL, 0, 0, 0) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_test_write_calls == 0u && lib_storage_test_flush_calls == 0u);
    lib_test_assert(lib_storage_medium_write_at(&medium, 0, "Z", 1) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_write_calls == 1u && lib_storage_test_flush_calls == 1u);
    for (lib_u32 failure = 1; failure <= 2; ++failure) {
        for (lib_u32 flush_failure = 0u; flush_failure != 2u; ++flush_failure) {
            lib_storage_test_reject_flush = flush_failure != 0u;
            lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
            lib_storage_test_fail_write_at = failure;
            lib_test_assert(lib_storage_medium_fill_at(&medium, 0, 1025u, 0x7c) == LIB_STATUS_IO_ERROR);
            lib_test_assert(lib_storage_test_write_calls == failure && lib_storage_test_flush_calls == 1u);
        }
    }
    lib_storage_test_fail_write_at = 0;
    lib_storage_test_reject_seek = LIB_TRUE;
    lib_storage_test_seek_calls = lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
    lib_test_assert(lib_storage_medium_fill_at(&medium, 3u, 1025u, 0x72) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_storage_test_seek_calls == 1u && lib_storage_test_write_calls == 0u && lib_storage_test_flush_calls == 1u);
    lib_storage_test_reject_seek = LIB_FALSE;
    lib_storage_test_reject_flush = LIB_TRUE;
    lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
    lib_test_assert(lib_storage_medium_fill_at(&medium, 0, 1025u, 0x8d) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_storage_test_write_calls == 3u && lib_storage_test_flush_calls == 1u);
    lib_storage_test_reject_flush = LIB_FALSE;
    lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
    lib_storage_test_fail_write_at = 1;
    lib_test_assert(lib_storage_medium_write_at(&medium, 0, "XYZ", 3) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_storage_test_write_calls == 1u && lib_storage_test_flush_calls == 0u); /* Ordinary write unchanged. */
    lib_storage_test_fail_write_at = 0;
    lib_test_assert(lib_storage_file_close(&medium.file) == LIB_STATUS_OK);
}

static void lib_storage_test_overlay_index(const char *path)
{
    lib_storage_medium *medium = LIB_NULL;
    lib_u8 source[8201], actual[8201];
    for (lib_size i = 0; i < sizeof(source); ++i) source[i] = (lib_u8)(i * 17u + 3u);
    lib_test_assert(lib_storage_medium_page_count((lib_size)-1) ==
        (lib_size)-1 / 4096u + 1u);
    /* Reject the huge index before allocating it; no multi-GiB test memory. */
    lib_storage_test_fail_allocation_at = lib_storage_test_allocation_attempts + 2u;
    lib_test_assert(lib_storage_medium_create_zero_overlay((lib_size)-1, &medium) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(medium == LIB_NULL && lib_storage_test_live_allocations == 0u);
    lib_test_assert(lib_storage_test_last_allocation == lib_storage_medium_page_count((lib_size)-1) * sizeof(void *));
    lib_storage_test_fail_allocation_at = 0u;
    lib_test_assert(lib_storage_medium_create_zero_overlay(0u, &medium) == LIB_STATUS_OK);
    lib_test_assert(medium->pages == LIB_NULL && lib_storage_test_live_allocations == 1u);
    lib_test_assert(lib_storage_medium_read_at(medium, 0, 0, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_medium_write_at(medium, 0, LIB_NULL, 0) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK);
    for (lib_u32 failure = 1; failure <= 5; ++failure) {
        /* Container, index and three pages: every failed create cleans up. */
        lib_storage_test_fail_allocation_at = lib_storage_test_allocation_attempts + failure;
        lib_test_assert(lib_storage_medium_create_overlay(source, sizeof(source), &medium) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(medium == LIB_NULL && lib_storage_test_live_allocations == 0u);
    }
    lib_storage_test_fail_allocation_at = 0u;
    lib_test_assert(lib_storage_medium_create_overlay(source, sizeof(source), &medium) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_medium_read_at(medium, 0, sizeof(actual), actual) == LIB_STATUS_OK);
    lib_test_assert(lib_memory_compare(actual, source, sizeof(actual)) == 0);
    lib_u32 before = lib_storage_test_allocations;
    lib_test_assert(lib_storage_medium_write_at(medium, 4094u, source, 12u) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_allocations == before); /* Existing pages are reused. */
    lib_test_assert(lib_storage_medium_read_at(medium, 4094u, 12u, actual) == LIB_STATUS_OK);
    lib_test_assert(lib_memory_compare(actual, source, 12u) == 0);
    lib_test_assert(lib_storage_medium_read_at(medium, sizeof(source), 1u, actual) == LIB_STATUS_INVALID_ARGUMENT);
    lib_storage_test_flush_calls = 0;
    lib_test_assert(lib_storage_medium_fill_at(medium, 4094u, sizeof(source) - 4094u, 0x3a) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_flush_calls == 0u);
    lib_test_assert(lib_storage_medium_read_at(medium, 0u, sizeof(actual), actual) == LIB_STATUS_OK);
    lib_test_assert(lib_memory_compare(actual, source, 4094u) == 0);
    for (lib_size i = 4094u; i < sizeof(actual); ++i) lib_test_assert(actual[i] == 0x3a);
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK);

    lib_test_assert(lib_storage_medium_create_zero_overlay(sizeof(source), &medium) == LIB_STATUS_OK);
    lib_storage_test_fail_allocation_at = lib_storage_test_allocation_attempts + 2u;
    lib_test_assert(lib_storage_medium_write_at(medium, 4095u, source, 2u) == LIB_STATUS_NO_MEMORY);
    lib_storage_test_fail_allocation_at = 0u;
    lib_test_assert(medium->pages[0] != LIB_NULL && medium->pages[1] == LIB_NULL);
    lib_test_assert(lib_storage_medium_read_at(medium, 4095u, 2u, actual) == LIB_STATUS_OK);
    lib_test_assert(actual[0] == source[0] && actual[1] == 0u); /* Existing partial-write contract. */
    lib_test_assert(lib_storage_medium_write_at(medium, sizeof(source)-1u, source+1, 1u) == LIB_STATUS_OK);
    lib_test_assert(medium->pages[1] == LIB_NULL && medium->pages[2] != LIB_NULL);
    lib_test_assert(lib_storage_medium_read_at(medium, sizeof(source)-1u, 1u, actual) == LIB_STATUS_OK);
    lib_test_assert(actual[0] == source[1]);
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK);

    lib_u32 closed = lib_storage_test_close_calls;
    lib_storage_test_fail_allocation_at = lib_storage_test_allocation_attempts + 2u;
    lib_test_assert(lib_storage_medium_open(path, LIB_STORAGE_MEDIUM_OVERLAY, &medium) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(medium == LIB_NULL && lib_storage_test_live_allocations == 0u && lib_storage_test_close_calls == closed + 1u);
    lib_storage_test_fail_allocation_at = 0u;
    lib_test_assert(lib_storage_medium_open(path, LIB_STORAGE_MEDIUM_OVERLAY, &medium) == LIB_STATUS_OK);
    lib_storage_test_reject_read = LIB_TRUE;
    lib_test_assert(lib_storage_medium_write_at(medium, 0u, source, 1u) == LIB_STATUS_IO_ERROR);
    lib_test_assert(medium->pages[0] == LIB_NULL && lib_storage_test_live_allocations == 2u);
    lib_storage_test_reject_read = LIB_FALSE;
    lib_test_assert(lib_storage_medium_write_at(medium, 0u, source, 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK && lib_storage_test_live_allocations == 0u);

    lib_test_assert(lib_storage_medium_open(path, LIB_STORAGE_MEDIUM_OVERLAY, &medium) == LIB_STATUS_OK);
    lib_storage_test_reject_read = LIB_TRUE;
    lib_test_assert(medium->byte_count <= sizeof(source));
    lib_test_assert(lib_storage_medium_write_at(medium, 0u, source, medium->byte_count) == LIB_STATUS_OK);
    lib_storage_test_reject_read = LIB_FALSE;
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK && lib_storage_test_live_allocations == 0u);
}

static void lib_storage_test_medium_modes(const char *path)
{
    static const lib_u8 payload[] = { 'A', 0u, 'B', '\n' };
    lib_u8 actual[sizeof(payload)];
    void *owned = LIB_NULL;
    lib_size length;
    lib_c_file *file = lib_c_fopen(path, "wb");
    lib_test_assert(file != LIB_NULL);
    lib_test_assert(lib_c_fwrite(payload, 1u, sizeof(payload), file) == sizeof(payload));
    lib_test_assert(lib_c_fclose(file) == 0);
    lib_storage_test_reject_allocation = LIB_TRUE;
    lib_storage_medium *medium = LIB_NULL;
    lib_test_assert(lib_storage_medium_open(path, LIB_STORAGE_MEDIUM_DIRECT, &medium) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(medium == LIB_NULL);
    lib_storage_test_reject_allocation = LIB_FALSE;
    for (lib_i32 mode = LIB_STORAGE_MEDIUM_DIRECT; mode <= LIB_STORAGE_MEDIUM_OVERLAY; ++mode) {
        lib_u32 before = lib_storage_test_allocations;
        lib_test_assert(lib_storage_medium_open(path, (lib_storage_medium_mode)mode, &medium) == LIB_STATUS_OK);
        lib_u32 expected = mode == LIB_STORAGE_MEDIUM_OVERLAY ? 2u : 1u;
        lib_test_assert(lib_storage_test_allocations == before + expected && lib_storage_test_live_allocations == expected);
        lib_test_assert((medium->pages != LIB_NULL) == (mode == LIB_STORAGE_MEDIUM_OVERLAY));
        lib_test_assert(lib_storage_medium_read_at(medium, 0u, sizeof(actual), actual) == LIB_STATUS_OK);
        lib_test_assert(lib_memory_compare(actual, payload, sizeof(payload)) == 0);
        lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
        lib_storage_test_write_calls = lib_storage_test_flush_calls = 0;
        lib_test_assert(lib_storage_medium_fill_at(medium, sizeof(payload), 0u, 0u) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_medium_write_at(medium, sizeof(payload), LIB_NULL, 0u) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_medium_write_at(medium, sizeof(payload) + 1u, LIB_NULL, 0u) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_storage_medium_write_at(medium, 0u, LIB_NULL, 1u) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(lib_storage_test_write_calls == 0 && lib_storage_test_flush_calls == 0);
        lib_test_assert(lib_storage_medium_fill_at(medium, 1u, 2u, 'F') ==
            (mode == LIB_STORAGE_MEDIUM_READONLY ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK));
        lib_test_assert(lib_storage_test_flush_calls == (mode == LIB_STORAGE_MEDIUM_DIRECT ? 1u : 0u));
        lib_test_assert(lib_storage_medium_read_at(medium, 0u, sizeof(actual), actual) == LIB_STATUS_OK);
        lib_test_assert(actual[0] == payload[0] && actual[3] == payload[3]);
        if (mode == LIB_STORAGE_MEDIUM_READONLY) lib_test_assert(lib_memory_compare(actual, payload, sizeof(payload)) == 0);
        else lib_test_assert(actual[1] == 'F' && actual[2] == 'F');
        if (mode == LIB_STORAGE_MEDIUM_DIRECT)
            lib_test_assert(lib_storage_medium_write_at(medium, 0u, payload, sizeof(payload)) == LIB_STATUS_OK);
        lib_u8 changed = 'Z';
        lib_test_assert(lib_storage_medium_write_at(medium, 0u, &changed, 1u) ==
            (mode == LIB_STORAGE_MEDIUM_READONLY ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK));
        if (mode == LIB_STORAGE_MEDIUM_DIRECT)
            lib_test_assert(lib_storage_medium_write_at(medium, 0u, payload, 1u) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK);
        lib_test_assert(lib_storage_test_live_allocations == 0u);
    }
    lib_test_assert(lib_storage_file_read_owned(path, sizeof(payload), &owned, &length) == LIB_STATUS_OK);
    lib_test_assert(lib_memory_compare(owned, payload, length) == 0); /* Overlay did not modify file. */
    lib_release(owned);
}

static void lib_storage_test_medium_lifetime(const char *path)
{
    lib_storage_medium *medium = LIB_NULL;
    lib_u8 actual[4];
    lib_test_assert(lib_storage_medium_create_zero_overlay(sizeof(actual), &medium) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_medium_read_at(medium, 0u, sizeof(actual), actual) == LIB_STATUS_OK);
    for (lib_u32 i = 0u; i < sizeof(actual); ++i) lib_test_assert(actual[i] == 0u);
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_medium_open(path, LIB_STORAGE_MEDIUM_READONLY, &medium) == LIB_STATUS_OK);
    lib_u32 prior = lib_storage_test_close_calls;
    lib_storage_test_reject_close = LIB_TRUE;
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_IO_ERROR);
    lib_test_assert(medium == LIB_NULL && lib_storage_test_close_calls == prior + 1);
    lib_test_assert(lib_storage_medium_destroy(&medium) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_test_close_calls == prior + 1); /* Consumed close must never be retried. */
    lib_storage_test_reject_close = LIB_FALSE;
}

int main(void)
{
    const char *path = "storage-medium.bin";
    lib_storage_medium *medium = LIB_NULL;
    lib_storage_test_medium_modes(path);
    lib_storage_medium_mode selected = LIB_STORAGE_MEDIUM_DIRECT;
    lib_test_assert(!lib_storage_mode_parse("OVERLAY", LIB_FALSE, &selected));
    lib_test_assert(selected == LIB_STORAGE_MEDIUM_DIRECT);
    lib_test_assert(lib_storage_mode_parse("Overlay", LIB_TRUE, &selected));
    lib_test_assert(selected == LIB_STORAGE_MEDIUM_OVERLAY);
    lib_test_assert(lib_storage_mode_parse("readonly", LIB_FALSE, &selected));
    lib_test_assert(selected == LIB_STORAGE_MEDIUM_READONLY);
    lib_test_assert(lib_storage_mode_parse("direct", LIB_FALSE, &selected));
    lib_test_assert(selected == LIB_STORAGE_MEDIUM_DIRECT);
    lib_test_assert(!lib_storage_mode_parse("ro", LIB_TRUE, &selected));
    lib_storage_test_medium_lifetime(path);
    lib_storage_test_medium_lock_modes(path);
    lib_storage_test_medium_replace(path);
    lib_storage_test_medium_fill();
    lib_storage_test_overlay_index(path);
    lib_test_assert(lib_storage_test_cleanup_file(path));
    for (lib_i32 mode = LIB_STORAGE_MEDIUM_DIRECT; mode <= LIB_STORAGE_MEDIUM_OVERLAY; ++mode) {
        lib_test_assert(lib_storage_medium_open(path, (lib_storage_medium_mode)mode, &medium) == LIB_STATUS_IO_ERROR);
        lib_test_assert(medium == LIB_NULL && lib_storage_test_live_allocations == 0u);
    }
    return 0;
}
