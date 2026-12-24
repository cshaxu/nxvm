#include "lib/types/memory_interface.h"
#include "lib/base/sha256_interface.h"
#include "lib/types/os_sha256_interface.h"

struct lib_base_sha256 {
    lib_win32_algorithm algorithm;
    lib_win32_hash handle;
};

lib_status lib_base_sha256_create(lib_base_sha256 **out_hash)
{
    *out_hash = LIB_NULL;
    lib_base_sha256 *hash = lib_allocate(sizeof(*hash));
    if (hash == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (lib_win32_open_algorithm(&hash->algorithm, LIB_WIN32_SHA256, LIB_NULL, 0) == 0) {
        if (lib_win32_create_hash(hash->algorithm, &hash->handle, LIB_NULL, 0, LIB_NULL, 0, 0) == 0) {
            *out_hash = hash;
            return LIB_STATUS_OK;
        }
        lib_win32_close_algorithm(hash->algorithm, 0);
    }
    lib_release(hash);
    return LIB_STATUS_IO_ERROR;
}

lib_status lib_base_sha256_update(lib_base_sha256 *hash, const lib_u8 *bytes, lib_size count)
{
    while (count) {
        lib_u32 n = count > LIB_UINT32_MAX ? LIB_UINT32_MAX : (lib_u32)count;
        if (lib_win32_hash_data(hash->handle, (lib_u8 *)bytes, n, 0) != 0)
            return LIB_STATUS_IO_ERROR;
        bytes += n;
        count -= n;
    }
    return LIB_STATUS_OK;
}

lib_status lib_base_sha256_finish(lib_base_sha256 *hash, lib_u8 out_digest[LIB_BASE_SHA256_BYTES])
{
    lib_status status = LIB_STATUS_OK;
    if (out_digest && lib_win32_finish_hash(hash->handle, out_digest, LIB_BASE_SHA256_BYTES, 0) != 0)
        status = LIB_STATUS_IO_ERROR;
    lib_win32_destroy_hash(hash->handle);
    lib_win32_close_algorithm(hash->algorithm, 0);
    lib_release(hash);
    return status;
}
