/* Frozen, profile-neutral guest media-provider contract. */
#ifndef X86_NXVM_BOARD_MEDIA_INTERFACE_H
#define X86_NXVM_BOARD_MEDIA_INTERFACE_H
#include "lib/types/scalar_interface.h"


#define X86_NXVM_BOARD_MEDIA_MAX_DEVICES 4u
#define X86_NXVM_BOARD_MEDIA_ID_INVALID 0u

typedef lib_u32 x86_nxvm_board_media_id;

typedef enum x86_nxvm_board_media_result {
    X86_NXVM_BOARD_MEDIA_RESULT_OK = 0,
    X86_NXVM_BOARD_MEDIA_RESULT_ABSENT,
    X86_NXVM_BOARD_MEDIA_RESULT_CHANGED,
    X86_NXVM_BOARD_MEDIA_RESULT_READ_ONLY,
    X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE,
    X86_NXVM_BOARD_MEDIA_RESULT_TRANSIENT,
    X86_NXVM_BOARD_MEDIA_RESULT_PERMANENT,
    X86_NXVM_BOARD_MEDIA_RESULT_UNSUPPORTED,
    X86_NXVM_BOARD_MEDIA_RESULT_BAD_TRACK
} x86_nxvm_board_media_result;

typedef enum x86_nxvm_board_media_capability {
    X86_NXVM_BOARD_MEDIA_CAPABILITY_REMOVABLE = 0x0001u,
    X86_NXVM_BOARD_MEDIA_CAPABILITY_READ_ONLY = 0x0002u,
    X86_NXVM_BOARD_MEDIA_CAPABILITY_FLUSHABLE = 0x0004u,
    X86_NXVM_BOARD_MEDIA_CAPABILITY_GEOMETRY_KNOWN = 0x0008u,
    X86_NXVM_BOARD_MEDIA_CAPABILITY_CHANGE_DETECTABLE = 0x0010u,
    X86_NXVM_BOARD_MEDIA_CAPABILITY_FORMATTABLE = 0x0020u,
    X86_NXVM_BOARD_MEDIA_CAPABILITY_ADDRESS_MARKS = 0x0040u
} x86_nxvm_board_media_capability;

typedef enum x86_nxvm_board_media_address_mark {
    X86_NXVM_BOARD_MEDIA_ADDRESS_MARK_DATA = 0,
    X86_NXVM_BOARD_MEDIA_ADDRESS_MARK_DELETED_DATA
} x86_nxvm_board_media_address_mark;

typedef struct x86_nxvm_board_media_geometry {
    lib_u64 logical_sector_count;
    lib_u32 bytes_per_sector;
    lib_u32 cylinders;
    lib_u32 heads;
    lib_u32 sectors_per_track;
} x86_nxvm_board_media_geometry;

typedef struct x86_nxvm_board_media_info {
    x86_nxvm_board_media_id id;
    lib_u64 generation;
    lib_u32 capabilities;
    lib_u8 present;
    x86_nxvm_board_media_geometry geometry;
} x86_nxvm_board_media_info;

/* HDD record facts live with the installed medium, not its controller.
 * Missing ECC is explicit; it is never represented by four zero bytes. */
typedef struct x86_nxvm_board_media_record {
    lib_u8 data[512];
    lib_u8 ecc[4];
    lib_bool ecc_present;
} x86_nxvm_board_media_record;

/* IDs are zero-based logical offsets, listed in physical track order.
 * Metadata belongs to the installed lease; byte writes do not clear bad flags. */
typedef struct x86_nxvm_board_media_track {
    lib_u64 first_sector;
    lib_u32 sector_count;
    lib_u8 ids[256];
    lib_bool bad[256];
    lib_u8 fill;
    lib_bool fill_payload;
} x86_nxvm_board_media_track;

typedef x86_nxvm_board_media_result (*x86_nxvm_board_media_query_provider)(
    void *context, x86_nxvm_board_media_info *out_info);
