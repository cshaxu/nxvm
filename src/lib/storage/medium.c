#include "lib/types/memory_interface.h"

#include "lib/storage/file.h"
#include "lib/storage/medium_interface.h"

#define LIB_STORAGE_MEDIUM_PAGE_BYTES 4096u

typedef struct lib_storage_medium_page {
    lib_u8 bytes[LIB_STORAGE_MEDIUM_PAGE_BYTES];
} lib_storage_medium_page;

struct lib_storage_medium {
    lib_storage_file file;
    lib_storage_medium_page **pages;
    lib_size byte_count;
    lib_storage_medium_mode mode;
};

static lib_size lib_storage_medium_page_count(lib_size byte_count)
{
    return byte_count / LIB_STORAGE_MEDIUM_PAGE_BYTES +
        (byte_count % LIB_STORAGE_MEDIUM_PAGE_BYTES != 0u);
}

static lib_status lib_storage_medium_create(const char *path, lib_size byte_count,
    lib_storage_medium_mode mode, lib_storage_medium **out_medium)
{
    lib_storage_medium *medium = lib_allocate_zero(1u, sizeof(*medium));
    lib_status status = LIB_STATUS_OK;

    if (medium == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    medium->mode = mode;
    if (path != LIB_NULL)
        status = lib_storage_file_open_sized(path, mode == LIB_STORAGE_MEDIUM_DIRECT,
            LIB_SIZE_MAX, &medium->file, &medium->byte_count);
    else medium->byte_count = byte_count;
    if (status == LIB_STATUS_OK && mode == LIB_STORAGE_MEDIUM_OVERLAY &&
        medium->byte_count != 0u) {
        medium->pages = lib_allocate_zero(lib_storage_medium_page_count(medium->byte_count),
            sizeof(*medium->pages));
        if (medium->pages == LIB_NULL) status = LIB_STATUS_NO_MEMORY;
    }
    if (status != LIB_STATUS_OK) {
        (void)lib_storage_medium_destroy(&medium);
        return status;
    }
    *out_medium = medium;
    return LIB_STATUS_OK;
}

lib_status lib_storage_medium_open(const char *path, lib_storage_medium_mode mode,
    lib_storage_medium **out_medium)
{
    if (out_medium == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_medium = LIB_NULL;
    if (path == LIB_NULL || mode < LIB_STORAGE_MEDIUM_DIRECT ||
        mode > LIB_STORAGE_MEDIUM_OVERLAY)
        return LIB_STATUS_INVALID_ARGUMENT;
    return lib_storage_medium_create(path, 0u, mode, out_medium);
}

lib_status lib_storage_medium_create_overlay(const void *bytes, lib_size byte_count,
    lib_storage_medium **out_medium)
{
    lib_status status;

    if (out_medium == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_medium = LIB_NULL;
    if (byte_count != 0u && bytes == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_medium_create(LIB_NULL, byte_count,
        LIB_STORAGE_MEDIUM_OVERLAY, out_medium);
    if (status != LIB_STATUS_OK || byte_count == 0u) return status;
    status = lib_storage_medium_write_at(*out_medium, 0u, bytes, byte_count);
    if (status != LIB_STATUS_OK) lib_storage_medium_destroy(out_medium);
    return status;
}

lib_status lib_storage_medium_create_zero_overlay(lib_size byte_count,
    lib_storage_medium **out_medium)
{
    if (out_medium == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_medium = LIB_NULL;
    return lib_storage_medium_create(LIB_NULL, byte_count,
        LIB_STORAGE_MEDIUM_OVERLAY, out_medium);
}

lib_status lib_storage_medium_destroy(lib_storage_medium **medium)
{
    lib_storage_medium *value;
    lib_status status;

    if (medium == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    value = *medium;
    *medium = LIB_NULL;
    if (value == LIB_NULL) return LIB_STATUS_OK;
    status = lib_storage_file_close(&value->file);
    if (value->pages != LIB_NULL) {
        lib_size count = lib_storage_medium_page_count(value->byte_count);
        for (lib_size index = 0; index < count; ++index)
            lib_release(value->pages[index]);
        lib_release(value->pages);
    }
    lib_release(value);
    return status;
}

lib_size lib_storage_medium_byte_count(const lib_storage_medium *medium)
{ return medium == LIB_NULL ? 0u : medium->byte_count; }

static lib_bool lib_storage_medium_contains(const lib_storage_medium *medium,
    lib_size offset, lib_size byte_count)
{
    return medium != LIB_NULL && offset <= medium->byte_count &&
        byte_count <= medium->byte_count - offset;
}

static lib_status lib_storage_medium_read_base(const lib_storage_medium *medium,
    lib_size offset, lib_size byte_count, void *out_bytes)
{
    if (byte_count == 0u) return LIB_STATUS_OK;
    if (medium->file.stream == LIB_NULL) {
        lib_memory_set(out_bytes, 0, byte_count);
        return LIB_STATUS_OK;
    }
    lib_status status = lib_storage_file_platform_seek(&medium->file, (lib_i64)offset, LIB_SEEK_SET);
    if (status != LIB_STATUS_OK) return status;
    return lib_storage_file_read_exact(&medium->file, byte_count, out_bytes);
}

static lib_status lib_storage_medium_visit_changes(const lib_storage_medium *medium, lib_size offset,
    const lib_u8 *base, lib_size size, lib_storage_changed_page visit, void *context)
{
    for (lib_size i = 0; i < size; i += LIB_STORAGE_MEDIUM_PAGE_BYTES) {
        const lib_storage_medium_page *page = medium->pages[(offset + i) / LIB_STORAGE_MEDIUM_PAGE_BYTES];
        if (page == LIB_NULL) continue;
        lib_size count = size - i;
        if (count > LIB_STORAGE_MEDIUM_PAGE_BYTES) count = LIB_STORAGE_MEDIUM_PAGE_BYTES;
        if (lib_memory_compare(page->bytes, base + i, count) != 0) {
            lib_status status = visit(context, offset + i, page->bytes, count);
            if (status != LIB_STATUS_OK) return status;
        }
    }
    return LIB_STATUS_OK;
}

lib_status lib_storage_medium_base_sha256(const lib_storage_medium *medium,
    lib_storage_changed_page visit, void *context, lib_u8 out_digest[LIB_BASE_SHA256_BYTES])
{
    lib_u8 buffer[16 * LIB_STORAGE_MEDIUM_PAGE_BYTES];
    lib_base_sha256 *hash;
    if (medium == LIB_NULL || out_digest == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_status status = lib_base_sha256_create(&hash);
    if (status != LIB_STATUS_OK) return status;
    for (lib_size offset = 0; offset < medium->byte_count && status == LIB_STATUS_OK;) {
        lib_size count = medium->byte_count - offset;
        if (count > sizeof(buffer)) count = sizeof(buffer);
        status = lib_storage_medium_read_base(medium, offset, count, buffer);
        if (status == LIB_STATUS_OK) status = lib_base_sha256_update(hash, buffer, count);
        if (status == LIB_STATUS_OK && visit && medium->pages)
            status = lib_storage_medium_visit_changes(medium, offset, buffer, count, visit, context);
        offset += count;
    }
    if (status == LIB_STATUS_OK) return lib_base_sha256_finish(hash, out_digest);
    lib_base_sha256_finish(hash, LIB_NULL);
    return status;
}

static lib_status lib_storage_medium_page_for_write(lib_storage_medium *medium,
    lib_size index, lib_size written, lib_storage_medium_page **out_page)
{
    lib_storage_medium_page *page = medium->pages[index];
    lib_size offset;
    lib_size count;

    if (page != LIB_NULL) {
        *out_page = page;
        return LIB_STATUS_OK;
    }
    /* Caller range validation already bounds the derived page index. */
    page = lib_allocate(sizeof(*page));
    if (page == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    offset = index * LIB_STORAGE_MEDIUM_PAGE_BYTES;
    count = medium->byte_count - offset;
    if (count > LIB_STORAGE_MEDIUM_PAGE_BYTES) count = LIB_STORAGE_MEDIUM_PAGE_BYTES;
    if (written < count) {
        lib_status status = lib_storage_medium_read_base(medium, offset, count, page->bytes);
        if (status != LIB_STATUS_OK) {
            lib_release(page);
            return status;
        }
    }
    medium->pages[index] = page;
    *out_page = page;
    return LIB_STATUS_OK;
}

lib_status lib_storage_medium_read_at(const lib_storage_medium *medium,
    lib_size offset, lib_size byte_count, void *out_bytes)
{
    lib_u8 *cursor = out_bytes;

    if (!lib_storage_medium_contains(medium, offset, byte_count) || (byte_count && !out_bytes))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (medium->mode != LIB_STORAGE_MEDIUM_OVERLAY)
        return lib_storage_medium_read_base(medium, offset, byte_count, out_bytes);
    while (byte_count != 0u) {
        lib_size page_index = offset / LIB_STORAGE_MEDIUM_PAGE_BYTES;
        lib_size page_offset = offset % LIB_STORAGE_MEDIUM_PAGE_BYTES;
        lib_size count = LIB_STORAGE_MEDIUM_PAGE_BYTES - page_offset;
        lib_storage_medium_page *page;

        if (count > byte_count) count = byte_count;
        page = medium->pages[page_index];
        if (page != LIB_NULL) lib_memory_copy(cursor, page->bytes + page_offset, count);
        else {
            while (count < byte_count && medium->pages[page_index + 1] == LIB_NULL) {
                lib_size left = byte_count - count;
                count += left < LIB_STORAGE_MEDIUM_PAGE_BYTES ? left : LIB_STORAGE_MEDIUM_PAGE_BYTES;
                ++page_index;
            }
            lib_status status = lib_storage_medium_read_base(medium, offset, count, cursor);
            if (status != LIB_STATUS_OK) return status;
        }
        cursor += count;
        offset += count;
        byte_count -= count;
    }
    return LIB_STATUS_OK;
}

static lib_status lib_storage_medium_write_direct(lib_storage_medium *medium, lib_size offset,
    const void *bytes, lib_size count)
{
    lib_status status = lib_storage_file_platform_seek(&medium->file, (lib_i64)offset, LIB_SEEK_SET);
    if (status == LIB_STATUS_OK)
        status = lib_storage_file_write_exact(&medium->file, bytes, count, LIB_NULL);
    return status;
}

static lib_status lib_storage_medium_write_overlay(lib_storage_medium *medium, lib_size offset,
    const lib_u8 *cursor, lib_size byte_count, lib_u8 fill)
{
    while (byte_count != 0u) {
        lib_size page_index = offset / LIB_STORAGE_MEDIUM_PAGE_BYTES;
        lib_size page_offset = offset % LIB_STORAGE_MEDIUM_PAGE_BYTES;
        lib_size count = LIB_STORAGE_MEDIUM_PAGE_BYTES - page_offset;
        lib_storage_medium_page *page;

        if (count > byte_count) count = byte_count;
        lib_status status = lib_storage_medium_page_for_write(medium, page_index, count, &page);
        if (status != LIB_STATUS_OK) return status;
        if (cursor) {
            lib_memory_copy(page->bytes + page_offset, cursor, count);
            cursor += count;
        } else lib_memory_set(page->bytes + page_offset, fill, count);
        offset += count;
        byte_count -= count;
    }
    return LIB_STATUS_OK;
}

static lib_status lib_storage_medium_fill_direct(lib_storage_medium *medium, lib_size offset,
    lib_size byte_count, lib_u8 value)
{
    lib_u8 buffer[512];
    lib_status status = lib_storage_file_platform_seek(&medium->file, (lib_i64)offset, LIB_SEEK_SET);
    lib_memory_set(buffer, value, sizeof(buffer));
    while (status == LIB_STATUS_OK && byte_count != 0u) {
        lib_size count = byte_count > sizeof(buffer) ? sizeof(buffer) : byte_count;
        status = lib_storage_file_write_exact(&medium->file, buffer, count, LIB_NULL);
        byte_count -= count;
    }
    /* Flush partial writes too; preserve the first write error. */
    lib_status flush_status = lib_storage_file_flush(&medium->file);
    if (status == LIB_STATUS_OK) status = flush_status;
    return status;
}

/* A null source denotes fill after the public write has checked its input. */
static lib_status lib_storage_medium_write(lib_storage_medium *medium, lib_size offset,
    const void *bytes, lib_size count, lib_u8 fill)
{
    if (!lib_storage_medium_contains(medium, offset, count)) return LIB_STATUS_INVALID_ARGUMENT;
    if (count == 0u) return LIB_STATUS_OK;
    if (medium->mode == LIB_STORAGE_MEDIUM_READONLY) return LIB_STATUS_INVALID_STATE;
    if (medium->mode == LIB_STORAGE_MEDIUM_OVERLAY)
        return lib_storage_medium_write_overlay(medium, offset, bytes, count, fill);
    if (!bytes) return lib_storage_medium_fill_direct(medium, offset, count, fill);
    lib_status status = lib_storage_medium_write_direct(medium, offset, bytes, count);
    return status == LIB_STATUS_OK ? lib_storage_file_flush(&medium->file) : status;
}

lib_status lib_storage_medium_write_at(lib_storage_medium *medium,
    lib_size offset, const void *bytes, lib_size byte_count)
{
    if (byte_count && !bytes) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_storage_medium_write(medium, offset, bytes, byte_count, 0);
}

lib_status lib_storage_medium_fill_at(lib_storage_medium *medium,
    lib_size offset, lib_size byte_count, lib_u8 value)
{
    return lib_storage_medium_write(medium, offset, LIB_NULL, byte_count, value);
}

lib_status lib_storage_medium_replace(lib_storage_medium **lease,
    lib_storage_medium *replacement, lib_storage_medium **out_retired)
{
    if (lease == LIB_NULL || out_retired == LIB_NULL || lease == out_retired ||
        *out_retired != LIB_NULL || (replacement != LIB_NULL && *lease == replacement))
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_retired = *lease;
    *lease = replacement;
    return LIB_STATUS_OK;
}
