/* Frozen, profile-neutral guest media-provider contract. */
#ifndef NXVM_BOARD_MEDIA_INTERFACE_H
#define NXVM_BOARD_MEDIA_INTERFACE_H
#include "lib/types/scalar_interface.h"


#define NXVM_BOARD_MEDIA_MAX_DEVICES 4u
#define NXVM_BOARD_MEDIA_ID_INVALID 0u

typedef lib_u32 nxvm_board_media_id;

typedef enum nxvm_board_media_result {
    NXVM_BOARD_MEDIA_RESULT_OK = 0,
    NXVM_BOARD_MEDIA_RESULT_ABSENT,
    NXVM_BOARD_MEDIA_RESULT_CHANGED,
    NXVM_BOARD_MEDIA_RESULT_READ_ONLY,
    NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE,
    NXVM_BOARD_MEDIA_RESULT_TRANSIENT,
    NXVM_BOARD_MEDIA_RESULT_PERMANENT,
    NXVM_BOARD_MEDIA_RESULT_UNSUPPORTED,
    NXVM_BOARD_MEDIA_RESULT_BAD_TRACK
} nxvm_board_media_result;

typedef enum nxvm_board_media_capability {
    NXVM_BOARD_MEDIA_CAPABILITY_REMOVABLE = 0x0001u,
    NXVM_BOARD_MEDIA_CAPABILITY_READ_ONLY = 0x0002u,
    NXVM_BOARD_MEDIA_CAPABILITY_FLUSHABLE = 0x0004u,
    NXVM_BOARD_MEDIA_CAPABILITY_GEOMETRY_KNOWN = 0x0008u,
    NXVM_BOARD_MEDIA_CAPABILITY_CHANGE_DETECTABLE = 0x0010u,
    NXVM_BOARD_MEDIA_CAPABILITY_FORMATTABLE = 0x0020u,
    NXVM_BOARD_MEDIA_CAPABILITY_ADDRESS_MARKS = 0x0040u
} nxvm_board_media_capability;

typedef enum nxvm_board_media_address_mark {
    NXVM_BOARD_MEDIA_ADDRESS_MARK_DATA = 0,
    NXVM_BOARD_MEDIA_ADDRESS_MARK_DELETED_DATA
} nxvm_board_media_address_mark;

typedef struct nxvm_board_media_geometry {
    lib_u64 logical_sector_count;
    lib_u32 bytes_per_sector;
    lib_u32 cylinders;
    lib_u32 heads;
    lib_u32 sectors_per_track;
} nxvm_board_media_geometry;

typedef struct nxvm_board_media_info {
    nxvm_board_media_id id;
    lib_u64 generation;
    lib_u32 capabilities;
    lib_u8 present;
    nxvm_board_media_geometry geometry;
} nxvm_board_media_info;

/* HDD record facts live with the installed medium, not its controller.
 * Missing ECC is explicit; it is never represented by four zero bytes. */
typedef struct nxvm_board_media_record {
    lib_u8 data[512];
    lib_u8 ecc[4];
    lib_bool ecc_present;
} nxvm_board_media_record;

/* IDs are zero-based logical offsets, listed in physical track order.
 * Metadata belongs to the installed lease; byte writes do not clear bad flags. */
typedef struct nxvm_board_media_track {
    lib_u64 first_sector;
    lib_u32 sector_count;
    lib_u8 ids[256];
    lib_bool bad[256];
    lib_u8 fill;
    lib_bool fill_payload;
} nxvm_board_media_track;

typedef nxvm_board_media_result (*nxvm_board_media_query_provider)(
    void *context, nxvm_board_media_info *out_info);
typedef nxvm_board_media_result (*nxvm_board_media_read_provider)(
    void *context, lib_u64 offset, void *buffer, lib_u32 byte_count);
typedef nxvm_board_media_result (*nxvm_board_media_write_provider)(
    void *context, lib_u64 offset, const void *buffer, lib_u32 byte_count);
typedef nxvm_board_media_result (*nxvm_board_media_format_provider)(
    void *context, lib_u64 logical_sector, lib_u32 sector_count, lib_u8 fill);
typedef nxvm_board_media_result (*nxvm_board_media_flush_provider)(
    void *context);
typedef nxvm_board_media_result (*nxvm_board_media_get_address_mark_provider)(
    void *context, lib_u64 logical_sector,
    nxvm_board_media_address_mark *out_mark);
typedef nxvm_board_media_result (*nxvm_board_media_set_address_mark_provider)(
    void *context, lib_u64 logical_sector,
    nxvm_board_media_address_mark mark);

typedef struct nxvm_board_media_provider {
    nxvm_board_media_query_provider query;
    nxvm_board_media_read_provider read_bytes;
    nxvm_board_media_write_provider write_bytes;
    nxvm_board_media_format_provider format_sectors;
    nxvm_board_media_flush_provider flush;
    nxvm_board_media_get_address_mark_provider get_address_mark;
    nxvm_board_media_set_address_mark_provider set_address_mark;
    nxvm_board_media_result (*read_record)(void *context, lib_u64 sector,
        nxvm_board_media_record *out_record);
    nxvm_board_media_result (*write_record)(void *context, lib_u64 sector,
        const nxvm_board_media_record *record);
    nxvm_board_media_result (*format_track)(void *context,
        const nxvm_board_media_track *track);
} nxvm_board_media_provider;

typedef struct nxvm_board_media_registry nxvm_board_media_registry;

lib_status nxvm_board_media_registry_create(nxvm_board_media_registry **out_registry);
lib_status nxvm_board_media_registry_bind(nxvm_board_media_registry *registry,
    nxvm_board_media_id id, void *context,
    const nxvm_board_media_provider *provider);
lib_status nxvm_board_media_registry_freeze(nxvm_board_media_registry *registry);
void nxvm_board_media_registry_destroy(nxvm_board_media_registry *registry);

lib_status nxvm_board_media_query(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, nxvm_board_media_info *out_info,
    nxvm_board_media_result *out_result);
lib_status nxvm_board_media_read_bytes(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 offset, void *buffer, lib_u32 byte_count,
    nxvm_board_media_result *out_result);
lib_status nxvm_board_media_write_bytes(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 offset, const void *buffer,
    lib_u32 byte_count, nxvm_board_media_result *out_result);
lib_status nxvm_board_media_read_sectors(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    void *buffer, nxvm_board_media_result *out_result);
lib_status nxvm_board_media_write_sectors(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    const void *buffer, nxvm_board_media_result *out_result);
lib_status nxvm_board_media_format_sectors(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    lib_u8 fill, nxvm_board_media_result *out_result);
lib_status nxvm_board_media_flush(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, nxvm_board_media_result *out_result);
lib_status nxvm_board_media_get_address_mark(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 logical_sector,
    nxvm_board_media_address_mark *out_mark, nxvm_board_media_result *out_result);
lib_status nxvm_board_media_set_address_mark(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 logical_sector,
    nxvm_board_media_address_mark mark, nxvm_board_media_result *out_result);

/* One 512-byte HDD record. Output is published only after a successful read.
 * Byte-only providers have no ECC; writes carrying ECC require record support. */
lib_status nxvm_board_media_read_record(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 sector, nxvm_board_media_record *out_record,
    nxvm_board_media_result *out_result);
lib_status nxvm_board_media_write_record(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, lib_u64 sector, const nxvm_board_media_record *record,
    nxvm_board_media_result *out_result);

lib_status nxvm_board_media_format_track(const nxvm_board_media_registry *registry,
    nxvm_board_media_id id, const nxvm_board_media_track *track,
    nxvm_board_media_result *out_result);

#endif