typedef x86_nxvm_board_media_result (*x86_nxvm_board_media_read_provider)(
    void *context, lib_u64 offset, void *buffer, lib_u32 byte_count);
typedef x86_nxvm_board_media_result (*x86_nxvm_board_media_write_provider)(
    void *context, lib_u64 offset, const void *buffer, lib_u32 byte_count);
typedef x86_nxvm_board_media_result (*x86_nxvm_board_media_format_provider)(
    void *context, lib_u64 logical_sector, lib_u32 sector_count, lib_u8 fill);
typedef x86_nxvm_board_media_result (*x86_nxvm_board_media_flush_provider)(
    void *context);
typedef x86_nxvm_board_media_result (*x86_nxvm_board_media_get_address_mark_provider)(
    void *context, lib_u64 logical_sector,
    x86_nxvm_board_media_address_mark *out_mark);
typedef x86_nxvm_board_media_result (*x86_nxvm_board_media_set_address_mark_provider)(
    void *context, lib_u64 logical_sector,
    x86_nxvm_board_media_address_mark mark);

typedef struct x86_nxvm_board_media_provider {
    x86_nxvm_board_media_query_provider query;
    x86_nxvm_board_media_read_provider read_bytes;
    x86_nxvm_board_media_write_provider write_bytes;
    x86_nxvm_board_media_format_provider format_sectors;
    x86_nxvm_board_media_flush_provider flush;
    x86_nxvm_board_media_get_address_mark_provider get_address_mark;
    x86_nxvm_board_media_set_address_mark_provider set_address_mark;
    x86_nxvm_board_media_result (*read_record)(void *context, lib_u64 sector,
        x86_nxvm_board_media_record *out_record);
    x86_nxvm_board_media_result (*write_record)(void *context, lib_u64 sector,
        const x86_nxvm_board_media_record *record);
    x86_nxvm_board_media_result (*format_track)(void *context,
        const x86_nxvm_board_media_track *track);
} x86_nxvm_board_media_provider;

typedef struct x86_nxvm_board_media_registry x86_nxvm_board_media_registry;

lib_status x86_nxvm_board_media_registry_create(x86_nxvm_board_media_registry **out_registry);
lib_status x86_nxvm_board_media_registry_bind(x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, void *context,
    const x86_nxvm_board_media_provider *provider);
lib_status x86_nxvm_board_media_registry_freeze(x86_nxvm_board_media_registry *registry);
void x86_nxvm_board_media_registry_destroy(x86_nxvm_board_media_registry *registry);

lib_status x86_nxvm_board_media_query(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, x86_nxvm_board_media_info *out_info,
    x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_read_bytes(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 offset, void *buffer, lib_u32 byte_count,
    x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_write_bytes(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 offset, const void *buffer,
    lib_u32 byte_count, x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_read_sectors(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    void *buffer, x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_write_sectors(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    const void *buffer, x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_format_sectors(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    lib_u8 fill, x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_flush(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_get_address_mark(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 logical_sector,
    x86_nxvm_board_media_address_mark *out_mark, x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_set_address_mark(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 logical_sector,
    x86_nxvm_board_media_address_mark mark, x86_nxvm_board_media_result *out_result);

/* One 512-byte HDD record. Output is published only after a successful read.
 * Byte-only providers have no ECC; writes carrying ECC require record support. */
lib_status x86_nxvm_board_media_read_record(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 sector, x86_nxvm_board_media_record *out_record,
    x86_nxvm_board_media_result *out_result);
lib_status x86_nxvm_board_media_write_record(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, lib_u64 sector, const x86_nxvm_board_media_record *record,
    x86_nxvm_board_media_result *out_result);

lib_status x86_nxvm_board_media_format_track(const x86_nxvm_board_media_registry *registry,
    x86_nxvm_board_media_id id, const x86_nxvm_board_media_track *track,
    x86_nxvm_board_media_result *out_result);

#endif
