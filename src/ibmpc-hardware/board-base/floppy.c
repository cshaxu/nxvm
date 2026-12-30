#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/floppy_interface.h"

static const ibmpc_hardware_board_base_media_geometry ibmpc_hardware_board_base_floppy_geometries[] = {
    {2880u, 512u, 80u, 2u, 18u},
    {2400u, 512u, 80u, 2u, 15u},
    {720u, 512u, 40u, 2u, 9u},
    {1440u, 512u, 80u, 2u, 9u}
};

const ibmpc_hardware_board_base_media_geometry *ibmpc_hardware_board_base_floppy_geometry_get(
    ibmpc_hardware_board_base_floppy_kind kind)
{
    return (lib_u32)kind < sizeof(ibmpc_hardware_board_base_floppy_geometries) /
        sizeof(ibmpc_hardware_board_base_floppy_geometries[0]) ?
        &ibmpc_hardware_board_base_floppy_geometries[kind] : LIB_NULL;
}

lib_u8 ibmpc_hardware_board_base_floppy_cmos_type_get(ibmpc_hardware_board_base_floppy_kind kind)
{
    static const lib_u8 cmos_types[] = {0x40u, 0x20u, 0x10u, 0x30u};

    return (lib_u32)kind < sizeof(cmos_types) / sizeof(cmos_types[0]) ?
        cmos_types[kind] : 0u;
}

static lib_bool ibmpc_hardware_board_base_floppy_channel_sample(const void *context,
    lib_u8 drive, const ibmpc_hardware_board_base_media_geometry *geometry,
    lib_u16 physical_cylinder, lib_u32 rate_bps, lib_bool mfm,
    lib_u16 *out_cylinder)
{
    const ibmpc_hardware_board_base_floppy_kind kind = *(const ibmpc_hardware_board_base_floppy_kind *)context;
    lib_u32 expected_rate;
    lib_u16 step = 1u;
    lib_size media;
    (void)drive;

    if (!mfm || geometry == LIB_NULL || out_cylinder == LIB_NULL) return LIB_FALSE;
    for (media = 0u; media < sizeof(ibmpc_hardware_board_base_floppy_geometries) /
            sizeof(ibmpc_hardware_board_base_floppy_geometries[0]); ++media) {
        const ibmpc_hardware_board_base_media_geometry *candidate = &ibmpc_hardware_board_base_floppy_geometries[media];
        if (geometry->cylinders == candidate->cylinders &&
            geometry->heads == candidate->heads &&
            geometry->sectors_per_track == candidate->sectors_per_track &&
            geometry->bytes_per_sector == candidate->bytes_per_sector &&
            geometry->logical_sector_count == candidate->logical_sector_count) break;
    }
    if (media == sizeof(ibmpc_hardware_board_base_floppy_geometries) /
            sizeof(ibmpc_hardware_board_base_floppy_geometries[0])) return LIB_FALSE;
    expected_rate = media == IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K ||
        media == IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K ? 500000u : 250000u;
    if (kind == IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K) {
        if (media != IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K &&
            media != IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K) return LIB_FALSE;
        if (media == IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K) {
            expected_rate = 300000u;
            step = 2u;
        }
    } else if (kind == IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K) {
        if (media != IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K) return LIB_FALSE;
    } else if (kind == IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_720K) {
        if (media != IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_720K) return LIB_FALSE;
    }
    /* The default logical mechanism admits the existing four image formats.
     * It is not a claim that a physical 3.5-inch drive accepts 5.25-inch media. */
    if (rate_bps != expected_rate || physical_cylinder % step != 0u ||
        physical_cylinder / step >= geometry->cylinders) return LIB_FALSE;
    *out_cylinder = physical_cylinder / step;
    return LIB_TRUE;
}

ibmpc_hardware_board_base_fdc_channel_provider ibmpc_hardware_board_base_floppy_channel_get(
    ibmpc_hardware_board_base_floppy_kind kind)
{
    static const ibmpc_hardware_board_base_floppy_kind kinds[] = {
        IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K, IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K,
        IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K, IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_720K
    };
    return (lib_u32)kind < sizeof(kinds) / sizeof(kinds[0]) ?
        (ibmpc_hardware_board_base_fdc_channel_provider) {ibmpc_hardware_board_base_floppy_channel_sample, &kinds[kind]} :
        (ibmpc_hardware_board_base_fdc_channel_provider) {0};
}
