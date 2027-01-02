/* Frozen, profile-neutral guest media-provider contract. */
#ifndef IBMPC_HARDWARE_BOARD_BASE_MEDIA_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_MEDIA_INTERFACE_H
#include "lib/types/scalar_interface.h"


#define IBMPC_HARDWARE_BOARD_BASE_MEDIA_MAX_DEVICES 4u
#define IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID 0u

typedef lib_u32 ibmpc_hardware_board_base_media_id;

typedef enum ibmpc_hardware_board_base_media_result {
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK = 0,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_CHANGED,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_TRANSIENT,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_UNSUPPORTED,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK
} ibmpc_hardware_board_base_media_result;

typedef enum ibmpc_hardware_board_base_media_capability {
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE = 0x0001u,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY = 0x0002u,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FLUSHABLE = 0x0004u,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN = 0x0008u,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_CHANGE_DETECTABLE = 0x0010u,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE = 0x0020u,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_ADDRESS_MARKS = 0x0040u,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_NON_ROTATING = 0x0080u
} ibmpc_hardware_board_base_media_capability;

typedef enum ibmpc_hardware_board_base_media_address_mark {
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA = 0,
    IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA
} ibmpc_hardware_board_base_media_address_mark;

typedef struct ibmpc_hardware_board_base_media_geometry {
    lib_u64 logical_sector_count;
    lib_u32 bytes_per_sector;
    lib_u32 cylinders;
    lib_u32 heads;
    lib_u32 sectors_per_track;
} ibmpc_hardware_board_base_media_geometry;

typedef struct ibmpc_hardware_board_base_media_info {
    ibmpc_hardware_board_base_media_id id;
    lib_u64 generation;
    lib_u32 capabilities;
    lib_u8 present;
    ibmpc_hardware_board_base_media_geometry geometry;
} ibmpc_hardware_board_base_media_info;

/* HDD record facts live with the installed medium, not its controller.
 * Missing ECC is explicit; it is never represented by four zero bytes. */
typedef struct ibmpc_hardware_board_base_media_record {
    lib_u8 data[512];
    lib_u8 ecc[4];
    lib_bool ecc_present;
} ibmpc_hardware_board_base_media_record;

/* IDs are zero-based logical offsets, listed in physical track order.
 * Metadata belongs to the installed lease; byte writes do not clear bad flags. */
typedef struct ibmpc_hardware_board_base_media_track {
    lib_u64 first_sector;
    lib_u32 sector_count;
    lib_u8 ids[256];
    lib_bool bad[256];
    lib_u8 fill;
    lib_bool fill_payload;
} ibmpc_hardware_board_base_media_track;

typedef ibmpc_hardware_board_base_media_result (*ibmpc_hardware_board_base_media_query_provider)(
    void *context, ibmpc_hardware_board_base_media_info *out_info);
typedef ibmpc_hardware_board_base_media_result (*ibmpc_hardware_board_base_media_read_provider)(
    void *context, lib_u64 offset, void *buffer, lib_u32 byte_count);
typedef ibmpc_hardware_board_base_media_result (*ibmpc_hardware_board_base_media_write_provider)(
    void *context, lib_u64 offset, const void *buffer, lib_u32 byte_count);
typedef ibmpc_hardware_board_base_media_result (*ibmpc_hardware_board_base_media_format_provider)(
    void *context, lib_u64 logical_sector, lib_u32 sector_count, lib_u8 fill);
typedef ibmpc_hardware_board_base_media_result (*ibmpc_hardware_board_base_media_flush_provider)(
    void *context);
typedef ibmpc_hardware_board_base_media_result (*ibmpc_hardware_board_base_media_get_address_mark_provider)(
    void *context, lib_u64 logical_sector,
    ibmpc_hardware_board_base_media_address_mark *out_mark);
typedef ibmpc_hardware_board_base_media_result (*ibmpc_hardware_board_base_media_set_address_mark_provider)(
    void *context, lib_u64 logical_sector,
    ibmpc_hardware_board_base_media_address_mark mark);

typedef struct ibmpc_hardware_board_base_media_provider {
    ibmpc_hardware_board_base_media_query_provider query;
    ibmpc_hardware_board_base_media_read_provider read_bytes;
    ibmpc_hardware_board_base_media_write_provider write_bytes;
    ibmpc_hardware_board_base_media_format_provider format_sectors;
    ibmpc_hardware_board_base_media_flush_provider flush;
    ibmpc_hardware_board_base_media_get_address_mark_provider get_address_mark;
    ibmpc_hardware_board_base_media_set_address_mark_provider set_address_mark;
    ibmpc_hardware_board_base_media_result (*read_record)(void *context, lib_u64 sector,
        ibmpc_hardware_board_base_media_record *out_record);
    ibmpc_hardware_board_base_media_result (*write_record)(void *context, lib_u64 sector,
        const ibmpc_hardware_board_base_media_record *record);
    ibmpc_hardware_board_base_media_result (*format_track)(void *context,
        const ibmpc_hardware_board_base_media_track *track);
    /* Stable 512-byte records without metadata. Only the returned prefix
     * is transferred. The remaining records must be safe to issue singly. */
    lib_u32 (*transfer_records)(void *context, lib_u64 sector, lib_u32 count,
        lib_u8 *data, lib_bool read);
} ibmpc_hardware_board_base_media_provider;

typedef struct ibmpc_hardware_board_base_media_registry ibmpc_hardware_board_base_media_registry;

lib_status ibmpc_hardware_board_base_media_registry_create(ibmpc_hardware_board_base_media_registry **out_registry);
lib_status ibmpc_hardware_board_base_media_registry_bind(ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, void *context,
    const ibmpc_hardware_board_base_media_provider *provider);
lib_status ibmpc_hardware_board_base_media_registry_freeze(ibmpc_hardware_board_base_media_registry *registry);
void ibmpc_hardware_board_base_media_registry_destroy(ibmpc_hardware_board_base_media_registry *registry);

lib_status ibmpc_hardware_board_base_media_query(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, ibmpc_hardware_board_base_media_info *out_info,
    ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_read_bytes(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 offset, void *buffer, lib_u32 byte_count,
    ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_write_bytes(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 offset, const void *buffer,
    lib_u32 byte_count, ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_read_sectors(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    void *buffer, ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_write_sectors(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    const void *buffer, ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_format_sectors(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 logical_sector, lib_u32 sector_count,
    lib_u8 fill, ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_flush(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_get_address_mark(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 logical_sector,
    ibmpc_hardware_board_base_media_address_mark *out_mark, ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_set_address_mark(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 logical_sector,
    ibmpc_hardware_board_base_media_address_mark mark, ibmpc_hardware_board_base_media_result *out_result);

lib_u32 ibmpc_hardware_board_base_media_transfer_records(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 sector, lib_u32 count, lib_u8 *data, lib_bool read);

/* One 512-byte HDD record. Output is published only after a successful read.
 * Byte-only providers have no ECC; writes carrying ECC require record support. */
lib_status ibmpc_hardware_board_base_media_read_record(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 sector, ibmpc_hardware_board_base_media_record *out_record,
    ibmpc_hardware_board_base_media_result *out_result);
lib_status ibmpc_hardware_board_base_media_write_record(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, lib_u64 sector, const ibmpc_hardware_board_base_media_record *record,
    ibmpc_hardware_board_base_media_result *out_result);

lib_status ibmpc_hardware_board_base_media_format_track(const ibmpc_hardware_board_base_media_registry *registry,
    ibmpc_hardware_board_base_media_id id, const ibmpc_hardware_board_base_media_track *track,
    ibmpc_hardware_board_base_media_result *out_result);

#endif
